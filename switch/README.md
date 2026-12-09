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

Drako3D is currently a work in progress. Its supplied README says the Switch 2 shader compiler is not yet available and current S2 shaders must be hand-assembled. The final UI renderer therefore needs a tracked offline shader build pipeline. Do not assume that installing Drako3D alone completes the renderer.

## Build both targets

```sh
make -C switch
```

Clean each target before changing SDK versions or switching local compiler configurations:

```sh
make -C switch clean
```

## Current code in this directory

- `common/include/metrolist/gpu_api.hpp` chooses the native Deko3D or Drako3D public header at compile time.
- `common/include/metrolist/GpuRuntime.hpp` declares the shared GPU device/queue lifecycle.
- `common/src/GpuRuntime.cpp` creates and destroys a Dk device, graphics queue, three-image NWindow swapchain, per-image command buffers and the native frame/present path.
- `common/src/main.cpp` owns the Horizon applet/controller lifecycle and drives native frame presentation.

This is the first native rendering foundation, not a claim of Android parity. It now clears and presents a native Dk swapchain image, but it does not yet compile/load UI shaders, draw the Android tablet UI, access YouTube Music, persist a library, or play audio. Those modules must be implemented and tested before a feature-complete release can be claimed.

## Build verification

The repository branch is not currently being built on a machine with the required devkitPro, libnx/libounce, Deko3D/Drako3D and host shader tools. The commands above document the intended build; they have not been verified in this environment. A successful CI build and real-hardware test are still release gates.
