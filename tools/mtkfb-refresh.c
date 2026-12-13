#include <fcntl.h>
#include <linux/fb.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

int main(void) {
    int fd = open("/dev/fb0", O_RDWR);
    if (fd < 0) { perror("open /dev/fb0"); return 1; }
    struct fb_var_screeninfo vinfo;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) < 0) {
        perror("FBIOGET_VSCREENINFO");
        return 1;
    }
    vinfo.yoffset = 0;
    vinfo.activate = FB_ACTIVATE_NOW | FB_ACTIVATE_FORCE;
    while (1) {
        ioctl(fd, FBIOPAN_DISPLAY, &vinfo);
        usleep(33333);
    }
    return 0;
}
