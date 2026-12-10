// BlockStory360: first native voxel-terrain XEX test for Xbox 360.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "cube_shaders.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/splash.h"

enum { GRID=6, FACES_MAX=GRID*GRID+4*GRID, VERTEX_FLOATS=8, STRIDE=32,
       MAX_VERTICES=FACES_MAX*4, MAX_INDICES=FACES_MAX*6, BUFFERS=2 };
static const uint32_t CLEAR_ARGB=0xFF18202C;
static const float face[6][4][3] = {
  {{0,1,0},{1,1,0},{0,1,1},{1,1,1}}, // top
  {{0,0,0},{1,0,0},{0,0,1},{1,0,1}}, // bottom
  {{0,0,0},{0,1,0},{1,0,0},{1,1,0}}, // front
  {{0,0,1},{1,0,1},{0,1,1},{1,1,1}}, // back
  {{0,0,0},{0,0,1},{0,1,0},{0,1,1}}, // left
  {{1,0,0},{1,1,0},{1,0,1},{1,1,1}}  // right
};
static const float colors[6][3] = {
  {0.28f,0.72f,0.30f},{0.30f,0.25f,0.18f},{0.42f,0.34f,0.24f},
  {0.36f,0.29f,0.20f},{0.48f,0.39f,0.27f},{0.38f,0.31f,0.22f}
};
typedef struct { float m[16]; } Matrix;
typedef struct {
  XsdkShader vs, ps;
  XsdkDepthStencilState depth;
  volatile uint32_t *vertices, *indices;
  uint32_t index_count, vertex_bytes;
} Terrain;

