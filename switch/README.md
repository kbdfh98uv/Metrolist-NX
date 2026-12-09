# Native Nintendo Switch build

Metrolist NX has two native targets. Both compile the shared C++ source under `common/`, but select different Horizon SDK and GPU libraries.

| Target | SDK rules | Graphics header | Graphics library |
|---|---|---|---|
| Switch 1 | `$(DEVKITPRO)/libnx/switch_rules` | `<deko3d.h>` | `-ldeko3d` |
| Switch 2 | `$(DEVKITPRO)/libounce/switch2_rules` | `<drako3d.h>` | `-ldrako3d` |

The rendering path is deliberately **not** based on OpenGL, OpenGL ES, Vulkan, Mesa or OunceVK.

## Switch 1 prerequisites

Install devkitPro with the Switch development group, including libnx and Deko3D. Deko3D is distributed by devkitPro in the `switch-dev` package group.

From the repository root:

```sh
make -C switch switch1
```

Expected output:

```text
switch/switch1/MetrolistNX-Switch1.nro
```

## Switch 2 prerequisites

Install the Switch 2 devkit packages described by the supplied `ounce-devkit` source package. The application Makefile includes `$(DEVKITPRO)/libounce/switch2_rules`; `-lnx` resolves to the libounce-compatible platform library.

Build and install the supplied Drako3D source for its default Ampere / Switch 2 target. Drako3D's Makefile requires devkitPro, libounce and the host tools `drakodef` and `drakomme` from drakotools:

```sh
cd /path/to/drako3d-master
make clean
make
make install
```

Then, from the Metrolist NX repository root:

```sh
make -C switch switch2
```

Expected output:

```text
switch/switch2/MetrolistNX-Switch2.nro
```

Drako3D is currently a work in progress and does not bundle its own shader compiler. Switch 2 shaders are compiled on the development PC with the separate UAM2 host tool, which generates Drako3D-compatible DKSH files for the Ampere target. Switch 1 uses the separate UAM host tool. The application must keep those shader outputs in separate target-specific directories. Do not assume that installing Drako3D alone completes the renderer.

## Offline shader compilation

Deko3D and Drako3D consume native DKSH shader modules. Compile shaders on the development PC; do not compile them at runtime on the console.

- Switch 1 uses **UAM** (`uam`), the shader compiler for Deko3D / Maxwell.
- Switch 2 uses **UAM2** (`uam2`), a separate host compiler for Drako3D / Ampere. UAM2 preserves the UAM command line and DKSH output, but emits the Switch 2 shader ABI and SM 8.6 code. Keep UAM and UAM2 installed side by side.

Build UAM2 from its source repository with Meson and Ninja (Meson 1.7 or later; see the compiler README for its full host dependency list):

```sh
git clone https://github.com/ouncebrew/uam2
cd uam2
meson setup build
ninja -C build
```

Place the resulting `uam2` host executable in `$DEVKITPRO/tools/bin` or add its directory to `PATH`. UAM for Switch 1 must likewise be available as `uam` on `PATH`.

Compile this repository's current GLSL shader sources:

```sh
sh switch/scripts/compile_shaders.sh switch1
sh switch/scripts/compile_shaders.sh switch2
```

The outputs are written separately under `switch/generated/shaders/switch1/` and `switch/generated/shaders/switch2/`, with a SHA-256 manifest for each target. The target Makefiles copy the correct `.dksh` files into their own `romfs/shaders/` directory and add that RomFS to the NRO. Do not share DKSH binaries between Maxwell and Ampere. The native runtime now loads and validates the three modules from RomFS. The initial `UiRenderer` binds the vertex and solid-fragment modules and draws batched solid-color rectangles with alpha blending; it uses three per-swapchain vertex buffers to avoid CPU/GPU overlap. The application entry point does not yet submit any Metrolist screen components, and texture/font rendering remains pending.

## Build both targets

```sh
make -C switch
```

Clean each target before changing SDK versions or switching local compiler configurations:

```sh
make -C switch clean
```

## Native Android tablet layout model

The native UI geometry model is in `common/include/metrolist/AndroidTabletLayout.hpp` and `common/src/AndroidTabletLayout.cpp`. It mirrors the Android width/height breakpoints, navigation policy, Home shelf layout, aspect-preserving logical viewport, and landscape player geometry. Its player-artwork and landscape-padding design tokens are passed in from the Android reference values rather than guessed.

Run its host tests without a Switch toolchain:

```sh
make -C switch test-ui
```

These are layout-math tests, not a substitute for rendering and hardware validation.

## Current code in this directory

- `common/include/metrolist/gpu_api.hpp` chooses the native Deko3D or Drako3D public header at compile time.
- `common/include/metrolist/GpuRuntime.hpp` declares the shared GPU device/queue lifecycle.
- `common/src/GpuRuntime.cpp` creates and destroys a Dk device, graphics queue, three-image NWindow swapchain, per-image command buffers and the native frame/present path. It also loads the target's three DKSH modules from RomFS and integrates `UiRenderer`.
- `common/src/main.cpp` owns the Horizon applet/controller lifecycle and drives native frame presentation.

This is the first native rendering foundation, not a claim of Android parity. It compiles/packages target-specific shaders and loads/validates them at startup. The renderer can bind shaders and draw solid-color quads, but the application does not yet compose Android tablet pages or draw textures/text. It also does not yet access YouTube Music, persist a library, or play audio. Those modules must be implemented and tested before a feature-complete release can be claimed.

## Build verification

The repository branch is not currently being built on a machine with the required devkitPro, libnx/libounce, Deko3D/Drako3D and host shader tools. The commands above document the intended build; they have not been verified in this environment. A successful CI build and real-hardware test are still release gates.


### Touch input coordinate layer

`common/src/AndroidTabletLayout.cpp` now includes `mapTouchToLogicalDp()`, which maps native pixel positions into the shared tablet canvas and reports whether the position is inside the rendered viewport. The helper rejects touches in the unused bars introduced by aspect-preserving scaling. Host tests exercise this mapping. HID polling and widget-level pointer dispatch remain pending.
