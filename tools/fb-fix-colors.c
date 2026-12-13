#include <fcntl.h>
#include <linux/fb.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

int main(int argc, char **argv) {
    int fd = open("/dev/fb0", O_RDWR);
    if (fd < 0) { perror("open"); return 1; }
    struct fb_var_screeninfo v;
    ioctl(fd, FBIOGET_VSCREENINFO, &v);
    printf("BEFORE: %ux%u %ubpp R=%u/%u G=%u/%u B=%u/%u A=%u/%u\n",
           v.xres, v.yres, v.bits_per_pixel,
           v.red.offset, v.red.length,
           v.green.offset, v.green.length,
           v.blue.offset, v.blue.length,
           v.transp.offset, v.transp.length);
    if (argc > 1 && argv[1][0] == 's') {
        unsigned tmp = v.red.offset;
        v.red.offset = v.blue.offset;
        v.blue.offset = tmp;
        v.activate = FB_ACTIVATE_NOW | FB_ACTIVATE_FORCE;
        if (ioctl(fd, FBIOPUT_VSCREENINFO, &v) < 0) perror("FBIOPUT_VSCREENINFO");
        ioctl(fd, FBIOGET_VSCREENINFO, &v);
        printf("AFTER:  %ux%u %ubpp R=%u/%u G=%u/%u B=%u/%u A=%u/%u\n",
               v.xres, v.yres, v.bits_per_pixel,
               v.red.offset, v.red.length,
               v.green.offset, v.green.length,
               v.blue.offset, v.blue.length,
               v.transp.offset, v.transp.length);
    }
    return 0;
}
