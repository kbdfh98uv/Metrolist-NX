# Metrolist NX development log

## 2026-12-08 — Native Switch rendering foundation

### Graphics target

- Confirmed the supplied `deko3d-master.zip` public header/API and selected Deko3D for Switch 1.
- Confirmed the supplied `drako3d-master.zip` public header/API and selected Drako3D for Switch 2.
- Kept one compile-time-selected `Dk*` code path. No OpenGL, OpenGL ES, Vulkan, Mesa or GL-backed SDL renderer is used.
- Confirmed from the SDK sources that both APIs expose matching swapchain, render-target, image-layout, command-buffer and present function names.
- Confirmed from the supplied Drako3D README that the library is work in progress and does not bundle a shader compiler. Confirmed the separate UAM2 host compiler can emit Drako3D-compatible DKSH / SM 8.6 shader binaries.

### Code committed

- `switch/Makefile`: unified target entry point.
- `switch/switch1/Makefile`: libnx + Deko3D native build target.
- `switch/switch2/Makefile`: libounce + Drako3D native build target.
- `switch/common/include/metrolist/gpu_api.hpp`: compile-time API header selection.
- `switch/common/include/metrolist/GpuRuntime.hpp` and `switch/common/src/GpuRuntime.cpp`: shared GPU/device/queue/swapchain/frame presentation runtime.
- `switch/common/src/main.cpp`: native Horizon input and presentation loop.
- `switch/shaders/`: shared GLSL vertex, textured-fragment and solid-fragment shader sources.
- `switch/scripts/compile_shaders.sh`: architecture-specific UAM / UAM2 shader compilation and checksum manifest.
- `switch/README.md`: setup/build instructions and explicit limitations.
- `docs/SWITCH_PORT.md`: product requirements and overall architecture.
- `docs/SWITCH_GRAPHICS.md`: graphics API and shader workflow decision.
- `docs/SWITCH_UI_PARITY.md`: source-derived Android UI and route parity specification.
- Root `README.md` and `.gitignore` updated for the Switch port.

### Rendering path now present in source

1. Create a Dk device with upper-left / top-left coordinate conventions.
2. Create a graphics queue.
3. Query the default `NWindow` dimensions.
4. Allocate three RGBA8 renderable/presentable Dk images and their image memory.
5. Create a native swapchain on the default NWindow and set swap interval 1.
6. Create one command buffer and command-memory allocation per swapchain image.
7. Acquire a free swapchain image, bind its color render target, clear the target, submit the command list and present it.
8. Wait for queue idle and release command buffers, swapchain buffers, memory, queue and device in shutdown order.

The clear color is a renderer bring-up operation. It is not the final Metrolist screen and must be replaced by the UI draw pipeline.

### Verification performed

- Inspected the exact Deko3D and Drako3D public headers and source files supplied by the user.
- Ran host C++ syntax checks for the shared API calls against each supplied graphics header: Deko3D passed; Drako3D passed.
- This API-header test is not a devkitPro cross-build. It does not validate the complete source against the platform toolchain.
- No `.nro` was produced and no real console was available for a runtime test.

### Offline shader pipeline

- Switch 1 uses UAM for Deko3D / Maxwell shader binaries.
- Switch 2 uses the separate UAM2 host compiler for Drako3D / Ampere shader binaries.
- The repository includes GLSL source and `compile_shaders.sh`, which writes architecture-specific DKSH outputs and a SHA-256 manifest.
- The script has not been run because UAM and UAM2 are not installed here. Runtime DKSH loading and pipeline creation are not implemented yet.

### Android tablet layout model added

- Added `AndroidTabletLayout.hpp/.cpp` as a native C++ layout layer separate from graphics API headers.
- Mirrors AndroidX window width breakpoints (600 / 840 / 1200 / 1600 dp) and height breakpoints (480 / 900 dp).
- Mirrors the TOUCH navigation rail/bar policy, pane counts, horizontal Home shelves and spacing.
- Adds a logical-dp viewport mapping that preserves aspect ratio and centers letterboxing rather than stretching the design.
- Mirrors the landscape/tablet player geometry from `PlayerLayout.kt`, while injecting the three existing Android player design-token values instead of guessing their values.
- Added host tests for breakpoints, navigation, pane counts, shelf spacing, viewport scale/letterboxing and player geometry. The standalone C++17 test build completed successfully in this environment.
- These tests cover layout calculations only. No UI widgets, text, artwork, route screens or actual GPU draw calls are implemented yet.

### DKSH runtime loading and RomFS packaging added

- Added `ShaderModule.hpp/.cpp` to read DKSH files from RomFS, validate the DKSH magic/header and program-table bounds, check section alignment/lengths, allocate GPU code memory, initialize a Dk shader and verify its stage.
- `GpuRuntime` now requires and loads the vertex, textured-fragment and solid-fragment modules before entering the frame loop.
- Switch 1 and Switch 2 Makefiles compile their own target shaders and package them into their own `romfs/shaders` directory. The RomFS path is exported as an absolute NRO flag so the devkit recursive make does not accidentally shift it into `build/romfs`.
- Host C++17 syntax checking of the DKSH loader against the actual supplied Deko3D and Drako3D public headers passed for both targets.
- No UAM/UAM2 shader binaries were generated here, no complete devkit cross-build has run, and the frame loop still clears/presents without binding shader state or drawing UI.

