# Omarchy Linux for Lenovo Tab M8 4th Gen (`TB300FU`)

Bare-metal 64-bit (`aarch64`) **Arch Linux ARM + Omarchy + Omamobile** port for the **Lenovo Tab M8 4th Gen (`TB300FU_S_EEA`, MediaTek `MT8166B` / `MT6761`)**, running on **Linux `7.3.5`** (`TMartinPPC/android-kernel-mt6765-rabbitr1`, `achilles6` branch) with native `systemd 259`, `Hyprland 0.57.2`, `quickshell` (`omamobile-shell`), `PipeWire`, `NetworkManager`, and `BlueZ`.

## Hardware Summary (`TB300FU_S_EEA`)
- **SoC:** MediaTek `MT8166B` / `MT6761` (quad-core 64-bit ARM Cortex-A53 @ 1.962 GHz)
- **RAM / Storage:** 3 GB LPDDR4 (+ 1.5 GB `zstd` zram swap) / 32 GB eMMC (`HS200`)
- **Display & Touch (In-Cell):** BOE WXGA `800×1280` @ 60 Hz (`ft8201m_wxga_vdo_incell_boe`, `mediatek-drm` `DSI-1`) + `edt-ft5406` touchscreen
- **Backlight / LCD Bias:** `sgm37604a@36` + `tps65132@3e` on `i2c-6` (`brightnessctl` native)
- **Wi-Fi / Bluetooth:** MediaTek `CONSYS_6761` (`gen4m` `wlan0` + modular `btmtk_wmt.ko` `hci0`)
- **Audio:** `MT6765/MT6357` AFE + dual `AW87390` (`PID 0x76`) stereo speaker amplifiers on `i2c-3` (`0x58`, `0x59`) + `PipeWire` / `WirePlumber`
- **Power / Battery:** `MT6357` PMIC fuel gauge (`mt6357-gauge` OCV capacity + shunt-current status)
- **GPU:** Imagination PowerVR Rogue GE8300 (desktop currently software-rendered via Mesa `llvmpipe` pending open-source userspace driver)

## Verified Hardware Matrix (Linux `7.3.5`)
- [x] **60 Hz Native Display (`mediatek-drm` `DSI-1`):** BOE `ft8201m` panel driver (`800×1280@60Hz`, `72.991 MHz`), clean framebuffer without LK Orange State overlay
- [x] **Touchscreen (`edt-ft5406`):** `GPIO 0` IRQ + `GPIO 174` reset, Portrait & Landscape (`transform = 3`) sync
- [x] **Hardware Backlight (`sgm37604a`):** `/sys/class/backlight/6-0036` (`0–4095`) wired to `brightnessctl` and Quick Settings slider
- [x] **Wi-Fi (`CONSYS` `gen4m` `wlan0`):** native `NetworkManager` auto-connect + Tailscale
- [x] **Bluetooth (`CONSYS` `btmtk_wmt.ko` `hci0`):** native BlueZ 5.88 (`BR/EDR + LE`), deterministic MAC via `omamobile-bt-addr`
- [x] **Stereo Speaker Audio (`MT6357` + dual `AW87390`):** `i2c-3` `0x58`/`0x59` amplifiers + `PipeWire` / `WirePlumber` smooth `0–100%` soft-mixer volume
- [x] **Dynamic CPU Frequency Scaling (`mtk-cpufreq`):** quad-core `MT6761` (`cpu0–3`), `900 MHz → 1.962 GHz` (`schedutil`, `vproc = 1.025 V`, `vsram-proc = 1.125 V`)
- [x] **Battery Gauge (`mt6357-gauge`):** live OCV percentage (`0–100%`), pack voltage, temperature, and charging/discharging status in UPower
- [x] **Hardware Keys:** Power (`HandlePowerKey=ignore`), Volume Up (`mt6779-keypad`), Volume Down (`MT6357` PMIC `key-home`)
- [x] **eMMC (`HS200`) & 3-Second Wi-Fi OTA Kernel Flashing:** native `/dev/disk/by-partlabel/boot_a` writes directly from Linux
- [x] **Desktop Stack:** `Hyprland 0.57.2` + `omamobile-shell` + `squeekboard` + `foot` + `Chromium`

