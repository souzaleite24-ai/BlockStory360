// BlockStory360: streamed 32m voxel-terrain chunks for Xbox 360 XEX.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/time.h>
#include <string.h>
#include "cube_shaders.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/splash.h"

enum {
  CHUNK_SIZE=32, REGION_CHUNKS=3, REGION_CELLS=CHUNK_SIZE*REGION_CHUNKS,
  WORLD_METERS=8000, VERTEX_FLOATS=8, STRIDE=32,
  MAX_TOP_FACES=REGION_CELLS*REGION_CELLS,
  MAX_EDGE_FACES=REGION_CELLS*4,
  MAX_FACES=MAX_TOP_FACES+MAX_EDGE_FACES,
  MAX_VERTICES=MAX_FACES*4, MAX_INDICES=MAX_FACES*6, BUFFERS=2
};
static const uint32_t CLEAR_ARGB=0xFF18202C;
typedef struct { float m[16]; } Matrix;
typedef struct {
  XsdkShader vs, ps;
  XsdkDepthStencilState depth;
  volatile uint32_t *vertices, *indices;
  volatile uint32_t *water_vertices, *water_indices;
  uint32_t index_count, vertex_bytes, water_index_count, water_vertex_bytes;
  int center_chunk_x, center_chunk_z;
} Terrain;