static void write_gpu(volatile uint32_t *dst,const void *src,uint32_t bytes) {
  for(uint32_t i=0;i<bytes/4;i++){ uint32_t w; memcpy(&w,(const uint8_t*)src+i*4,4); dst[i]=w; }
  xsdk_gpu_invalidate(xsdk_gpu_address(dst),bytes);
}
static void add_face(float *v,uint16_t *ix,uint32_t *vc,uint32_t *ic,
                     int gx,int gz,int f) {
  const uint16_t base=(uint16_t)*vc;
  for(uint32_t c=0;c<4;c++){
    float *p=&v[(*vc)*VERTEX_FLOATS];
    p[0]=(float)gx+face[f][c][0]-(GRID/2.0f);
    p[1]=face[f][c][1]-0.5f;
    p[2]=(float)gz+face[f][c][2]-(GRID/2.0f);
    p[3]=colors[f][0]; p[4]=colors[f][1]; p[5]=colors[f][2];
    p[6]=(c&1)?1.0f:0.0f; p[7]=(c&2)?0.0f:1.0f;
    (*vc)++;
  }
  const uint16_t q[6]={base,base+1,base+2,base+2,base+1,base+3};
  memcpy(&ix[*ic],q,sizeof q); *ic+=6;
}
static bool make_terrain(Terrain *t) {
  static float vertices[MAX_VERTICES*VERTEX_FLOATS];
  static uint16_t indices[MAX_INDICES];
  uint32_t vc=0,ic=0;
  for(int z=0;z<GRID;z++) for(int x=0;x<GRID;x++) {
    add_face(vertices,indices,&vc,&ic,x,z,0);
    if(z==0) add_face(vertices,indices,&vc,&ic,x,z,2);
    if(z==GRID-1) add_face(vertices,indices,&vc,&ic,x,z,3);
    if(x==0) add_face(vertices,indices,&vc,&ic,x,z,4);
    if(x==GRID-1) add_face(vertices,indices,&vc,&ic,x,z,5);
  }
  t->vertices=xsdk_gpu_alloc(vc*STRIDE);
  t->indices=xsdk_gpu_alloc(ic*2);
  if(!t->vertices||!t->indices) return false;
  write_gpu(t->vertices,vertices,vc*STRIDE);
  write_gpu(t->indices,indices,ic*2);
  t->index_count=ic; t->vertex_bytes=vc*STRIDE;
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
  xsdk_gpu_depth_stencil_state(&t->depth,&d);
  return true;
}
static Matrix multiply(const Matrix *a,const Matrix *b) {
  Matrix r;
  for(int c=0;c<4;c++) for(int row=0;row<4;row++){
    float s=0; for(int k=0;k<4;k++) s+=a->m[k*4+row]*b->m[c*4+k];
    r.m[c*4+row]=s;
  }
  return r;
}
static Matrix view_projection(float angle,float aspect) {
  const float cp=cosf(0.62f),sp=sinf(0.62f),cy=cosf(angle),sy=sinf(angle);
  const Matrix proj={{1.30f/aspect,0,0,0, 0,1.30f,0,0,
    0,0,-1.0101f,-1, 0,0,-0.10101f,0}};
  const Matrix rx={{1,0,0,0, 0,cp,sp,0, 0,-sp,cp,0, 0,0,0,1}};
  const Matrix ry={{cy,0,-sy,0, 0,1,0,0, sy,0,cy,0, 0,0,0,1}};
  const Matrix tr={{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,-1.0f,-10.0f,1}};
  const Matrix r=multiply(&rx,&ry), placed=multiply(&tr,&r);
  return multiply(&proj,&placed);
}
static void draw(Terrain *t,const Matrix *m,uint32_t address,uint32_t w,uint32_t h) {
  xsdk_gpu_set_target(w,h); xsdk_gpu_set_depth_stencil(&t->depth);
  xsdk_gpu_set_shaders(&t->vs,&t->ps);
  xsdk_built_shader_set_literals(&cube_vert);
  xsdk_built_shader_set_literals(&cube_frag);
  xsdk_gpu_set_vertex_constants(CUBE_VERT_PUSH,m->m,CUBE_VERT_PUSH_REGISTERS);
  xsdk_gpu_set_vertices(0,xsdk_gpu_address(t->vertices),t->vertex_bytes);
  xsdk_gpu_draw_indexed(XSDK_PRIMITIVE_TRIANGLE_LIST,xsdk_gpu_address(t->indices),t->index_count,false);
  xsdk_gpu_resolve(address,w,h,CLEAR_ARGB);
}
int main(void) {
  xsdk_log_write("BlockStory360: voxel terrain test; left stick rotates; Back exits");
  (void)xsdk_splash_show(1200);
  NTSTATUS s=xsdk_gpu_open();
  if(!NT_SUCCESS(s)) { xsdk_log_write("gpu_open failed: %08X",(unsigned)s); return 1; }
  static Terrain terrain;
  if(!make_terrain(&terrain)) { xsdk_log_write("terrain initialization failed"); return 1; }
  uint32_t w=0,h=0;
  s=xsdk_present_open(XSDK_DISPLAY_720P,BUFFERS,1,&w,&h);
  if(!NT_SUCCESS(s)) { xsdk_log_write("present_open failed: %08X",(unsigned)s); return 1; }
  float angle=0;
  for(;;) {
    INPUT_STATE input={0};
    if(XamInputGetState(0,0,&input)==ERROR_SUCCESS) {
      if(input.gamepad.buttons&INPUT_GAMEPAD_BACK) break;
      if(input.gamepad.thumb_lx>8000||input.gamepad.thumb_lx< -8000)
        angle+=(float)input.gamepad.thumb_lx/32768.0f*0.025f;
    }
    uint32_t address=0;
    s=xsdk_present_begin(&address,5000);
    if(!NT_SUCCESS(s)) break;
    Matrix m=view_projection(angle,(float)w/(float)h);
    draw(&terrain,&m,address,w,h);
    xsdk_present_end();
  }
  xsdk_present_close();
  xsdk_gpu_free(terrain.indices); xsdk_gpu_free(terrain.vertices);
  xsdk_shader_free(&terrain.ps); xsdk_shader_free(&terrain.vs);
  (void)xsdk_gpu_close();
  xsdk_log_write("BlockStory360: voxel test ended");
  return 0;
}
