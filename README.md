# hdr-calibrate

Interactive HDR calibration for Linux Wayland desktops, in the spirit of the
Windows HDR Calibration app. It shows full-screen test patterns at exact
luminance levels, lets you find what your display really does, and gives you
the values to put in your compositor config.

Made for **Hyprland**. The patterns work on any compositor that supports the
Wayland color-management protocol; only the config snippet is Hyprland-specific.

## The four tests

| Step | What you look at | Result |
|------|------------------|--------|
| 1. Peak luminance | A checkerboard inside a bright 10 % window. Raise the value until it vanishes. | `max_luminance` |
| 2. Full-frame luminance | The same, with the whole screen bright. | `max_avg_luminance` |
| 3. Black level | A checkerboard on black. Lower the value until it vanishes. | `min_luminance` |
| 4. SDR white | A mock document page. Pick a comfortable white. | `sdr_max_luminance` |

The result is printed when you quit from the summary screen. From there you
can also save it to `~/.config/hdr-calibrate/<output>.txt` (`S`) or copy it
(`C`, needs `wl-clipboard`):

```
monitorv2 {
    output = desc:AOC Q27G3XMN XLYS5JA000022
    min_luminance = 0.05
    max_luminance = 1049
    max_avg_luminance = 578
    sdr_max_luminance = 203
}
```

A `hyprland.lua` version is given as well. Merge these keys into your existing
monitor rule. Do not replace the rule, which also sets the mode, position and
so on.

## Requirements

- SDL 3.2 or newer (`sdl3` on Arch), with a Vulkan driver (Mesa 25.1+ for AMD and Intel).
- A compositor with HDR enabled on the display. On Hyprland, set `cm = hdr` and
  `bitdepth = 10` in the monitor rule.

## Build and install

```sh
make
sudo make install          # /usr/local/bin/hdr-calibrate
make test                  # unit tests for the calibration logic
```

## Usage

```sh
hdr-calibrate              # fullscreen on the focused display
hdr-calibrate --windowed
```

| Key | Action |
|-----|--------|
| Up / Down, mouse wheel | adjust (hold Shift for fine steps) |
| Enter | next step |
| Backspace | previous step |
| R | reset the current step |
| H | hide the help text |
| F / F11 | toggle fullscreen |
| Esc / Q | quit |

For accurate results:

- Run it fullscreen.
- Let the display warm up for a few minutes.
- Do the black-level test in a dim room.

## How it works

The window uses an **scRGB** (linear, extended-range) Vulkan swapchain, so a
color value maps directly to luminance: 1.0 is 80 cd/m². SDL scales colors by
the SDR white point the compositor reports, and the tool divides that back out,
so every patch is drawn at the exact number of nits shown on screen.

Hyprland clips HDR content at the display's advertised peak, which comes from
the EDID or from your `max_luminance`. The surround of tests 1 and 2 is sent at
10 000 nits and therefore clipped there. The checkerboard disappears when the
display can no longer tell your test value from that clip point.

Two consequences:

- **The tool cannot measure above the current `max_luminance`.** If you
  already set one lower than your panel's real peak, remove it before testing.
- **Local dimming affects the result.** Mini-LED and OLED panels dim large
  bright areas, which is why peak and full-frame brightness are separate tests.
  Run the tests with the panel in the HDR picture mode you actually use.

### Window opacity on Hyprland

Transparency, blur or dimming from your window rules would distort the
patterns. At startup, the tool adds a rule through Hyprland's IPC socket that
makes its own window (class `hdr-calibrate`) opaque, with no blur, dim or
shadow. Nothing needs to be configured. The rule disappears at the next config
reload.

This needs a Lua-configured Hyprland (0.55+). With an older `hyprland.conf`
setup, the tool prints a warning: add a window rule for class
`hdr-calibrate` with opacity `1.0 override` and blur and dim disabled.

## License

MIT
