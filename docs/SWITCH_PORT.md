# Metrolist NX — Nintendo Switch port

## Product requirement

Metrolist NX is a native Nintendo Switch 1 and Switch 2 edition of Metrolist. The release target is feature and visual parity with the Android tablet layout in landscape orientation—not a reduced player, a mock interface, or a collection of placeholder screens.

The Switch UI must preserve the Android tablet application's information architecture, page hierarchy, visual language, typography, spacing, colors, artwork presentation, navigation, player states, settings and real user flows. It must scale between handheld and TV output. Touch input and Joy-Con/controller navigation are both first-class.

A feature is complete only when it has real data, persistent state where appropriate, loading/empty/error states, controller/touch interaction, and tested end-to-end behavior.

## Graphics decision — no OpenGL

- **Nintendo Switch 1:** Deko3D, targeting the Tegra X1 / GM20B Maxwell GPU.
- **Nintendo Switch 2:** Drako3D, targeting the Tegra T239 / GA10F Ampere GPU.
- **Not used:** OpenGL, OpenGL ES, Vulkan, Mesa, or an SDL renderer that routes through OpenGL.

Deko3D and Drako3D expose the same public graphics API naming convention (`Dk*` types and `dk*` functions). The Switch application can therefore share the GPU resource model, command recording abstractions and much of its renderer, while each target includes and links its own implementation.

Drako3D is still a work in progress and does not bundle its own shader compiler. The separate UAM2 host tool can emit Drako3D-compatible DKSH shader binaries for Switch 2; Switch 1 uses UAM. Both tools run on the development PC, and their outputs must be kept in separate architecture-specific asset directories.

## Repository audit

The Android/iOS/desktop codebase is a Kotlin Multiplatform project. Root Gradle settings include `:shared`, `:listenTogetherProto`, `:opusDecoder`, `:androidApp`, and `:desktopApp`.

The `:shared` module contains much of the common Compose UI and application logic, but its declared compilation targets are Android, desktop JVM, iOS ARM64 and iOS Simulator ARM64. There is no Horizon OS target. The Kotlin/Compose source is the product and behavior reference; it is not currently a ready-to-link Switch executable.

Platform implementations that cannot be used directly in a native Horizon executable include AndroidX Media3, Android services, desktop JVM/JavaCPP FFmpeg, AWT/JNA integrations, Android-specific storage and OS integrations. These need native adapters or native replacements.

## Supplied SDK packages

### Switch 1: libnx + Deko3D

The supplied `libnx-master.zip` and `deko3d-master.zip` provide the Switch 1 platform and graphics API sources. Deko3D is also distributed as part of the devkitPro `switch-dev` package group.

The application links `-ldeko3d` and `-lnx`, and includes `<deko3d.h>`.

### Switch 2: libounce + Drako3D

The supplied `ounce-devkit-main.zip` provides the Switch 2 devkit integration. Its README describes libounce as a libnx-compatible library, installed beneath `$(DEVKITPRO)/libounce`, and documents `$(DEVKITPRO)/libounce/switch2_rules` for Makefile-based applications.

The supplied `drako3d-master.zip` targets the Switch 2 GA10F/Ampere GPU by default. Its Makefile uses libounce for the Ampere build and generates `libdrako3d.a` / `libdrako3dd.a`; the project links `-ldrako3d` and `-lnx`, and includes `<drako3d.h>`.

Drako3D's own Makefile also has a Maxwell option, but Metrolist NX deliberately uses the upstream Deko3D package for Switch 1 and Drako3D for Switch 2.

### Shader toolchain

Deko3D uses offline UAM shader compilation. Drako3D's library build uses `drakodef` and `drakomme` from drakotools; the separate UAM2 host compiler produces Switch 2 DKSH shaders. The application must not compile shaders at runtime. All shader binaries, compiler/tool versions and source files used to generate them must be tracked reproducibly.

## Native architecture