## Key Device Tree & Kernel Patches (`Linux 7.3.5`)
- **`dts/mt6761-lenovo-tb300fu.dts`**:
  - `MT6761` GICR base (`0x0c080000`) and complete `-56` SPI IRQ remap across all peripherals (`systimer`, `pio`, `pwrap`, `keypad`, `iommu`, `gce`, `auxadc`, `uart0`, `i2c0..6`, `usb2`, `mmc0/1`, `afe`, `btif`, `consys`, `wifi`, `mmsys`, `disp_mutex`, `ovl`, `rdma`, `dsi`).
  - Quad-core `cpu0–3` topology (deleted phantom `MT6765` `cpu4–7` and `cpu-little-thermal`), `MT6761` `mcucfg` compatible (`0x7c0`), `cluster0_opp` capped at `1.962 GHz @ 1.025 V`.
  - `&spm` with `DISP` + `CONN` power domains (`MT6765` `CAM`/`VCODEC` subdomains removed).
  - `&i2c6` `sgm37604a@36` backlight (`GPIO 153`) + `tps65132@3e` LCD bias (`GPIO 168`/`173`), `&i2c3` (`400 kHz`) for dual `AW87390` speaker amps (`0x58`/`0x59`), `&mt6357_pmic/keys/key-home` mapped to `KEY_VOLUMEDOWN`.
- **`patches/0003-mt6761-apmixedsys-plls.patch`**: `MT6761` `apmixedsys` PLL register map (`armpll=0x030C`, `mainpll=0x0228`, `mmpll=0x0330`, `msdcpll=0x0350`, etc.) and `mediatek,mt6761-mcucfg` single-cluster CPU clock mux at `0x7c0` (`CKDIV1_LL_CFG`).
- **`patches/0004-panel-ft8201m-tb300fu.patch`**: BOE `lenovo,tb300fu-ft8201m` `800×1280@60Hz` MIPI DSI panel support in `panel-himax-hx83102.c`.
- **`patches/0005-mt6357-gauge-ocv-capacity.patch`**: Enables OCV-based `POWER_SUPPLY_PROP_CAPACITY` and shunt-current `POWER_SUPPLY_PROP_STATUS` on `mt6357-gauge` without requiring a `bq25601` charger supplier node.
- **`configs/linux-7.3-tb300fu.config`**: Complete `aarch64` Linux `7.3.5` kernel configuration (including `CONFIG_MTK_CONN_BT=m` so `btmtk_wmt.ko` loads cleanly after WMT firmware initialisation).

## Reproducing Backup & Unlock (`mtkclient`)
1. Clone [bkerler/mtkclient](https://github.com/bkerler/mtkclient) into `mtkclient/` and set up its Python virtualenv.
2. Dump stock partitions in MediaTek BROM mode (power off tablet, hold **Vol Down**, plug in USB):
   ```bash
   cd mtkclient && sudo .venv/bin/python mtk.py r \
     boot_a,boot_b,vendor_boot_a,dtbo_a,vbmeta_a,lk_a,seccfg,nvram \
     ../backup/boot_a.img,../backup/boot_b.img,../backup/vendor_boot_a.img,../backup/dtbo_a.img,../backup/vbmeta_a.img,../backup/lk_a.img,../backup/seccfg.img,../backup/nvram.img
   ```
3. Unlock bootloader:
   ```bash
   sudo .venv/bin/python mtk.py da seccfg unlock
   ```
4. Flash `boot_a` (or OTA-flash directly from Linux via `dd if=linux-7.3-boot.img of=/dev/disk/by-partlabel/boot_a bs=1M conv=fsync`):
   ```bash
   sudo mtkclient/.venv/bin/python3 mtkclient/mtk.py w boot_a linux-7.3-boot.img
   sudo mtkclient/.venv/bin/python3 mtkclient/mtk.py reset
   ```
