# WiredMediaPrism

WiredMediaPrism is a low-overhead C++20/Vulkan audio visualizer inspired by classic
Windows Media Player, Xbox 360 Neon, and Nuon VLM-2 visualizers. It is being built
around native presets, hot-reloadable shaders and textures, cross-platform audio
capture, and a live gamepad/mouse “light synthesizer” mode.

## Continuous integration

GitHub Actions builds Linux natively and cross-compiles Windows x64 (MinGW) and
Android `arm64-v8a` (NDK) on Ubuntu runners. macOS is built on a macOS runner because
a genuine macOS build requires Apple's SDK, which is not shipped with Ubuntu runners.

## Presets

Editable presets live in user/project preset directories. Distributable presets use
the native `.wmpkg` package format: a staged, validated ZIP container containing a
TOML manifest, shader passes, textures, thumbnails, and optional checksums/signatures.

## Controls

- `N` / `P`: next / previous preset
- `R`: hot reload
- `G`: toggle Gamepad Mode
- `A`: cycle audio source
- `F`: toggle the minimal OSD
- `Escape`: exit

Keyboard and mouse input are focus-gated. Controller input is off by default and
requires explicit Gamepad Mode.
