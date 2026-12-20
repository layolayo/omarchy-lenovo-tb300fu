#!/bin/bash
# SPDX-License-Identifier: MIT
# One-shot setup script for Lenovo Tab M8 4th Gen (TB300FU, MT6761)
# Run as root on an Arch Linux ARM (aarch64) + Omarchy + omamobile-shell rootfs.
set -euo pipefail

SRC_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "==> Installing required Arch Linux ARM packages..."
pacman -S --noconfirm --needed \
  socat webp-pixbuf-loader squeekboard brightnessctl \
  python-dbus python-gobject wl-clipboard qt6-imageformats \
  inotify-tools power-profiles-daemon mpv yt-dlp chromium grim wayvnc \
  nautilus libnotify sudo gpsd breeze-icons adwaita-icon-theme-legacy libvips ffmpegthumbnailer \
  v4l-utils libcamera libcamera-tools pipewire-libcamera gst-plugin-libcamera snapshot

echo "==> Updating yt-dlp to latest upstream release..."
curl -fsSL https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp \
  -o /usr/local/bin/yt-dlp && chmod +x /usr/local/bin/yt-dlp || true

echo "==> Installing TB300FU helper binaries..."
install -Dm755 "$SRC_DIR/bin/enable-tb300fu-audio" /usr/local/bin/enable-tb300fu-audio
install -Dm755 "$SRC_DIR/bin/tb300fu-autorotate" /usr/local/bin/tb300fu-autorotate
install -Dm755 "$SRC_DIR/bin/tb300fu-jackd" /usr/local/bin/tb300fu-jackd
install -Dm755 "$SRC_DIR/bin/tb300fu-idled" /usr/local/bin/tb300fu-idled
install -Dm755 "$SRC_DIR/bin/tb300fu-gpsd-bridge" /usr/local/bin/tb300fu-gpsd-bridge
install -Dm755 "$SRC_DIR/bin/tb300fu-power-profile" /usr/local/bin/tb300fu-power-profile
install -Dm755 "$SRC_DIR/bin/tb300fu-charger-ctl" /usr/local/bin/tb300fu-charger-ctl
install -Dm755 "$SRC_DIR/bin/tb300fu-usb-role" /usr/local/bin/tb300fu-usb-role
install -Dm755 "$SRC_DIR/bin/tb300fu-controls" /usr/local/bin/tb300fu-controls
install -Dm755 "$SRC_DIR/bin/camarchy" /usr/local/bin/camarchy
install -Dm755 "$SRC_DIR/bin/rotate-screen" /usr/local/bin/rotate-screen
install -Dm755 "$SRC_DIR/bin/start-omarchy" /usr/local/bin/start-omarchy
install -Dm755 "$SRC_DIR/bin/omamobile-gnss" /usr/local/bin/omamobile-gnss
install -Dm755 "$SRC_DIR/bin/play-clipboard-mpv" /usr/local/bin/play-clipboard-mpv
install -Dm755 "$SRC_DIR/bin/yay" /usr/local/bin/yay
install -Dm755 "$SRC_DIR/bin/chromium" /usr/local/bin/chromium
install -Dm755 "$SRC_DIR/bin/toggle-vnc" /usr/local/bin/toggle-vnc
install -Dm755 "$SRC_DIR/bin/toggle-headphones" /usr/local/bin/toggle-headphones
install -Dm755 "$SRC_DIR/bin/toggle-autobrightness" /usr/local/bin/toggle-autobrightness
install -Dm755 "$SRC_DIR/bin/toggle-cover-sleep" /usr/local/bin/toggle-cover-sleep
install -Dm755 "$SRC_DIR/bin/patch-tb300fu-quicksettings" /usr/local/bin/patch-tb300fu-quicksettings
install -Dm755 "$SRC_DIR/bin/patch-tb300fu-bar" /usr/local/bin/patch-tb300fu-bar
install -Dm755 "$SRC_DIR/bin/xdg-terminal-exec" /usr/local/bin/xdg-terminal-exec
install -Dm755 "$SRC_DIR/bin/tb300fu-selftest" /usr/local/bin/tb300fu-selftest
install -Dm755 "$SRC_DIR/bin/tb300fu-hwprobe" /usr/local/bin/tb300fu-hwprobe
install -Dm755 "$SRC_DIR/bin/omamobile-bt-addr" /usr/bin/omamobile-bt-addr

