<div align="center">

# Lumen — an interactive HDR calibrator

### Calibrate your HDR display on Linux in a few minutes.

Find your panel's real peak brightness, its true black and a comfortable SDR
white, then paste the result straight into your Hyprland config.

[![CI](https://github.com/emvintsis/Lumen-Calibrator/actions/workflows/ci.yml/badge.svg)](https://github.com/emvintsis/Lumen-Calibrator/actions/workflows/ci.yml)
![Wayland](https://img.shields.io/badge/Wayland-HDR-5ec8f5)
![Hyprland](https://img.shields.io/badge/Hyprland-0.55%2B-58e1ff)
![Languages](https://img.shields.io/badge/i18n-EN%20%C2%B7%20FR%20%C2%B7%20ES%20%C2%B7%20PT%20%C2%B7%20RU%20%C2%B7%20ZH-4dd985)
![License](https://img.shields.io/badge/license-MIT-lightgrey)

<img src="docs/demo.gif" alt="Lumen: display picker with HDR check in several languages, the four calibration tests and the result screen" width="880">

</div>

---

**Interactive HDR calibration for Linux Wayland desktops**, in the spirit of the
Windows HDR Calibration app.

Lumen lists your displays and checks each one for HDR support. It then walks
the one you pick through full-screen test patterns drawn at exact luminance
levels. What you see in those patterns gives the values to put in your
compositor config.

Made for **Hyprland**. The patterns work on any compositor that implements the
Wayland color-management protocol; only the config snippet is Hyprland-specific.

## Features

- **Display picker with an HDR check.** Each display gets a badge:
  - **HDR ON**: the compositor drives it in HDR, ready to calibrate.
  - **HDR OFF**: the EDID advertises HDR10, but HDR is turned off. Lumen
    tells you how to turn it on and refreshes the list by itself.
  - **SDR ONLY**: the EDID does not advertise SMPTE ST 2084 (HDR10).

  The card also shows what the EDID declares: HDR10, HLG, BT.2020 and peak
  luminance.
- **Four calibration tests**, each with a log-scale slider and fine steps.
- **A ready-to-paste result** in `hyprland.lua` or `hyprland.conf` syntax. Lumen
  picks the format your setup uses. You can save the result to a file or copy it
  to the clipboard.
- **Six languages**: English, Français, Español, Português, Русский and 中文.
  The language follows your locale; `--lang` or the `L` key changes it.
- **One self-contained binary.** The fonts (Inter, JetBrains Mono and a Chinese
  subset of Noto Sans CJK) are compiled in.

## The tests

| Step | What you look at | Result |
|------|------------------|--------|
| 1. Peak brightness | A checkerboard inside a bright 10 % window. Raise the value until it vanishes. | `max_luminance` |
| 2. Full-screen brightness | The same, with the whole screen bright. | `max_avg_luminance` |
| 3. Black level | A checkerboard on black, in a dim room. Lower the value until it vanishes. | `min_luminance` |
| 4. SDR white | A mock document page. Pick a comfortable white. | `sdr_max_luminance` |

Example result:

```lua
hl.monitor({
    output            = "desc:AOC Q27G3XMN",  -- serial stripped: matches any unit
    min_luminance     = 0.05,
    max_luminance     = 1049,
    max_avg_luminance = 578,
    sdr_max_luminance = 203,
})
```

Merge these keys into your existing monitor rule. Do not replace the rule,
which also sets the mode, position and so on.

## Requirements

- SDL 3.2+ and SDL3_ttf 3.2+ (`sdl3`, `sdl3_ttf` on Arch)
- A Vulkan driver with Wayland HDR support (Mesa 25.1+ for AMD and Intel)
- A C23 compiler (GCC 15+ or Clang 19+, for `#embed`)
- HDR enabled on the display. On Hyprland, set `cm = hdr` and `bitdepth = 10`
  in the monitor rule.
- Optional: `wl-clipboard`, for copying the result

## Build and install

```sh
git clone https://github.com/emvintsis/Lumen-Calibrator
cd Lumen-Calibrator
make
sudo make install          # installs /usr/local/bin/lumen
make test                  # unit tests (calibration math, EDID parser, translations)
```

### Translations

Strings live in `src/i18n.c`, one table per language. `make test` fails if a
translation:

- is missing a string,
- changes a `%s` or `%d`,
- uses a character that no embedded font can draw.

After editing the Chinese strings, run `make fonts` to regenerate the font
subset. This needs `fonttools` and `noto-fonts-cjk`.

## Usage

```sh
lumen                      # fullscreen, language from your locale
lumen --windowed
lumen --lang fr            # en, fr, es, pt, ru, zh
```

| Key | Action |
|-----|--------|
| ↑ / ↓, mouse wheel | choose a display / adjust the value (hold Shift for fine steps) |
| Enter | start calibrating / next step |
| Click on a display | start calibrating it |
| Backspace | previous step, or back to the display list |
| L | switch language (display list) |
| R | rescan displays / reset the current step |
| H | hide the instructions panel |
| Tab | switch between `hyprland.lua` and `hyprland.conf` (result screen) |
| S / C | save the result to a file / copy it (result screen) |
| F / F11 | toggle fullscreen |
| Esc / Q | quit (from the result screen, it also prints the result) |

Saved results go to `~/.config/lumen/<output>.txt`.

For accurate results:

- Run Lumen fullscreen.
- Let the display warm up for a few minutes.
- Use the HDR picture mode you actually watch content in.

## How it works

The window uses an **scRGB** Vulkan swapchain, which is linear and
extended-range, so a color value maps directly to luminance: 1.0 is 80 cd/m².
SDL scales colors by the SDR white point the compositor reports, and Lumen
divides that back out, so every patch is drawn at exactly the number of nits
shown on screen.

Hyprland clips HDR content at the display's advertised peak, which comes from
the EDID or from your `max_luminance`. The surround of tests 1 and 2 is sent at
10 000 nits and so clips there. The checkerboard disappears when the display can
no longer tell your test value from that clip point.

HDR support is read from the CTA-861 **HDR Static Metadata Data Block** in each
display's EDID (`/sys/class/drm/*/edid`). The compositor's own HDR state comes
from SDL.

Two consequences:

- **Lumen cannot measure above the current `max_luminance`.** If you already set
  one lower than the panel's real peak, remove it before testing.
- **Local dimming affects the result.** Mini-LED and OLED panels dim large
  bright areas, which is why peak and full-screen brightness are separate tests.

### Window opacity on Hyprland

Transparency, blur or dimming from window rules would distort the patterns. At
startup, Lumen adds a rule through Hyprland's IPC socket that makes its own
window (class `lumen`) opaque, with no blur, dim or shadow. Nothing needs to be
configured. The rule lasts until the next config reload.

This needs a Lua-configured Hyprland (0.55+). With a `hyprland.conf` setup,
Lumen prints a warning: add a window rule for class `lumen` with opacity
`1.0 override` and blur and dim disabled.

## License

MIT for the code. The bundled fonts, [Inter](https://github.com/rsms/inter),
[JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) and
[Noto Sans CJK](https://github.com/notofonts/noto-cjk) (subset), are under the
SIL Open Font License 1.1; see `assets/fonts/`.
