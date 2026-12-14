o.launch_on_start("swaybg -i /usr/share/omarchy/themes/tokyo-night/backgrounds/0-liftoff.webp -m fill")
o.launch_on_start("sh -c 'gsettings set org.gnome.desktop.a11y.applications screen-keyboard-enabled true; sleep 1; command -v omamobile-osk >/dev/null && exec omamobile-osk; exec squeekboard'")
