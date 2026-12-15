#!/bin/sh
set -e
cd "$(dirname "$0")/.."
mkdtboimg create mt6761-lenovo-tb300fu.dttable mt6761-lenovo-tb300fu.dtb
mkbootimg \
  --kernel Image-7.3.gz \
  --ramdisk initramfs-arm64.cpio.gz \
  --dtb mt6761-lenovo-tb300fu.dttable \
  --header_version 2 \
  --base 0x40078000 \
  --kernel_offset 0x00008000 \
  --ramdisk_offset 0x11a88000 \
  --second_offset 0x00000000 \
  --tags_offset 0x07808000 \
  --dtb_offset 0x07808000 \
  --pagesize 2048 \
  --os_version 12.0.0 \
  --os_patch_level 2024-09 \
  --cmdline "bootopt=64S3,32S1,64S1 clk_ignore_unused rdinit=/init console=tty0 quiet loglevel=1 vt.global_cursor_default=0" \
  -o linux-7.3-boot.img