### Remaining implementation

- [ ] Run both Makefiles in the actual devkitPro / Ounce devkit toolchain.
- [ ] Create offline shader compilation and asset validation pipeline for Maxwell and Ampere.
- [ ] Add textured 2D quads, clipping, alpha blending, rounded shapes and text rendering.
- [ ] Port Android tablet design tokens, navigation rail, Home/Search/Library and route transitions.
- [ ] Port the full tablet player, artwork cache, lyrics and queue.
- [ ] Port API/session/authentication, database, settings and backup.
- [ ] Implement native audio decoding, streaming, buffering, seeking and playback.
- [ ] Implement controller/touch focus parity and suspend/resume behavior.
- [ ] Run visual and functional acceptance on Switch 1 and Switch 2 hardware.


## 2026-12-08 — Native UI quad renderer

### Implemented

- Added `UiRenderer.hpp/.cpp` with a logical-dp rectangle queue and a Deko3D/Drako3D solid-color triangle batch.
- Added vertex attributes matching the existing `ui_quad.vert` inputs (position, UV and RGBA color).
- Added native Dk shader binding, rasterizer, multisample, color write, alpha blend, vertex-buffer, viewport and scissor state binding.
- Added three per-swapchain GPU vertex buffers. Once a swapchain image is acquired, its corresponding buffer is used for that frame; CPU staging is copied only into the acquired slot.
- Integrated the renderer into `GpuRuntime` and exposed `beginUiFrame()` / `drawSolidRectDp(...)`.

### Verification

- The GitHub Actions run [#42](https://github.com/kbdfh98uv/Metrolist-NX/actions/runs/48206936910) completed successfully. It ran the host-side adaptive-layout tests and checked the shader script with `sh -n`.
- The host C++ API syntax check was repeated after adding explicit 2D depth-state binding; Deko3D and Drako3D headers both passed.
- A host C++17 API syntax check for the Dk vertex, blend, viewport/scissor and draw command calls passed against the supplied Deko3D and Drako3D public headers.
- No devkitPro/Ounce cross-build or physical-console execution has been performed. The shader binaries have not yet been generated with UAM/UAM2, and the main application does not yet enqueue the real Metrolist page components.

### Remaining renderer work

- [ ] Textured image upload, descriptor creation, samplers and artwork cache
- [ ] Rounded rectangles, clipping, scrolling and reusable UI component tree
- [ ] Font atlas generation, glyph metrics, text shaping and localized text rendering
- [ ] Build the Android Home/Search/Library/player page composition on top of native models


## 2026-12-08 — Tablet-coordinate touch mapping

- Added a platform-independent touch-coordinate conversion from physical display pixels to the logical 1280×720 tablet UI surface.
- The mapping accounts for the centered aspect-preserving viewport and rejects taps in letterbox/pillarbox margins.
- Added host tests for center conversion, out-of-bounds rejection and invalid display dimensions.
- This is the coordinate layer only; libnx/Drako3D touch polling and dispatch to actual UI controls are not wired yet.


## 2026-12-08 — Textured UI, bitmap text and reusable components

### Implemented in source

- Replaced the solid-only shader path with the existing textured fragment shader and a shared RGBA8 atlas.
- Added a pitch-linear 1024×1024 DkImage, GPU-visible image/sampler descriptor storage and a linear clamp sampler.
- Added atlas registration for decoded RGBA8 images with generated UV regions.
- Reserved atlas space for a single white texel used by solid-color rectangles.
- Added a public-domain 8×8 ASCII bitmap font atlas and text draw/measure methods.
- Added reusable UiComponents: cards, labels, buttons, images and track rows.
- Replaced the clear-only application frame with a local demo composition that exercises the text, image and component paths.
- Kept the common implementation shared by Switch 1 Deko3D and Switch 2 Drako3D; no OpenGL path was added.

### Known limitations

- The image registration API consumes RGBA8 pixels supplied by a caller. There is not yet an image decoder, remote artwork loader, cache or texture eviction system.
- Text currently covers ASCII U+0020–U+007E only; it has no shaping, kerning, fallback fonts or full UTF-8 handling.
- Components are visual-only. Hit testing, touch/controller dispatch, keyboard focus, navigation, clipping stacks, scrolling and rounded geometry remain pending.
- The Home screen is a renderer demonstration with generated artwork and sample names, not the Android tablet UI or a connected music player.
- No audio, account/session, networking or persistence behavior is introduced by this work.

### Verification

- The Switch native checks GitHub Actions workflow passed the host layout tests and shader-script syntax validation for this revision.
- The Switch 1 devkitA64 cross-build completed successfully. The job compiled the three Switch 1 shaders, linked MetrolistNX-Switch1.elf, generated a non-empty MetrolistNX-Switch1.nro (772 KiB) and uploaded artifact MetrolistNX-Switch1-NRO.
- No physical Switch execution has been performed.