static void write_gpu(volatile uint32_t *dst,const void *src,uint32_t bytes) {
  for(uint32_t i=0;i<bytes/4;i++){ uint32_t w; memcpy(&w,(const uint8_t*)src+i*4,4); dst[i]=w; }
  xsdk_gpu_invalidate(xsdk_gpu_address(dst),bytes);
}
static uint32_t hash2(int x,int z) {
  uint32_t h=(uint32_t)x*0x8DA6B343u ^ (uint32_t)z*0xD8163841u ^ 0xCB1AB31Fu;
  h^=h>>13; h*=0x85EBCA6Bu; h^=h>>16; return h;
}
// Surface target: 12 km2 ocean, 36 km2 land, 16 km2 coastal transition.
static int terrain_height(int wx,int wz,bool *ocean) {
  if(wx<1500) { *ocean=true; return 0; }
  *ocean=false;
  const bool land=(wz>=1231 && wz<6769);
  const uint32_t h=hash2(wx/8,wz/8);
  const int rough=(int)(h%5u)-2;
  if(land && wx>=1800) return 4+(int)((hash2(wx/32,wz/32)>>8)%5u)+rough/2;
  if(land && wx>=1500) return 2+(int)(h%3u);
  int edge=(wz<1231)?1231-wz:((wz>=6769)?wz-6768:0);
  if(edge>1231) edge=1231;
  int coast=3-(edge*3/1231);
  if(coast<0) coast=0;
  return coast+(int)(h%3u)-1;
}
static void add_quad(float *v,uint16_t *ix,uint32_t *vc,uint32_t *ic,
                     const float p[4][3],const float color[3]) {
  const uint16_t base=(uint16_t)*vc;
  for(uint32_t c=0;c<4;c++) {
    float *q=&v[(*vc)*VERTEX_FLOATS];
    q[0]=p[c][0]; q[1]=p[c][1]; q[2]=p[c][2];
    q[3]=color[0]; q[4]=color[1]; q[5]=color[2];
    q[6]=(c&1)?1.0f:0.0f; q[7]=(c&2)?0.0f:1.0f; (*vc)++;
  }
  const uint16_t q[6]={base,base+1,base+2,base+2,base+1,base+3};
  memcpy(&ix[*ic],q,sizeof q); *ic+=6;
}
static bool build_region_mesh(Terrain *t,int center_x,int center_z) {
  static float vertices[MAX_VERTICES*VERTEX_FLOATS];
  static uint16_t indices[MAX_INDICES];
  static float water_vertices[MAX_TOP_FACES*4*VERTEX_FLOATS];
  static uint16_t water_indices[MAX_TOP_FACES*6];
  uint32_t wvc=0,wic=0;
  int heights[REGION_CELLS][REGION_CELLS];
  bool oceans[REGION_CELLS][REGION_CELLS];
  const int start_x=(center_x-1)*CHUNK_SIZE, start_z=(center_z-1)*CHUNK_SIZE;
  uint32_t vc=0,ic=0;
  for(int z=0;z<REGION_CELLS;z++) for(int x=0;x<REGION_CELLS;x++) {
    int wx=start_x+x, wz=start_z+z;
    if(wx<0) wx=0;
    if(wx>=WORLD_METERS) wx=WORLD_METERS-1;
    if(wz<0) wz=0;
    if(wz>=WORLD_METERS) wz=WORLD_METERS-1;
    heights[z][x]=terrain_height(wx,wz,&oceans[z][x]);
  }
  for(int z=0;z<REGION_CELLS;z++) for(int x=0;x<REGION_CELLS;x++) {
    const float x0=(float)(x-REGION_CELLS/2), x1=x0+1.0f;
    const float z0=(float)(z-REGION_CELLS/2), z1=z0+1.0f;
    const float y=(float)heights[z][x];
    const float *color=oceans[z][x]?(const float[]){0.34f,0.27f,0.17f}:
      (heights[z][x]<=3?(const float[]){0.78f,0.68f,0.42f}:
      (heights[z][x]>=9?(const float[]){0.43f,0.45f,0.48f}:
      ((hash2(start_x+x,start_z+z)&7u)==0u?(const float[]){0.42f,0.25f,0.13f}:(const float[]){0.25f,0.62f,0.24f})));
    const float top[4][3]={{x0,y,z0},{x1,y,z0},{x0,y,z1},{x1,y,z1}};
    add_quad(vertices,indices,&vc,&ic,top,color);
    if(oceans[z][x]) {
      const float water_top[4][3]={{x0,1.0f,z0},{x1,1.0f,z0},{x0,1.0f,z1},{x1,1.0f,z1}};
      const float water_color[3]={0.04f,0.32f,0.68f};
      add_quad(water_vertices,water_indices,&wvc,&wic,water_top,water_color);
    }
    if(z==0) {
      const float p[4][3]={{x0,0,z0},{x1,0,z0},{x0,y,z0},{x1,y,z0}};
      const float c[3]={0.30f,0.25f,0.18f}; add_quad(vertices,indices,&vc,&ic,p,c);
    }
    if(z==REGION_CELLS-1) {
      const float p[4][3]={{x0,0,z1},{x1,0,z1},{x0,y,z1},{x1,y,z1}};
      const float c[3]={0.30f,0.25f,0.18f}; add_quad(vertices,indices,&vc,&ic,p,c);
    }
    if(x==0) {
      const float p[4][3]={{x0,0,z0},{x0,0,z1},{x0,y,z0},{x0,y,z1}};
      const float c[3]={0.30f,0.25f,0.18f}; add_quad(vertices,indices,&vc,&ic,p,c);
    }
    if(x==REGION_CELLS-1) {
      const float p[4][3]={{x1,0,z0},{x1,0,z1},{x1,y,z0},{x1,y,z1}};
      const float c[3]={0.30f,0.25f,0.18f}; add_quad(vertices,indices,&vc,&ic,p,c);
    }
  }
  if(vc>65535u) { xsdk_log_write("region mesh exceeds 16-bit index range"); return false; }
  if(!t->vertices) t->vertices=xsdk_gpu_alloc(MAX_VERTICES*STRIDE);
  if(!t->indices) t->indices=xsdk_gpu_alloc(MAX_INDICES*2);
  if(!t->vertices||!t->indices) return false;
  if(!t->water_vertices) t->water_vertices=xsdk_gpu_alloc(MAX_TOP_FACES*4*STRIDE);
  if(!t->water_indices) t->water_indices=xsdk_gpu_alloc(MAX_TOP_FACES*12);
  if(!t->water_vertices||!t->water_indices) return false;
  write_gpu(t->vertices,vertices,vc*STRIDE); write_gpu(t->indices,indices,ic*2);
  if(wic) { write_gpu(t->water_vertices,water_vertices,wvc*STRIDE); write_gpu(t->water_indices,water_indices,wic*2); }
  t->index_count=ic; t->vertex_bytes=vc*STRIDE; t->water_index_count=wic; t->water_vertex_bytes=wvc*STRIDE;
  t->center_chunk_x=center_x; t->center_chunk_z=center_z;
  xsdk_log_write("Loaded 3x3 chunks around (%d,%d): %u vertices",center_x,center_z,vc);
  return true;
}

