#include <fcntl.h>
#include <linux/input.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>

static int sway_fd = -1;

static long long now_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000LL + tv.tv_usec / 1000LL;
}

static void sway_connect(const char *path) {
    if (sway_fd >= 0) close(sway_fd);
    sway_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sway_fd < 0) return;
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);
    if (connect(sway_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(sway_fd);
        sway_fd = -1;
    }
}

static void sway_cmd(const char *sockpath, const char *cmd) {
    if (sway_fd < 0) sway_connect(sockpath);
    if (sway_fd < 0) return;
    uint32_t len = (uint32_t)strlen(cmd);
    uint32_t type = 0;
    uint8_t hdr[14];
    memcpy(hdr, "i3-ipc", 6);
    memcpy(hdr + 6, &len, 4);
    memcpy(hdr + 10, &type, 4);
    if (write(sway_fd, hdr, 14) != 14 || write(sway_fd, cmd, len) != (ssize_t)len) {
        sway_connect(sockpath);
        return;
    }
    uint8_t rhdr[14];
    if (read(sway_fd, rhdr, 14) == 14) {
        uint32_t rlen = 0;
        memcpy(&rlen, rhdr + 6, 4);
        char buf[512];
        while (rlen > 0) {
            ssize_t n = read(sway_fd, buf, rlen > sizeof(buf) ? sizeof(buf) : rlen);
            if (n <= 0) break;
            rlen -= (uint32_t)n;
        }
    }
}

static void sway_click(const char *sock, int x, int y) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "seat - cursor set %d %d", x, y);
    sway_cmd(sock, cmd);
    usleep(25000);
    sway_cmd(sock, "seat - cursor press button1");
    usleep(55000);
    sway_cmd(sock, "seat - cursor release button1");
}

int main(int argc, char **argv) {
    const char *dev = (argc > 1) ? argv[1] : "/dev/input/event8";
    const char *sock = (argc > 2) ? argv[2] : getenv("SWAYSOCK");
    if (!sock) return 1;

    int fd = open(dev, O_RDONLY);
    if (fd < 0) return 1;

    sway_connect(sock);
    int raw_x = 0, raw_y = 0, touching = 0, prev_touch = 0, dirty = 0;
    int start_x = 0, start_y = 0, last_x = 0, last_y = 0;
    long long last_topbar_tap = 0;
    struct input_event ev;

    while (read(fd, &ev, sizeof(ev)) == sizeof(ev)) {
        if (ev.type == EV_ABS) {
            if (ev.code == ABS_MT_POSITION_X) { raw_x = ev.value; dirty = 1; }
            else if (ev.code == ABS_MT_POSITION_Y) { raw_y = ev.value; dirty = 1; }
            else if (ev.code == ABS_MT_TRACKING_ID) {
                touching = (ev.value >= 0) ? 1 : 0;
                dirty = 1;
            }
        } else if (ev.type == EV_KEY && ev.code == BTN_TOUCH) {
            touching = ev.value ? 1 : 0;
            dirty = 1;
        } else if (ev.type == EV_SYN && ev.code == SYN_REPORT && dirty) {
            int lx = raw_y;
            int ly = 800 - raw_x;
            if (lx < 0) lx = 0;
            if (lx > 1279) lx = 1279;
            if (ly < 0) ly = 0;
            if (ly > 799) ly = 799;

            if (touching && !prev_touch) {
                start_x = last_x = lx;
                start_y = last_y = ly;
            } else if (!touching && prev_touch) {
                int dx = last_x - start_x;
                int dy = last_y - start_y;

                if (start_y > 700 && dy < -90) {
                    sway_cmd(sock, "kill");
                } else if (start_y < 90 && dy > 90) {
                    sway_cmd(sock, "exec /usr/local/bin/omarchy-touch-menu");
                } else if (start_x < 90 && dx > 90) {
                    sway_cmd(sock, "workspace prev");
                } else if (start_x > 1190 && dx < -90) {
                    sway_cmd(sock, "workspace next");
                } else if (start_y < 55 && start_x < 75 && abs(dx) < 35 && abs(dy) < 35) {
                    sway_cmd(sock, "exec /usr/local/bin/omarchy-touch-menu");
                } else if (start_y < 55 && abs(dx) < 35 && abs(dy) < 35) {
                    long long t = now_ms();
                    if (t - last_topbar_tap < 500 && start_x > 120 && start_x < 1120) {
                        sway_cmd(sock, "exec /usr/local/bin/omarchy-toggle-bar");
                        last_topbar_tap = 0;
                    } else {
                        last_topbar_tap = t;
                        sway_click(sock, last_x, last_y);
                    }
                } else {
                    sway_click(sock, last_x, last_y);
                }
            } else if (touching) {
                last_x = lx;
                last_y = ly;
            }
            prev_touch = touching;
            dirty = 0;
        }
    }
    return 0;
}
