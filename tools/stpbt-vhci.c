/*
 * stpbt-vhci.c - Bridge MediaTek /dev/stpbt (H4 stream) to Linux BlueZ via /dev/vhci (hci0)
 */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define HCI_COMMAND_PKT 0x01
#define HCI_ACLDATA_PKT 0x02
#define HCI_SCODATA_PKT 0x03
#define HCI_EVENT_PKT   0x04
#define HCI_VENDOR_PKT  0xff

#define RX_BUF_SIZE     8192

static volatile sig_atomic_t running = 1;

static void handle_sig(int sig) {
    (void)sig;
    running = 0;
}

static int open_retry(const char *path, int flags, int retries) {
    for (int i = 0; i < retries; i++) {
        int fd = open(path, flags);
        if (fd >= 0) return fd;
        usleep(200000);
    }
    return -1;
}

/*
 * Return expected total length of the H4 packet at buf[0..len-1],
 * 0 if more header bytes are needed, or -1 if buf[0] is not a valid H4 indicator.
 */
static int h4_packet_len(const uint8_t *buf, size_t len) {
    if (len < 1) return 0;
    switch (buf[0]) {
    case HCI_EVENT_PKT:
        if (len < 3) return 0;
        return 3 + (int)buf[2];
    case HCI_ACLDATA_PKT:
        if (len < 5) return 0;
        return 5 + (int)(buf[3] | ((uint16_t)buf[4] << 8));
    case HCI_SCODATA_PKT:
        if (len < 4) return 0;
        return 4 + (int)buf[3];
    default:
        return -1;
    }
}

int main(void) {
    signal(SIGINT, handle_sig);
    signal(SIGTERM, handle_sig);
    signal(SIGPIPE, SIG_IGN);

    int bt_fd = open_retry("/dev/stpbt", O_RDWR, 50);
    if (bt_fd < 0) {
        perror("open /dev/stpbt");
        return 1;
    }

    int vhci_fd = open_retry("/dev/vhci", O_RDWR, 50);
    if (vhci_fd < 0) {
        perror("open /dev/vhci");
        close(bt_fd);
        return 1;
    }

    /* Request creation of a primary BR/EDR+LE HCI controller (hci0) */
    uint8_t create_req[2] = { HCI_VENDOR_PKT, 0x00 };
    ssize_t cr = write(vhci_fd, create_req, sizeof(create_req));
    (void)cr;

    struct pollfd pfds[2] = {
        { .fd = vhci_fd, .events = POLLIN },
        { .fd = bt_fd,   .events = POLLIN },
    };

    uint8_t tx_buf[4096];
    uint8_t rx_buf[RX_BUF_SIZE];
    size_t rx_len = 0;

    while (running) {
        int r = poll(pfds, 2, 1000);
        if (r < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (r == 0) continue;

        /* BlueZ (kernel /dev/vhci) -> MediaTek CONSYS (/dev/stpbt) */
        if (pfds[0].revents & POLLIN) {
            ssize_t n = read(vhci_fd, tx_buf, sizeof(tx_buf));
            if (n > 0) {
                if (tx_buf[0] != HCI_VENDOR_PKT) {
                    ssize_t off = 0;
                    while (off < n) {
                        ssize_t w = write(bt_fd, tx_buf + off, (size_t)(n - off));
                        if (w < 0) {
                            if (errno == EINTR) continue;
                            perror("write /dev/stpbt");
                            break;
                        }
                        off += w;
                    }
                }
            } else if (n < 0 && errno != EAGAIN && errno != EINTR) {
                break;
            }
        }

        /* MediaTek CONSYS (/dev/stpbt H4 stream) -> BlueZ (/dev/vhci packet) */
        if (pfds[1].revents & POLLIN) {
            size_t avail = RX_BUF_SIZE - rx_len;
            if (avail > 1024) avail = 1024; /* Stay below MTK BT_read 2048 cap */
            if (avail == 0) {
                rx_len = 0;
                avail = 1024;
            }
            ssize_t n = read(bt_fd, rx_buf + rx_len, avail);
            if (n > 0) {
                rx_len += (size_t)n;
                size_t pos = 0;
                while (pos < rx_len) {
                    int plen = h4_packet_len(rx_buf + pos, rx_len - pos);
                    if (plen < 0) {
                        /* Resynchronise stream on unexpected byte */
                        pos++;
                        continue;
                    }
                    if (plen == 0 || (size_t)plen > (rx_len - pos)) {
                        break; /* Wait for more bytes */
                    }
                    uint8_t *pkt = rx_buf + pos;
                    /*
                     * MediaTek CONSYS_6761 firmware advertises LMP_SYNC_TRAIN
                     * (features[2][0] bit 2 = 0x04) in Read Local Extended Features
                     * (0x1004, page 2), but returns Unknown HCI Command (0x01) for
                     * Read Synchronization Train Parameters (0x0c77), causing Linux
                     * 4.19 hci_init4_req() to abort hci0 bring-up. Mask that bit.
                     */
                    if (plen >= 17 && pkt[0] == HCI_EVENT_PKT && pkt[1] == 0x0e &&
                        pkt[4] == 0x04 && pkt[5] == 0x10 && pkt[6] == 0x00 &&
                        pkt[7] == 0x02) {
                        pkt[9] &= (uint8_t)~0x04;
                    }
                    ssize_t w = write(vhci_fd, pkt, (size_t)plen);
                    if (w < 0 && errno != EAGAIN) {
                        perror("write /dev/vhci");
                    }
                    pos += (size_t)plen;
                }
                if (pos > 0) {
                    if (pos < rx_len) {
                        memmove(rx_buf, rx_buf + pos, rx_len - pos);
                    }
                    rx_len -= pos;
                }
            } else if (n < 0 && errno != EAGAIN && errno != EINTR) {
                break;
            }
        }

        if ((pfds[0].revents | pfds[1].revents) & (POLLERR | POLLHUP | POLLNVAL)) {
            break;
        }
    }

    close(vhci_fd);
    close(bt_fd);
    return 0;
}