typedef struct { volatile uint32_t *vertices,*indices; uint32_t vertex_bytes,index_count; XsdkDepthStencilState depth_off; } Sky;
static void add_triangle(float *v,uint16_t *ix,uint32_t *vc,uint32_t *ic,const float a[3],const float b[3],const float d[3],const float color[3]) {
  const uint16_t base=(uint16_t)*vc; const float *p[3]={a,b,d};
  for(int n=0;n<3;n++){float *q=&v[(*vc)*VERTEX_FLOATS];q[0]=p[n][0];q[1]=p[n][1];q[2]=p[n][2];q[3]=color[0];q[4]=color[1];q[5]=color[2];q[6]=q[7]=0;(*vc)++;}
  ix[(*ic)++]=base;ix[(*ic)++]=base+1;ix[(*ic)++]=base+2;
}
static bool build_sky(Sky *s) {
  enum { SV=256, SI=384 }; float v[SV*VERTEX_FLOATS]; uint16_t ix[SI]; uint32_t vc=0,ic=0;
  const float top[3]={0.12f,0.38f,0.78f},horizon[3]={0.66f,0.82f,0.94f};
  for(int n=0;n<4;n++){float *q=&v[vc*VERTEX_FLOATS];q[0]=(n&1)?1.0f:-1.0f;q[1]=(n&2)?1.0f:-1.0f;q[2]=0.99f;q[3]=n<2?horizon[0]:top[0];q[4]=n<2?horizon[1]:top[1];q[5]=n<2?horizon[2]:top[2];q[6]=q[7]=0;vc++;}
  const uint16_t baseidx[6]={0,1,2,2,1,3};memcpy(ix,baseidx,sizeof baseidx);ic=6;
  const float cloud[3]={0.88f,0.93f,0.98f};
  const float clouds[][4]={{-0.82f,0.28f,-0.42f,0.39f},{-0.72f,0.34f,-0.32f,0.45f},{-0.57f,0.27f,-0.20f,0.38f},{0.20f,0.42f,0.58f,0.53f},{0.34f,0.48f,0.72f,0.59f},{0.51f,0.40f,0.88f,0.51f},{-0.10f,0.16f,0.16f,0.24f},{0.00f,0.20f,0.28f,0.29f}};
  for(unsigned n=0;n<sizeof(clouds)/sizeof(clouds[0]);n++){float x0=clouds[n][0],y0=clouds[n][1],x1=clouds[n][2],y1=clouds[n][3];const float p[4][3]={{x0,y0,0.985f},{x1,y0,0.985f},{x0,y1,0.985f},{x1,y1,0.985f}};add_quad(v,ix,&vc,&ic,p,cloud);}
  const float sun[3]={1.0f,0.83f,0.34f},moon[3]={0.86f,0.91f,1.0f};
  for(int body=0;body<2;body++){float cx=body?0.68f:-0.68f,cy=body?0.68f:0.70f,r=body?0.075f:0.105f;const float *col=body?moon:sun;
    for(int n=0;n<20;n++){float a0=(float)n*6.2831853f/20.0f,a1=(float)(n+1)*6.2831853f/20.0f;const float center[3]={cx,cy,0.975f},p0[3]={cx+cosf(a0)*r,cy+sinf(a0)*r,0.975f},p1[3]={cx+cosf(a1)*r,cy+sinf(a1)*r,0.975f};add_triangle(v,ix,&vc,&ic,center,p0,p1,col);}}
  s->vertices=xsdk_gpu_alloc(SV*STRIDE);s->indices=xsdk_gpu_alloc(SI*2);if(!s->vertices||!s->indices)return false;
  write_gpu(s->vertices,v,vc*STRIDE);write_gpu(s->indices,ix,ic*2);s->vertex_bytes=vc*STRIDE;s->index_count=ic;
  const XsdkDepthStencil no_depth={.depth_test=false,.depth_write=false,.depth_compare=XSDK_COMPARE_ALWAYS};xsdk_gpu_depth_stencil_state(&s->depth_off,&no_depth);return true;
}
static Matrix multiply(const Matrix *a,const Matrix *b) {
  Matrix r;
  for(int c=0;c<4;c++) for(int row=0;row<4;row++) {
    float s=0; for(int k=0;k<4;k++) s+=a->m[k*4+row]*b->m[c*4+k];
    r.m[c*4+row]=s;
  }
  return r;
}
static Matrix view_projection(float angle,float pitch,float aspect,float player_x,float player_z,float jump_height,bool crouched,bool first_person) {
  const float cp=cosf(pitch),sp=sinf(pitch),cy=cosf(angle),sy=sinf(angle);
  const Matrix proj={{1.30f/aspect,0,0,0, 0,1.30f,0,0, 0,0,-1.0002f,-1, 0,0,-0.20002f,0}};
  const Matrix rx={{1,0,0,0, 0,cp,sp,0, 0,-sp,cp,0, 0,0,0,1}};
  const Matrix ry={{cy,0,-sy,0, 0,1,0,0, sy,0,cy,0, 0,0,0,1}};
  const float camera_height=first_person?(crouched?-5.0f:-7.0f):(crouched?-10.0f:-13.0f);
  const float camera_distance=first_person?2.0f:18.0f;
  const Matrix tr={{1,0,0,0, 0,1,0,0, 0,0,1,0, -player_x,camera_height+jump_height,-camera_distance-player_z,1}};
  const Matrix r=multiply(&rx,&ry), placed=multiply(&tr,&r);
  return multiply(&proj,&placed);
}
static bool load_shaders(Terrain *t) {
  NTSTATUS s=xsdk_shader_load(&t->vs,cube_vert.container,cube_vert.container_bytes);
  if(NT_SUCCESS(s)) s=xsdk_shader_load(&t->ps,cube_frag.container,cube_frag.container_bytes);
  static const XsdkVertexElement layout[]={
    {.usage=XSDK_USAGE_POSITION,.format=XSDK_VERTEX_FLOAT3,.offset_bytes=0},
    {.usage=XSDK_USAGE_COLOR,.format=XSDK_VERTEX_FLOAT3,.offset_bytes=12},
    {.usage=XSDK_USAGE_TEXCOORD,.format=XSDK_VERTEX_FLOAT2,.offset_bytes=24}
  };
  if(NT_SUCCESS(s)) s=xsdk_shader_set_vertex_layout(&t->vs,layout,3,(const uint32_t[]){STRIDE});
  if(!NT_SUCCESS(s)) return false;
  const XsdkDepthStencil d={.depth_test=true,.depth_write=true,.depth_compare=XSDK_COMPARE_LESS_EQUAL};
  xsdk_gpu_depth_stencil_state(&t->depth,&d); return true;
}
static void draw(Terrain *t,Sky *sky,const Matrix *m,uint32_t address,uint32_t w,uint32_t h) {
  xsdk_gpu_set_target(w,h); xsdk_gpu_set_shaders(&t->vs,&t->ps);
  xsdk_built_shader_set_literals(&cube_vert); xsdk_built_shader_set_literals(&cube_frag);
  xsdk_gpu_set_depth_stencil(&sky->depth_off);
  xsdk_gpu_set_vertices(0,xsdk_gpu_address(sky->vertices),sky->vertex_bytes);
  xsdk_gpu_draw_indexed(XSDK_PRIMITIVE_TRIANGLE_LIST,xsdk_gpu_address(sky->indices),sky->index_count,false);
  xsdk_gpu_set_depth_stencil(&t->depth);
  xsdk_gpu_set_vertex_constants(CUBE_VERT_PUSH,m->m,CUBE_VERT_PUSH_REGISTERS);
  xsdk_gpu_set_vertices(0,xsdk_gpu_address(t->vertices),t->vertex_bytes);
  xsdk_gpu_draw_indexed(XSDK_PRIMITIVE_TRIANGLE_LIST,xsdk_gpu_address(t->indices),t->index_count,false);
  if(t->water_index_count) {
    xsdk_gpu_set_vertices(0,xsdk_gpu_address(t->water_vertices),t->water_vertex_bytes);
    xsdk_gpu_draw_indexed(XSDK_PRIMITIVE_TRIANGLE_LIST,xsdk_gpu_address(t->water_indices),t->water_index_count,false);
  }
  xsdk_gpu_resolve(address,w,h,CLEAR_ARGB);
}