The native port is separated from the existing Android/iOS/desktop builds. Do not disturb those applications or make them depend on Horizon SDK headers.

### Shared application layer

- Navigation state and page models
- Track, artist, album, playlist and library models
- Search/browse request models and response mapping
- Playback queue, history, favorites and settings state
- Lyrics, translations and content-filter state
- Theme tokens and screen layout specifications based on Android tablet UI

### Native service layer

- YouTube Music / InnerTube request, response and session implementation
- Authentication/session persistence and cookies
- HTTPS transport, redirects, cancellation, bounded downloads and WebSocket support
- Stream selection and native audio decode/output
- SQLite persistence, cache metadata and backup/restore
- Image decoding, artwork caching and offline resource handling

InnerTubeX is the behavior and protocol reference, but it is a Kotlin library; it cannot simply be linked into the Horizon NRO. Its required behavior must be ported or exposed through a compatible native implementation.

### Native UI and rendering layer

- The UI is implemented natively for Horizon, following the Android tablet interface.
- A single logical landscape layout system is used across both consoles.
- A shared renderer layer owns GPU resources, buffers, textures, shaders, draw batches, clipping and presentation.
- Switch 1 compiles that renderer against Deko3D.
- Switch 2 compiles the same renderer abstraction against Drako3D.
- Shader compilation and conversion happen on the development host, not at runtime.
- Controller focus, navigation and back behavior are added without changing the tablet touch layout.

No graphics backend may silently fall back to OpenGL, OpenGL ES, Vulkan, Mesa or another GL-backed renderer.

### Platform adapters

- Input and touch
- Display dimensions, handheld/TV mode and orientation
- GPU device/queue lifecycle and swapchain/presentation
- Audio output and decoder integration
- HTTPS/network initialization and session storage
- Filesystem, cache and database directories
- Applet lifecycle, suspend/resume and exit

## Build layout

```text
switch/
  common/
    include/metrolist/
    src/
  switch1/
    Makefile
  switch2/
    Makefile
  scripts/
  README.md
```

The two application Makefiles compile the shared native sources with a different GPU header, linker library and platform rules. See [switch/README.md](../switch/README.md).

## Current implementation status

The first native rendering foundation has been added:

- [x] Separate Switch 1 and Switch 2 build entry points
- [x] Compile-time selection of `deko3d.h` versus `drako3d.h`
- [x] Native GPU device creation and graphics-queue lifecycle
- [x] Three-image RGBA8 NWindow swapchain and image memory
- [x] Per-image command buffers and command memory
- [x] Acquire, bind render target, clear, submit and present frame loop
- [x] GPU debug callback and deterministic teardown
- [x] README, graphics, development-log and Android UI parity documentation
- [x] Initial GLSL UI shader sources and architecture-specific UAM/UAM2 compile script
- [x] Runtime DKSH loading, header validation and stage validation from RomFS
- [x] Native Deko3D/Drako3D solid-color quad batch renderer with alpha blending
- [x] Per-swapchain-slot vertex buffers to avoid CPU/GPU frame overlap
- [x] Basic RGBA8 texture atlas, image quads, ASCII bitmap font and text rendering
- [x] Native responsive layout model for Android tablet breakpoints and landscape player geometry
- [ ] Native Android tablet screen renderer and screen-by-screen UI port
- [ ] Native InnerTube/session/network implementation
- [ ] Native audio decoding and playback
- [ ] Persistent database and cache
- [ ] Full feature parity and real-hardware validation

The checked items above describe source implementation, not complete product parity. The shared renderer now loads the vertex, textured-fragment and solid-fragment shader modules, uses a 1024×1024 RGBA8 atlas, supports registered RGBA8 images and ASCII bitmap text, and draws reusable card/button/label/image/track-row components. The app entry point renders a local demonstration Home screen. GitHub Actions has successfully generated a Switch 1 NRO for this renderer revision. The Switch 2 cross-build and physical-console rendering remain unverified. Full Android page composition, remote image decoding/cache, Unicode shaping, clipping, scrolling, real input dispatch, network/session services, audio playback and persistence remain outstanding.

