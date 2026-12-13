# Omarchy Linux for Lenovo Tab M8 4th Gen (`TB300FU`)

> **Work in Progress:** Active bare-metal 64-bit (`aarch64`) Linux & Omarchy bring-up for the Lenovo Tab M8 4th Gen (`TB300FU` / MediaTek `MT8166B` / `MT6761`).

## Hardware Summary (`TB300FU_S_EEA`)
- **SoC:** MediaTek `MT8166B` / `MT6761` (quad-core 64-bit ARM Cortex-A53 @ 2.0 GHz; shipped with 32-bit Android 13, 64-bit EL3 ATF)
- **RAM / Storage:** 3 GB LPDDR4 / 32 GB eMMC (A/B partition slots: `boot_a`/`boot_b`, `vbmeta_a`/`vbmeta_b`, `dtbo_a`/`dtbo_b`)
- **Display & Touch (In-Cell):** BOE WXGA `800×1280` (`ft8201m_wxga_vdo_incell_boe` / `hx83102p_wxga_vdo_incell_boe`)
- **GPU:** Imagination PowerVR Rogue GE8300 (`rgx clark`)
- **Wi-Fi / BT:** MediaTek `CONSYS_6761`

## Verified Milestones
- [x] Full eMMC backup via `mtkclient` BROM mode (`boot_a`, `boot_b`, `vendor_boot_a`, `dtbo_a`, `vbmeta_a`, `lk_a`, `seccfg`, `nvram`)
- [x] Bootloader unlocked via `mtkclient da seccfg unlock`
- [x] **100% Bare-Metal GNU/Linux boot** (zero Android) with live `/dev/fb0`, `/dev/dri/card0`, `/dev/dri/renderD128`, `/dev/input/event0..9`, and USB RNDIS networking (`172.16.42.1`)
- [x] 64-bit `aarch64` kernel (`tc422_64_wifi_defconfig` + `systemd`/Wayland/VT configs) compiled & verified on bare metal
- [x] Arch Linux ARM (`aarch64`) + Omarchy userland rootfs on eMMC (standalone boot with display, touchscreen, and Sway desktop)
- [x] `charger_thread` 100% CPU busy-loop fixed (`patches/0001-mtk_charger-fix-notifier-list-cycle.patch`) — all 4 Cortex-A53 cores idle cleanly
- [x] On-board MediaTek `CONSYS_6761` Wi-Fi (`wlan0` scanning 2.4 GHz & 5 GHz SSIDs) and Bluetooth (`/dev/stpbt` responding to HCI Reset) working and persisting across reboot

## Key Fixes Included
- **`patches/0001-mtk_charger-fix-notifier-list-cycle.patch`**: Fixes `charger_thread` pinning a CPU core at 100% inside `notifier_chain_register()`. `mtk_charger.c` previously reused a single `struct notifier_block` across up to four charging algorithm SRCU chains and re-registered it on every retry, creating a circular linked list (`nb->next = nb`). Each algorithm slot now uses its own `chg_alg_nb[idx]` entry and verifies `primary_chg` before registration.
- **`patches/0002-consys-6761-wmt-and-wlan-gen4m.patch` & `tools/mtk-wmt-launcher.c`**:
  - Loads `soc1_0` ROM patch target addresses directly from firmware header bytes `0x19..0x1b` so RF calibration succeeds (`WMT_ERRCODE_CALIBRATION_FAIL` resolved).
  - Sets `WMT_IOCTL_SET_STP_MODE` to `0x23` (`STP_BTIF_FULL | WMT_FM_COMM`) so WMT software initialisation completes cleanly.
  - Guards `wlan_drv_gen4m` module init with `!defined(MODULE)`, adds `plat/mt6761/plat_priv.c` so `kalSetDrvEmiMpuProtection()` configures EMI MPU region 29 for `wifi-reserve-memory`, and syncs `gConEmiPhyBaseFinal` from `gConEmiPhyBase` in `fw_dl.c` so EMI firmware sections download cleanly regardless of module load order.
  - Persists Wi-Fi and Bluetooth bring-up across reboot via `tools/start-wifi` (invoked on boot by `start-omarchy` and mirrored in `configs/mtk-connectivity.service`).

## Reproducing the Backup & Unlock
1. Clone [bkerler/mtkclient](https://github.com/bkerler/mtkclient) into `mtkclient/` and set up its Python venv.
2. Dump stock partitions in MediaTek BROM mode (power off tablet, hold **Vol Up + Vol Down**, plug in USB):
   ```bash
   cd mtkclient && sudo .venv/bin/python mtk.py r \
     boot_a,boot_b,vendor_boot_a,dtbo_a,vbmeta_a,lk_a,seccfg,nvram \
     ../backup/boot_a.img,../backup/boot_b.img,../backup/vendor_boot_a.img,../backup/dtbo_a.img,../backup/vbmeta_a.img,../backup/lk_a.img,../backup/seccfg.img,../backup/nvram.img
   ```
3. Unlock bootloader:
   ```bash
   sudo .venv/bin/python mtk.py da seccfg unlock
   ```

## Kernel Source
Download Lenovo's official GPL source archive for **Lenovo Tab M8 (4th Gen) (`TB300FU`, `s001024_220825_row`)** from the [Lenovo Open Source Portal](https://support.lenovo.com/) (search `Tab M8`), extract `kernel-4.19/`, and build with `ARCH=arm64` using `tc422_64_wifi_defconfig` plus `stock-kernel.config` reference.
