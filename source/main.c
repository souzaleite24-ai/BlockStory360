#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <console/console.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <xenon_soc/xenon_power.h>
#include <xenos/xenos.h>

/* BlockStory360 milestone 0: hardware bootstrap smoke test.
 * Starts video/console, polls USB gamepad input and exits on Y or GUIDE.
 * No Android ARM64 binary is executed by this program.
 */
int main(void)
{
    struct controller_data_s pad;

    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    xenon_make_it_faster(XENON_SPEED_FULL);
    usb_init();
    usb_do_poll();
    console_clrscr();

    printf("BLOCK STORY 360 - LIBXENON TEST\n");
    printf("--------------------------------\n");
    printf("Milestone: bootstrap / controller input\n");
    printf("Video console: initialized\n");
    printf("USB input: polling\n\n");
    printf("Press Y or GUIDE to exit.\n");

    while (true)
    {
        usb_do_poll();
        if (get_controller_data(&pad, 0))
        {
            if (pad.logo || pad.y)
                exit(0);
        }
    }
    return 0;
}
