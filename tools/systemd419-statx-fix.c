/*
 * systemd419-statx-fix.c - Synthesise STATX_MNT_ID / STATX_MNT_ID_UNIQUE for
 * systemd 258+/259 (libudev, systemd-udevd, NetworkManager) on Linux 4.19.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>

#ifndef STATX_MNT_ID
#define STATX_MNT_ID 0x00001000U
#endif
#ifndef STATX_MNT_ID_UNIQUE
#define STATX_MNT_ID_UNIQUE 0x00004000U
#endif

typedef int (*statx_fn_t)(int, const char *, int, unsigned int, struct statx *);

int statx(int dirfd, const char *pathname, int flags, unsigned int mask, struct statx *statxbuf) {
    static statx_fn_t real_statx = NULL;
    if (!real_statx) real_statx = (statx_fn_t)dlsym(RTLD_NEXT, "statx");

    int r = real_statx(dirfd, pathname, flags, mask, statxbuf);
    if (r == 0 && statxbuf && (mask & (STATX_MNT_ID | STATX_MNT_ID_UNIQUE))) {
        if (!(statxbuf->stx_mask & (STATX_MNT_ID | STATX_MNT_ID_UNIQUE))) {
            uint64_t mnt = (((uint64_t)statxbuf->stx_dev_major << 20) |
                            (uint64_t)statxbuf->stx_dev_minor) + 1;
            statxbuf->stx_mnt_id = mnt;
            statxbuf->stx_mask |= (mask & (STATX_MNT_ID | STATX_MNT_ID_UNIQUE));
        }
    }
    return r;
}

int udev_device_get_is_initialized(void *udev_device) {
    (void)udev_device;
    return 1;
}