static double time_seconds(void) {
  struct timeval tv;
  gettimeofday(&tv,0);
  return (double)tv.tv_sec+(double)tv.tv_usec*0.000001;
}

int main(void) {
  xsdk_log_write("BlockStory360: left stick move, right stick look, A jump, left stick click sprint, B crouch, Y camera first/third person, Back exits");
  (void)xsdk_splash_show(1200);
  NTSTATUS s=xsdk_gpu_open();
  if(!NT_SUCCESS(s)) { xsdk_log_write("gpu_open failed: %08X",(unsigned)s); return 1; }
  static Terrain terrain={0}; static Sky sky={0};
  if(!build_region_mesh(&terrain,125,125)||!load_shaders(&terrain)||!build_sky(&sky)) {
    xsdk_log_write("terrain region initialization failed"); return 1;
  }
  uint32_t w=0,h=0;
  s=xsdk_present_open(XSDK_DISPLAY_720P,BUFFERS,1,&w,&h);
  if(!NT_SUCCESS(s)) { xsdk_log_write("present_open failed: %08X",(unsigned)s); return 1; }
  float angle=0.0f, pitch=0.62f, player_x=0.0f, player_z=0.0f;
  float jump_height=0.0f, jump_velocity=0.0f;
  bool crouched=false, first_person=false, jump_was_pressed=false, crouch_was_pressed=false, camera_was_pressed=false;
  // Start near the western shoreline so the first region visibly contains ocean and land.
  int center_x=47, center_z=125;
  double previous_time=time_seconds();
  for(;;) {
    const double current_time=time_seconds();
    float delta_time=(float)(current_time-previous_time);
    previous_time=current_time;
    if(delta_time<0.0f) delta_time=0.0f;
    if(delta_time>0.05f) delta_time=0.05f;
    INPUT_STATE input={0};
    if(XamInputGetState(0,0,&input)==ERROR_SUCCESS) {
      if(input.gamepad.buttons&INPUT_GAMEPAD_BACK) break;
      const float lx=(fabsf((float)input.gamepad.thumb_lx)>4915.2f)?(float)input.gamepad.thumb_lx/32768.0f:0.0f;
      const float ly=(fabsf((float)input.gamepad.thumb_ly)>4915.2f)?(float)input.gamepad.thumb_ly/32768.0f:0.0f;
      const float rx=(fabsf((float)input.gamepad.thumb_rx)>4915.2f)?(float)input.gamepad.thumb_rx/32768.0f:0.0f;
      const float ry=(fabsf((float)input.gamepad.thumb_ry)>4915.2f)?(float)input.gamepad.thumb_ry/32768.0f:0.0f;
      angle-=rx*0.035f;
      pitch+=ry*0.018f;
      if(pitch<0.20f) pitch=0.20f;
      if(pitch>1.15f) pitch=1.15f;
      const bool camera_pressed=(input.gamepad.buttons&INPUT_GAMEPAD_Y)!=0;
      if(camera_pressed&&!camera_was_pressed) first_person=!first_person;
      camera_was_pressed=camera_pressed;
      const bool crouch_pressed=(input.gamepad.buttons&INPUT_GAMEPAD_B)!=0;
      if(crouch_pressed&&!crouch_was_pressed) {
        crouched=!crouched;
        if(crouched) jump_velocity=0.0f;
      }
      crouch_was_pressed=crouch_pressed;
      const bool sprint=(input.gamepad.buttons&INPUT_GAMEPAD_LEFT_THUMB)!=0;
      const float speed=crouched?6.0f:(sprint?22.8f:13.2f);
      const float forward=ly*speed*delta_time, strafe=lx*speed*delta_time;
      player_x+=cosf(angle)*strafe+sinf(angle)*forward;
      player_z+=-sinf(angle)*strafe+cosf(angle)*forward;
      const bool jump_pressed=(input.gamepad.buttons&INPUT_GAMEPAD_A)!=0;
      if(jump_pressed&&!jump_was_pressed&&!crouched&&jump_height<=0.001f) jump_velocity=25.2f;
      jump_was_pressed=jump_pressed;
      if(jump_height>0.0f||jump_velocity>0.0f) {
        jump_height+=jump_velocity*delta_time; jump_velocity-=90.0f*delta_time;
        if(jump_height<0.0f){jump_height=0.0f;jump_velocity=0.0f;}
      }
      // Convert local player position to world metres, clamp to the 8 km map,
      // then choose the nearest 32 m chunk as the streaming-region center.
      float world_x=(float)center_x*CHUNK_SIZE+player_x;
      float world_z=(float)center_z*CHUNK_SIZE+player_z;
      if(world_x<0.0f) world_x=0.0f;
      if(world_z<0.0f) world_z=0.0f;
      if(world_x>(float)(WORLD_METERS-1)) world_x=(float)(WORLD_METERS-1);
      if(world_z>(float)(WORLD_METERS-1)) world_z=(float)(WORLD_METERS-1);
      int next_center_x=(int)floorf(world_x/(float)CHUNK_SIZE+0.5f);
      int next_center_z=(int)floorf(world_z/(float)CHUNK_SIZE+0.5f);
      if(next_center_x<1) next_center_x=1;
      if(next_center_x>249) next_center_x=249;
      if(next_center_z<1) next_center_z=1;
      if(next_center_z>249) next_center_z=249;
      player_x=world_x-(float)next_center_x*CHUNK_SIZE;
      player_z=world_z-(float)next_center_z*CHUNK_SIZE;
      if(next_center_x!=center_x||next_center_z!=center_z) {
        center_x=next_center_x; center_z=next_center_z;
        if(!build_region_mesh(&terrain,center_x,center_z)) { xsdk_log_write("chunk reload failed"); break; }
      }
    }
    uint32_t address=0; s=xsdk_present_begin(&address,5000); if(!NT_SUCCESS(s)) break;
    Matrix m=view_projection(angle,pitch,(float)w/(float)h,player_x,player_z,jump_height,crouched,first_person);
    draw(&terrain,&sky,&m,address,w,h); xsdk_present_end();
  }
  xsdk_present_close(); xsdk_gpu_free(sky.indices); xsdk_gpu_free(sky.vertices); xsdk_gpu_free(terrain.indices); xsdk_gpu_free(terrain.vertices); xsdk_gpu_free(terrain.water_indices); xsdk_gpu_free(terrain.water_vertices);
  xsdk_shader_free(&terrain.ps); xsdk_shader_free(&terrain.vs);
  (void)xsdk_gpu_close(); xsdk_log_write("BlockStory360: chunk test ended"); return 0;
}