echo "==> Installing systemd units, drop-ins, D-Bus policy, sudoers, and WirePlumber soft-volume..."
install -Dm644 "$SRC_DIR/etc/systemd/system/tb300fu-wifi.service" /etc/systemd/system/tb300fu-wifi.service
install -Dm644 "$SRC_DIR/etc/systemd/system/tb300fu-audio.service" /etc/systemd/system/tb300fu-audio.service
install -Dm644 "$SRC_DIR/etc/systemd/system/tb300fu-autorotate.service" /etc/systemd/system/tb300fu-autorotate.service
install -Dm644 "$SRC_DIR/etc/systemd/system/tb300fu-jackd.service" /etc/systemd/system/tb300fu-jackd.service
install -Dm644 "$SRC_DIR/etc/systemd/system/tb300fu-idled.service" /etc/systemd/system/tb300fu-idled.service
install -Dm644 "$SRC_DIR/etc/systemd/system/tb300fu-gps.service" /etc/systemd/system/tb300fu-gps.service
install -Dm440 "$SRC_DIR/etc/sudoers.d/tb300fu-hardware" /etc/sudoers.d/tb300fu-hardware
install -Dm644 "$SRC_DIR/etc/NetworkManager/conf.d/99-tb300fu-stable-mac.conf" /etc/NetworkManager/conf.d/99-tb300fu-stable-mac.conf
install -Dm644 "$SRC_DIR/etc/systemd/system/mtk-bt.service" /etc/systemd/system/mtk-bt.service
install -Dm644 "$SRC_DIR/etc/systemd/system/tb300fu-sleep-mode.service" /etc/systemd/system/tb300fu-sleep-mode.service
install -Dm644 "$SRC_DIR/etc/systemd/system/bluetooth.service.d/type.conf" /etc/systemd/system/bluetooth.service.d/type.conf
install -Dm644 "$SRC_DIR/etc/systemd/system/power-profiles-daemon.service.d/type.conf" /etc/systemd/system/power-profiles-daemon.service.d/type.conf
install -Dm644 "$SRC_DIR/etc/systemd/logind.conf.d/power-key.conf" /etc/systemd/logind.conf.d/power-key.conf
install -Dm644 "$SRC_DIR/etc/systemd/system.conf.d/watchdog.conf" /etc/systemd/system.conf.d/watchdog.conf
install -Dm644 "$SRC_DIR/etc/dbus-1/system.d/net.hadess.SensorProxy.conf" /etc/dbus-1/system.d/net.hadess.SensorProxy.conf
install -Dm644 "$SRC_DIR/etc/systemd/user/omamobile-autorotate.service" /etc/systemd/user/omamobile-autorotate.service
install -Dm644 "$SRC_DIR/etc/wireplumber/wireplumber.conf.d/51-tb300fu-soft-volume.conf" /etc/wireplumber/wireplumber.conf.d/51-tb300fu-soft-volume.conf
install -Dm644 "$SRC_DIR/etc/wireplumber/wireplumber.conf.d/52-tb300fu-bluez.conf" /etc/wireplumber/wireplumber.conf.d/52-tb300fu-bluez.conf
install -Dm644 "$SRC_DIR/etc/wireplumber/wireplumber.conf.d/53-tb300fu-libcamera.conf" /etc/wireplumber/wireplumber.conf.d/53-tb300fu-libcamera.conf
install -Dm644 "$SRC_DIR/etc/systemd/user/wireplumber.service.d/tb300fu-camera.conf" /etc/systemd/user/wireplumber.service.d/tb300fu-camera.conf
install -Dm644 "$SRC_DIR/etc/udev/rules.d/99-tb300fu.rules" /etc/udev/rules.d/99-tb300fu.rules
install -Dm644 "$SRC_DIR/etc/environment.d/90-tb300fu-perf.conf" /etc/environment.d/90-tb300fu-perf.conf
install -Dm644 "$SRC_DIR/etc/tmpfiles.d/tb300fu.conf" /etc/tmpfiles.d/tb300fu.conf
install -Dm644 "$SRC_DIR/etc/libcamera/configuration.yaml" /etc/libcamera/configuration.yaml
install -Dm644 "$SRC_DIR/libcamera-ipa/gc02m1.yaml" /usr/share/libcamera/ipa/simple/gc02m1.yaml
install -Dm644 "$SRC_DIR/libcamera-ipa/sc501cs.yaml" /usr/share/libcamera/ipa/simple/sc501cs.yaml

