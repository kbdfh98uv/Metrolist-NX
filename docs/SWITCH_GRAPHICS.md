# Metrolist NX graphics architecture

## Decision

Metrolist NX uses native explicit GPU APIs, with no OpenGL-based rendering path:

| Target | GPU | Graphics API | Header | Link library |
|---|---|---|---|---|
| Nintendo Switch 1 | Tegra X1 / GM20B (Maxwell) | Deko3D | `deko3d.h` | `-ldeko3d` |
| Nintendo Switch 2 | Tegra T239 / GA10F (Ampere) | Drako3D | `drako3d.h` | `-ldrako3d` |

Both targets use the libnx-compatible application interfaces provided by their target SDK: libnx on Switch 1 and libounce on Switch 2.

## Why this arrangement

Deko3D is designed for the Switch's Tegra X1 and provides an explicit device/queue/command-buffer/resource model. Drako3D is based on Deko3D and targets the Switch 2 GPU. Its documented public API keeps the same `Dk*` types and `dk*` function names, allowing the application to share much of its renderer and resource-management code.

This does not mean the underlying GPU implementations are identical. GPU-specific behavior, driver capabilities, shader binaries, synchronization, and device initialization must remain target-aware where needed.

## Strictly excluded

The Switch rendering path must not link or route through:

- OpenGL or OpenGL ES
- Mesa / switch-mesa
- Vulkan or OunceVK
- An SDL renderer that uses OpenGL internally

Input and platform event handling may be implemented with libnx/libounce. If a future helper library is proposed, its rendering backend must be proven to be direct Deko3D/Drako3D before inclusion.

## Drako3D constraints

The supplied Drako3D project identifies itself as work in progress. Its README says the shader compiler is not bundled with Drako3D and describes hand-assembled S2 shaders as the current low-level workflow. A separate host-side compiler, **UAM2**, is available for Drako3D and emits the matching DKSH / SM 8.6 output. Drako3D itself still has no runtime shader compiler. Its source Makefile expects:

- devkitPro
- libounce for the default Ampere / Switch 2 build
- drakotools tools `drakodef` and `drakomme` on `PATH`

The Drako3D library must be built for the correct GPU architecture. The default is Ampere; the library's Maxwell option is not used by the Metrolist NX Switch 1 target.

Do not check a Switch 1 shader binary into the Switch 2 asset directory, or vice versa. Each shader asset must record its source, target architecture, tool version and generation command.

## Offline shader compilers

The shader compiler is a host build tool, not a Switch runtime dependency:

- Switch 1 uses **UAM** (`uam`) for Deko3D / Maxwell shader binaries.
- Switch 2 uses **UAM2** (`uam2`) for Drako3D / Ampere shader binaries. UAM2 keeps UAM's command-line shape and DKSH container output but emits the Switch 2 shader ABI and raw SM 8.6 code.
- Keep both compilers installed side by side. Never load a Maxwell DKSH file on Switch 2 or an Ampere DKSH file on Switch 1.

UAM2 is maintained separately from Drako3D. Its README supports GLSL and SPIR-V input, the standard shader stages, DKSH output, raw SM 8.6 output and NAK assembly output. It is built on the host with Meson and Ninja; the full dependency list is in its own README.

Metrolist NX includes:

- GLSL source under `switch/shaders/`.
- `switch/scripts/compile_shaders.sh`, which selects UAM or UAM2 by target and emits separate files under `switch/generated/shaders/<target>/`.
- A per-target `manifest.tsv` that records the source name, stage and compiled output hash.

The script and sources are committed. Target Makefiles compile with UAM/UAM2 before the recursive devkit build and package target-specific `.dksh` files into RomFS. The runtime reads the vertex, textured-fragment and solid-fragment modules from RomFS, validates their DKSH metadata and checks their stages. GitHub Actions generated all three Switch 1 DKSH files and successfully built the Switch 1 NRO for the current text/image renderer. Switch 2 UAM2 output and Drako3D hardware execution remain unverified.

## Shared renderer interface

The application-facing renderer must be independent from the selected header:

- GPU runtime owns `DkDevice` and `DkQueue`.
- Resource managers own GPU-visible buffers, images and descriptor data.
- The frame graph determines render passes and dependencies.
- Draw batching minimizes command-buffer churn and state changes.
- Texture uploads and image decoding run outside the render critical path.
- A text subsystem produces glyph atlases and layout data for the GPU renderer.
- UI components consume the same design tokens and screen layout models on both targets.

The target-specific source selection is performed at compile time in `metrolist/gpu_api.hpp`. There is no runtime API switch and no GL fallback.

## Current code

The shared native source currently includes:

- `GpuRuntime`: initializes a Dk device and graphics queue, with a debug callback and orderly teardown.
- `gpu_api.hpp`: includes the correct target header based on the build definition.
- `ShaderModule`: loads DKSH modules into Dk code memory and validates header lengths, program-table bounds, section alignment and expected shader stage.
- `UiRenderer`: builds six-vertex rectangle batches in logical dp coordinates, binds the Dk shader/state/vertex APIs, enables alpha blending, and draws from one GPU vertex buffer per swapchain slot. This ring-buffer design avoids overwriting vertex memory while the GPU is processing a prior image.
- Three RGBA8 images allocated as renderable/presentable Dk images and attached to the default NWindow through a Dk swapchain.
- Three command buffers with per-swapchain-image command memory. The frame loop acquires an image, binds it as a render target, clears it, submits the command list and presents it.

The renderer now submits batched solid, image and glyph quads through a shared RGBA8 texture atlas. Text uses a bundled 8×8 ASCII bitmap font; cards, labels, buttons, images and track rows are composed by a reusable component layer. The app currently displays a local demo screen. Remote image decoding/cache, Unicode shaping, rounded clipping, scroll containers, widget input, Android tablet page parity and YouTube Music access/playback remain unimplemented and require further cross-build and hardware validation.


## 2D UI atlas and text pipeline — 2026-12-08

The native rendering path now uses this shared flow:

```text
CPU RGBA8 pixels
  ├─ built-in 8×8 ASCII glyphs
  ├─ registered artwork regions
  └─ opaque-white texel for solid fills
          |
          v
1024×1024 pitch-linear DkImage atlas
          |
          +-- DkImageDescriptor set (slot 0)
          +-- DkSamplerDescriptor set (slot 0)
          |
          v
ui_image.frag + batched UiRenderer vertices
          |
          v
Deko3D (Switch 1) / Drako3D (Switch 2)
```

The image atlas is allocated once as an RGBA8 image and sampled using the same descriptor/texture binding API on both targets. The UiRenderer accepts tightly packed RGBA8 images and returns atlas UV regions; callers queue image/text/solid-color quads in the shared 1280×720 logical canvas. A public-domain 8×8 bitmap font is converted into alpha glyphs in the reserved upper atlas area. Solid rectangles sample a reserved white texel so the same textured fragment shader can tint geometry.

The first component layer contains cards, labels, buttons, images and track rows. The app entry point currently composes a local demo home screen to exercise these paths. It does not yet represent the original Android pages or connect buttons to user actions.

Current gaps: image decoding/network/cache integration, richer font/Unicode shaping, clipping stacks, scrolling, rounded corners, widget hit-testing and controller focus traversal. These must be added before visual/interaction parity can be claimed.
