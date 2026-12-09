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

The supplied Drako3D project identifies itself as work in progress. Its README lists the current feature set and states that a Switch 2 shader compiler is not yet available; the current documented workflow requires hand-assembled S2 shaders. Its source Makefile expects:

- devkitPro
- libounce for the default Ampere / Switch 2 build
- drakotools tools `drakodef` and `drakomme` on `PATH`

The Drako3D library must be built for the correct GPU architecture. The default is Ampere; the library's Maxwell option is not used by the Metrolist NX Switch 1 target.

Do not check a Switch 1 shader binary into the Switch 2 asset directory, or vice versa. Each shader asset must record its source, target architecture, tool version and generation command.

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
- Three RGBA8 images allocated as renderable/presentable Dk images and attached to the default NWindow through a Dk swapchain.
- Three command buffers with per-swapchain-image command memory. The frame loop acquires an image, binds it as a render target, clears it, submits the command list and presents it.

This validates the basic native frame/present path at source/API level. The current frame is only a solid background clear. It does **not** yet compile or load the UI shader set, draw textured quads, render text or artwork, implement the Android tablet UI, or access/play YouTube Music. Those remain separate implementation milestones and require full cross-build and hardware validation.