echo "==> Installing ALSA UCM2 profile (stereo speakers, headphones, internal mic)..."
install -Dm644 "$SRC_DIR/alsa-ucm2/conf.d/mt6765-mt6357/lenovo-tb300fu.conf" /usr/share/alsa/ucm2/conf.d/mt6765-mt6357/lenovo-tb300fu.conf
install -Dm644 "$SRC_DIR/alsa-ucm2/Lenovo/tb300fu/HiFi.conf" /usr/share/alsa/ucm2/Lenovo/tb300fu/HiFi.conf

# Allow PipeWire and WirePlumber user services to run as root
for u in pipewire.service pipewire.socket pipewire-pulse.service pipewire-pulse.socket wireplumber.service; do
  mkdir -p "/etc/systemd/user/${u}.d"
  printf '[Unit]\nConditionUser=\n' > "/etc/systemd/user/${u}.d/allow-root.conf"
done

TARGET_USER="${TB300FU_USER:-matthew}"
TARGET_HOME="/home/$TARGET_USER"
getent group i2c >/dev/null || groupadd -r i2c
id "$TARGET_USER" >/dev/null 2>&1 && usermod -aG wheel,audio,input,video,seat,render,storage,rfkill,i2c "$TARGET_USER" || true

echo "==> Installing Hyprland, Omarchy, GTK, Chromium, mpv, and desktop entries for $TARGET_USER..."
mkdir -p "$TARGET_HOME/.config/hypr" "$TARGET_HOME/.config/gtk-3.0" "$TARGET_HOME/.config/omarchy/extensions" "$TARGET_HOME/.config/omamobile" "$TARGET_HOME/.config/mpv" "$TARGET_HOME/.local/share/applications"
if [ -x /usr/bin/omamobile-setup-user ] && id "$TARGET_USER" >/dev/null 2>&1; then
  su - "$TARGET_USER" -c "/usr/bin/omamobile-setup-user" 2>/dev/null || true
fi
if [ -d /usr/share/omarchy/config ]; then
  cp -rn /usr/share/omarchy/config/. "$TARGET_HOME/.config/" 2>/dev/null || true
