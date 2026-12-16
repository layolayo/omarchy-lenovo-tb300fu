#!/bin/bash
# SPDX-License-Identifier: MIT
# Personal post-install customisation for Matthew's Lenovo Tab M8 4th Gen (TB300FU).
# Run as root on top of a clean Arch Linux ARM + Omarchy + omamobile-device-tb300fu install.
set -euo pipefail

TARGET_USER="${TB300FU_USER:-matthew}"
TARGET_HOME="/home/$TARGET_USER"
HOSTNAME_TARGET="${TB300FU_HOSTNAME:-omarchy-tab-m8}"
TIMEZONE_TARGET="${TB300FU_TIMEZONE:-Europe/London}"
THEME_TARGET="${TB300FU_THEME:-tokyo-night}"
ASSETS_TAR="${1:-}"

echo "==> Setting hostname ($HOSTNAME_TARGET) and timezone ($TIMEZONE_TARGET)..."
echo "$HOSTNAME_TARGET" > /etc/hostname
hostnamectl set-hostname "$HOSTNAME_TARGET" 2>/dev/null || true
grep -q "$HOSTNAME_TARGET" /etc/hosts || printf '127.0.1.1\t%s\n' "$HOSTNAME_TARGET" >> /etc/hosts
ln -sfn "/usr/share/zoneinfo/$TIMEZONE_TARGET" /etc/localtime

echo "==> Configuring British English locale (en_GB.UTF-8)..."
if grep -q '^#en_GB.UTF-8 UTF-8' /etc/locale.gen 2>/dev/null; then
  sed -i 's/^#en_GB.UTF-8 UTF-8/en_GB.UTF-8 UTF-8/' /etc/locale.gen
  locale-gen >/dev/null 2>&1 || true
fi
printf 'LANG=en_GB.UTF-8\n' > /etc/locale.conf

echo "==> Setting Omarchy theme ($THEME_TARGET) and marking migrations complete..."
mkdir -p "$TARGET_HOME/.config/omarchy/current" "$TARGET_HOME/.local/state/omarchy/migrations"
if [ -d "/usr/share/omarchy/themes/$THEME_TARGET" ]; then
  ln -sfn "/usr/share/omarchy/themes/$THEME_TARGET" "$TARGET_HOME/.config/omarchy/current/theme"
  bg=$(find "/usr/share/omarchy/themes/$THEME_TARGET/backgrounds" -maxdepth 1 -type f | sort | head -n 1 || true)
  [ -n "$bg" ] && ln -sfn "$bg" "$TARGET_HOME/.config/omarchy/current/background"
fi
if [ -d /usr/share/omarchy/migrations ]; then
  for mf in /usr/share/omarchy/migrations/*.sh; do
    [ -e "$mf" ] && touch "$TARGET_HOME/.local/state/omarchy/migrations/$(basename "$mf")"
  done
fi
chown -R "$TARGET_USER:$TARGET_USER" "$TARGET_HOME/.config/omarchy" "$TARGET_HOME/.local/state/omarchy"

echo "==> Installing Tailscale..."
pacman -S --noconfirm --needed tailscale

if [ -n "$ASSETS_TAR" ] && [ -f "$ASSETS_TAR" ]; then
  echo "==> Restoring personal assets (Roger That boot/shutdown splash & Tailscale state)..."
  systemctl stop tailscaled.service 2>/dev/null || true
  tar --no-overwrite-dir -xzf "$ASSETS_TAR" -C /
  chown -R root:root /usr/local/share/tb300fu /etc/systemd/system/tb300fu-bootsplash.service /usr/lib/systemd/system-shutdown/tb300fu-splash.sh /var/lib/tailscale 2>/dev/null || true
  chmod 755 /usr/lib/systemd/system-shutdown/tb300fu-splash.sh 2>/dev/null || true
fi

systemctl daemon-reload
[ -f /etc/systemd/system/tb300fu-bootsplash.service ] && systemctl enable tb300fu-bootsplash.service
systemctl enable --now tailscaled.service

echo "==> Personal TB300FU customisation complete!"