## Feature-parity requirements

- [ ] YouTube Music browse, search, artist/album/playlist pages and track details
- [ ] Account sign-in, session persistence, sign-out and unauthenticated playback
- [ ] Streaming audio, seeking, queue, repeat/shuffle, next/previous and volume
- [ ] Library, favorites/likes, playlists, history and local persistence
- [ ] Android tablet landscape navigation and all primary screens
- [ ] Expanded player, artwork, miniplayer-equivalent in-app state and player styles
- [ ] Lyrics, translation and romanization
- [ ] Settings, themes, fonts, icons and language selection
- [ ] AI/explicit/SFW content filters
- [ ] Backup/restore and supported playlist imports
- [ ] Last.fm and ListenBrainz scrobbling
- [ ] Listen Together and real-time synchronization
- [ ] Video playback, where retained in the Android feature set
- [ ] Music recognition and Canvas integrations
- [ ] DLNA/casting integrations where compatible with the target environment
- [ ] Suspend/resume, controller navigation, touchscreen input and error recovery

Android OS integrations such as Android notifications, intents, widgets and background services have no direct Horizon equivalent. Preserve their in-app user-facing behavior where possible and document unavoidable platform differences.

## Release acceptance criteria

A release candidate is complete only when both NRO targets build reproducibly, all supported screens match the Android tablet reference in layout and behavior, no placeholder controls or mock data remain, playback/authentication/networking have been verified, persistence survives exit and suspend/resume, and handheld/TV/touch/controller behavior is tested on real hardware.


## Native UI renderer update — 2026-12-08

The shared renderer now has a first usable 2D composition layer on top of Deko3D/Drako3D:

- A 1024×1024 RGBA8 pitch-linear GPU texture atlas with image/sampler descriptors.
- A texture-region registration API for tightly packed RGBA8 pixels, with UV generation and bounded shelf allocation.
- An opaque white atlas texel used for solid-color geometry through the textured fragment shader.
- An embedded public-domain 8×8 bitmap font for ASCII U+0020–U+007E, rendered through the same atlas.
- Text measurement and drawing in logical dp coordinates.
- Reusable visual components: cards, labels, buttons, images and track rows.
- A demo Home composition in the native app entry point to exercise text, images and component batching.

This is a renderer bring-up screen, not Android UI parity. The demo artwork is generated locally and the displayed track names are sample data. The image API currently accepts decoded RGBA8 pixels; remote artwork fetching/decoding, font shaping beyond basic ASCII, per-widget clipping, scrolling, rounded corners, hit-testing, focus handling and page navigation remain outstanding. Buttons are visual components only and do not start playback. No audio, authentication or YouTube Music backend is connected.

The native layout tests and the Switch 1 devkitA64 cross-build passed in GitHub Actions for this revision. The CI result is a build/package verification only; a successful build does not prove that the NRO has been executed on physical console hardware.


## Native main navigation — 2026-12-08

The Switch app entry point now has three separate native pages: Home, Search and Library. A shared scaffold keeps the navigation rail and bottom player strip consistent between pages. The current page is highlighted in the rail.

Navigation is wired to:
- Touchscreen taps on the left navigation rail, mapped from display pixels into the logical 1280×720 UI viewport.
- Controller D-pad Left/Right to cycle through Home, Search and Library.
- Plus to exit the app.

The pages currently render local placeholder/sample content. Search has a search-field visual but no software keyboard or search-service request yet. Library lists demo collections and does not persist or sync saved items. The bottom player is only a visual placeholder. This is page navigation and renderer integration, not a connected music experience.

The Switch 1 workflow must be run for this revision before claiming a successful cross-build. No Switch 2 build or physical-console test is confirmed by this change.
