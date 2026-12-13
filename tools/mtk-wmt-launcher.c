#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define COMBO_IOCTL_SET_CHIP_ID       0x40047701
#define COMBO_IOCTL_GET_SOC_CHIP_ID   0x80047703
#define COMBO_IOCTL_DO_MODULE_INIT    0x80047704

#define WMT_IOCTL_SET_PATCH_NAME      0x4008a004
#define WMT_IOCTL_SET_STP_MODE        0x4004a005
#define WMT_IOCTL_SET_PATCH_NUM       0x4004a00e
#define WMT_IOCTL_SET_PATCH_INFO      0x4008a00f
#define WMT_IOCTL_WMT_CFG_NAME        0xc008a015
#define WMT_IOCTL_WMT_QUERY_CHIPID    0x8004a016
#define WMT_IOCTL_WMT_TELL_CHIPID     0x4004a017
#define WMT_IOCTL_SET_ROM_PATCH_INFO  0x4008a01f

struct wmt_patch_info {
    uint32_t dowloadSeq;
    uint8_t addRess[4];
    char patchName[256];
};

struct wmt_rom_patch_info {
    uint32_t type;
    uint8_t addRess[4];
    char patchName[256];
};

static void reg_rom_patch(int wfd, uint32_t type, const char *name, FILE *log) {
    struct wmt_rom_patch_info info;
    memset(&info, 0, sizeof(info));
    info.type = type;
    strncpy(info.patchName, name, sizeof(info.patchName) - 1);
    int r = ioctl(wfd, WMT_IOCTL_SET_ROM_PATCH_INFO, &info);
    if (log) { fprintf(log, "rom_patch type=%u name=%s ret=%d\n", type, name, r); fflush(log); }
}

static void set_srh_patch(int wfd, FILE *log) {
    char patch[256] = "soc1_0_patch_mcu_1_1_hdr.bin";
    ioctl(wfd, WMT_IOCTL_SET_PATCH_NAME, patch);
    int r_num = ioctl(wfd, WMT_IOCTL_SET_PATCH_NUM, 1);
    struct wmt_patch_info pinfo;
    memset(&pinfo, 0, sizeof(pinfo));
    pinfo.dowloadSeq = 1;
    strncpy(pinfo.patchName, patch, sizeof(pinfo.patchName) - 1);
    int r_inf = ioctl(wfd, WMT_IOCTL_SET_PATCH_INFO, &pinfo);
    if (log) { fprintf(log, "srh_patch set_num=%d set_info=%d\n", r_num, r_inf); fflush(log); }
}

int main(void) {
    FILE *log = fopen("/tmp/wmt-launcher.log", "w");
    int dfd = open("/dev/wmtdetect", O_RDWR);
    if (dfd >= 0) {
        int chip = ioctl(dfd, COMBO_IOCTL_GET_SOC_CHIP_ID, 0);
        if (chip > 0) {
            ioctl(dfd, COMBO_IOCTL_SET_CHIP_ID, chip);
            ioctl(dfd, COMBO_IOCTL_DO_MODULE_INIT, chip);
        }
        close(dfd);
    }

    int wfd = -1;
    for (int i = 0; i < 30; i++) {
        wfd = open("/dev/stpwmt", O_RDWR);
        if (wfd >= 0) break;
        usleep(200000);
    }
    if (wfd < 0) return 1;

    int chip = ioctl(wfd, WMT_IOCTL_WMT_QUERY_CHIPID, 0);
    if (chip > 0) ioctl(wfd, WMT_IOCTL_WMT_TELL_CHIPID, chip);
    ioctl(wfd, WMT_IOCTL_SET_STP_MODE, 0x13);

    char cfg[256] = "WMT_SOC.cfg";
    ioctl(wfd, WMT_IOCTL_WMT_CFG_NAME, cfg);

    reg_rom_patch(wfd, 0, "soc1_0_ram_bt_1_1_hdr.bin", log);
    reg_rom_patch(wfd, 3, "soc1_0_ram_wifi_1_1_hdr.bin", log);
    reg_rom_patch(wfd, 4, "soc1_0_ram_mcu_1_1_hdr.bin", log);
    set_srh_patch(wfd, log);

    struct pollfd pfd = { .fd = wfd, .events = POLLIN };
    char buf[256];
    while (1) {
        if (poll(&pfd, 1, 1000) > 0 && (pfd.revents & POLLIN)) {
            memset(buf, 0, sizeof(buf));
            ssize_t n = read(wfd, buf, sizeof(buf) - 1);
            if (n > 0) {
                if (log) { fprintf(log, "CMD: [%s]\n", buf); fflush(log); }
                if (strstr(buf, "srh_patch")) {
                    set_srh_patch(wfd, log);
                }
                write(wfd, "ok", 2);
            }
        }
    }
    return 0;
}