fi
if [ -d /usr/share/omarchy/migrations ]; then
  mkdir -p "$TARGET_HOME/.local/state/omarchy/migrations"
  for mf in /usr/share/omarchy/migrations/*.sh; do
    [ -e "$mf" ] && touch "$TARGET_HOME/.local/state/omarchy/migrations/$(basename "$mf")"
  done
fi
install -Dm644 "$SRC_DIR/omamobile/quicksettings.json" "$TARGET_HOME/.config/omamobile/quicksettings.json"
/usr/local/bin/patch-tb300fu-quicksettings || true
/usr/local/bin/patch-tb300fu-bar || true
install -Dm644 "$SRC_DIR/hypr/looknfeel.lua" "$TARGET_HOME/.config/hypr/looknfeel.lua"
install -Dm644 "$SRC_DIR/hypr/monitors.lua" "$TARGET_HOME/.config/hypr/monitors.lua"
install -Dm644 "$SRC_DIR/hypr/input.lua" "$TARGET_HOME/.config/hypr/input.lua"
install -Dm644 "$SRC_DIR/hypr/autostart.lua" "$TARGET_HOME/.config/hypr/autostart.lua"
install -Dm644 "$SRC_DIR/gtk-3.0/gtk.css" "$TARGET_HOME/.config/gtk-3.0/gtk.css"
install -Dm644 "$SRC_DIR/omarchy/shell.json" "$TARGET_HOME/.config/omarchy/shell.json"
install -Dm644 "$SRC_DIR/omarchy/extensions/omarchy-menu.jsonc" "$TARGET_HOME/.config/omarchy/extensions/omarchy-menu.jsonc"
install -Dm644 "$SRC_DIR/mpv/mpv.conf" "$TARGET_HOME/.config/mpv/mpv.conf"
install -Dm644 "$SRC_DIR/chromium-flags.conf" "$TARGET_HOME/.config/chromium-flags.conf"
install -Dm644 "$SRC_DIR/applications/rotate-screen.desktop" /usr/share/applications/rotate-screen.desktop
install -Dm644 "$SRC_DIR/applications/play-video.desktop" /usr/share/applications/play-video.desktop
install -Dm644 "$SRC_DIR/applications/camarchy.desktop" /usr/share/applications/camarchy.desktop
install -Dm644 "$SRC_DIR/applications/tb300fu-controls.desktop" /usr/share/applications/tb300fu-controls.desktop
install -Dm644 "$SRC_DIR/applications/omarchy-themes.desktop" /usr/share/applications/omarchy-themes.desktop
cp -f /usr/share/applications/rotate-screen.desktop /usr/share/applications/play-video.desktop /usr/share/applications/camarchy.desktop /usr/share/applications/tb300fu-controls.desktop /usr/share/applications/omarchy-themes.desktop "$TARGET_HOME/.local/share/applications/"
id "$TARGET_USER" >/dev/null 2>&1 && chown -R "$TARGET_USER:$TARGET_USER" "$TARGET_HOME" || true

# Silence Wi-Fi-only cellular/call watchers if installed
for w in omamobile-cell-watch omamobile-call-watch; do
  if [ -x "/usr/bin/$w" ] && [ ! -e "/usr/bin/${w}.orig" ]; then
    mv "/usr/bin/$w" "/usr/bin/${w}.orig"
    printf '#!/bin/sh\nexec sleep infinity\n' > "/usr/bin/$w"
    chmod +x "/usr/bin/$w"
  fi
done

echo "==> Enabling services, linger, BlueZ auto-enable, and 2 GB swapfile..."
sed -i 's/^#NameResolving = true/NameResolving = true/; s/^#AutoEnable=true/AutoEnable=true/' /etc/bluetooth/main.conf 2>/dev/null || true
mkdir -p /var/lib/systemd/linger && touch "/var/lib/systemd/linger/$TARGET_USER"
rm -f /var/lib/systemd/linger/root
systemd-tmpfiles --create /etc/tmpfiles.d/tb300fu.conf 2>/dev/null || true
udevadm control --reload-rules 2>/dev/null || true

if [ ! -f /swapfile ]; then
  fallocate -l 2G /swapfile && chmod 600 /swapfile && mkswap /swapfile >/dev/null
fi
swapon /swapfile 2>/dev/null || true
grep -q '/swapfile' /etc/fstab || echo '/swapfile none swap defaults 0 0' >> /etc/fstab

mkdir -p /etc/systemd/zram-generator.conf.d
ln -sf /dev/null /etc/systemd/zram-generator.conf.d/90-omarchy.conf
ln -sf /dev/null /etc/systemd/zram-generator.conf.d/91-omamobile.conf

systemctl daemon-reload
systemctl mask iio-sensor-proxy.service 2>/dev/null || true
systemctl enable dbus-broker.service tb300fu-wifi.service tb300fu-audio.service tb300fu-autorotate.service tb300fu-jackd.service tb300fu-idled.service tb300fu-sleep-mode.service mtk-bt.service bluetooth.service power-profiles-daemon.service upower.service seatd.service systemd-timesyncd.service
update-desktop-database /usr/share/applications /root/.local/share/applications 2>/dev/null || true

echo "==> TB300FU Omarchy setup complete! Reboot to apply all services."
