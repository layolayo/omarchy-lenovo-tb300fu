# `omamobile-device-tb300fu`

Device-specific userspace scripts, systemd services, and Hyprland / PipeWire / `squeekboard` configuration for running **Omarchy + Omamobile** on the **Lenovo Tab M8 4th Gen (`TB300FU`, MediaTek `MT6761` / `MT8166B`)**.

## Contents
| Path | Destination | Purpose |
| :--- | :--- | :--- |
| `bin/enable-tb300fu-audio` + `etc/systemd/system/tb300fu-audio.service` | `/usr/local/bin`, `/etc/systemd/system` | Powers on dual `AW87390` (`PID 0x76`) stereo speaker amplifiers on `i2c-3` (`0x58`, `0x59`) and routes `MT6357` DAC outputs |
| `bin/tb300fu-autorotate` + `etc/systemd/system/tb300fu-autorotate.service` | `/usr/local/bin`, `/etc/systemd/system` | Reads 3-axis gravity from the `MC3416`/`MC3419` accelerometer (`i2c-1` `0x4c`) via `I2C_RDWR` repeated start and rotates both `DSI-1` and `edt-ft5406` touch across all 4 orientations (respecting `~/.local/state/omamobile/rotation-lock`) |
| `bin/rotate-screen` | `/usr/local/bin` | Manual 1-tap Portrait (`0`) ↔ Landscape (`3`) toggle syncing `monitors.lua` and `input.lua` |
| `bin/start-omarchy` | `/usr/local/bin` | Sets `GPIO 0` to `INPUT` and binds `edt_ft5x06` (`0-0038`), selects `mediatek-drm`, and launches `Hyprland` with `llvmpipe` (`LP_NUM_THREADS=2`) on the unified session bus |
| `bin/omamobile-gnss` | `/usr/local/bin` | Clean `{"available":false,"enabled":false}` stub for this Wi-Fi-only tablet |
| `etc/systemd/system/mtk-bt.service` | `/etc/systemd/system` | Loads modular `btmtk_wmt.ko` after WMT/`wlan0` initialisation and runs `omamobile-bt-addr hci0` |
| `etc/systemd/system/bluetooth.service.d/type.conf` | `/etc/systemd/system/bluetooth.service.d` | Sets `Type=simple` so `bluetoothd` never hits the 90 s D-Bus start timeout |
| `etc/systemd/system/power-profiles-daemon.service.d/type.conf` | `/etc/systemd/system/power-profiles-daemon.service.d` | Sets `Type=simple` for `power-profiles-daemon` |
| `etc/systemd/logind.conf.d/power-key.conf` | `/etc/systemd/logind.conf.d` | Ignores short Power button presses (`HandlePowerKeyLongPress=poweroff`) |
| `etc/wireplumber/wireplumber.conf.d/51-tb300fu-soft-volume.conf` | `/etc/wireplumber/wireplumber.conf.d` | Enables PipeWire `api.alsa.soft-mixer = true` for smooth `0–100%` volume scaling |
| `hypr/*.lua` | `~/.config/hypr/` | Edge-to-edge tablet tiling rules, `llvmpipe` compositor optimisations (`cm_enabled = false`, `direct_scanout = 1`), `squeekboard` action-row keybinds, and synced `DSI-1` / touch transforms |
| `gtk-3.0/gtk.css` | `~/.config/gtk-3.0/` | Proportional `squeekboard` keycap font sizing for an 8-inch `800×1280` display |
