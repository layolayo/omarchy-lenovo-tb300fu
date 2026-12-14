-- Edge-to-edge mobile/tablet window rules (from omamobile phone.lua)
hl.window_rule({ match = { class = ".*" }, tag = "-floating-window" })
hl.window_rule({ match = { class = ".*" }, maximize = true })
hl.window_rule({ match = { class = ".*" }, tag = "-default-opacity", opacity = "1 1" })
hl.window_rule({
  match = { class = "^(org\\.omarchy\\.(terminal|bash|btop)|TUI\\.float|foot)$" },
  float = false,
  maximize = true,
})
hl.config({
  general = { gaps_in = 0, gaps_out = 0, border_size = 0 },
  animations = { enabled = false },
  decoration = {
    blur = { enabled = false },
    shadow = { enabled = false },
  },
  render = {
    direct_scanout = 1,
    cm_enabled = false,
  },
  misc = {
    disable_hyprland_logo = true,
    disable_splash_rendering = true,
    animate_manual_resizes = false,
    animate_mouse_windowdragging = false,
    exit_window_retains_fullscreen = true,
  },
})

-- Squeekboard action-row buttons (Hide, Paste, Emoji, Languages)
local osk_device = "hl-virtual-keyboard-squeekboard"
local osk_only = { inclusive = true, list = { osk_device } }
hl.device({ name = osk_device, resolve_binds_by_sym = true })
o.bind("XF86Paste", "Keyboard: clipboard", "omarchy-menu-clipboard", { device = osk_only })
o.bind("XF86EmojiPicker", "Keyboard: emoji", "omarchy-menu-emoji", { device = osk_only })
o.bind("XF86Keyboard", "Keyboard: hide", "omarchy-shell shell call omamobile.keyboard hideKeyboard ''", { device = osk_only })
o.bind("XF86MediaLanguageMenu", "Keyboard: languages", "omarchy-shell shell call omamobile.keyboard languages ''", { device = osk_only })
