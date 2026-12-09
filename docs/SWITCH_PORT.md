# Metrolist NX — Nintendo Switch port

## Product requirement

Metrolist NX is a native Nintendo Switch 1 and Switch 2 edition of Metrolist. The target is feature and visual parity with the Android tablet layout in landscape orientation, not a reduced music-player demo.

The port must preserve the Android app's page structure, typography, spacing, colors, artwork treatment, navigation, player states, settings, and interaction flows. The layout must scale cleanly between handheld and TV output. Touchscreen interaction and Joy-Con/controller navigation are both first-class inputs.

A milestone is not considered complete when a screen merely renders. It is complete when its real data, state, loading/error/empty states, persistence, input handling, and navigation work.

## Repository audit

The current application is a Kotlin Multiplatform project. The root Gradle settings include `:shared`, `:listenTogetherProto`, `:opusDecoder`, `:androidApp`, and `:desktopApp`.

The `:shared` module contains the shared Compose UI and application logic, but its declared targets are Android, desktop JVM, iOS ARM64, and iOS Simulator ARM64. There is no Horizon OS / Nintendo Switch target.

Platform-specific pieces that cannot be linked into a Switch NRO as-is include:

- Android playback through AndroidX Media3 and Android framework services.
- Desktop playback through JVM/JavaCPP FFmpeg, plus desktop JVM and AWT/JNA integrations.
- Android-only `:opusDecoder`, whose native build uses the Android NDK and Android ABIs.
- Platform storage, database, image-loading, browser, and lifecycle adapters.

The existing common Kotlin code is valuable as the behavioral and visual reference, but it is not a ready-to-link Switch application.

## Supplied SDK packages

### Switch 1

- `libnx-master` provides the Switch userland API and build rules.
- The inspected headers expose the required classes of system services: applet lifecycle, HID, networking/socket, SSL, filesystem, and audio renderer.
- `deko3d-master` is specifically a low-level graphics API for the Switch's NVIDIA Tegra X1 GPU. It is a Switch 1 option, not a shared Switch 1/2 renderer.

### Switch 2

- `ounce-devkit-main` provides the Switch 2 devkit integration around `libounce`, a libnx-compatible library, and OunceVK (Vulkan, EGL, OpenGL, and OpenGL ES).
- Its build instructions use `libounce/switch2_rules` for Makefiles or `switch2vars.sh` for CMake/Meson/autotools.
- The devkit documentation says devkitPro portlibs that depend only on the C library and libnx, including SDL 2, can be used unchanged.

These packages are SDK source/configuration inputs. They are not a prebuilt Android runtime and do not make Kotlin/Compose, Media3, or JVM libraries executable on Horizon OS.

## Implementation architecture

Keep the Android/iOS/desktop applications intact. Add a separate native application tree for Switch and share the native product implementation between both console builds.

### Build outputs

- Switch 1: `Metrolist-NX-Switch1.nro`, built against devkitPro + libnx.
- Switch 2: `Metrolist-NX-Switch2.nro`, built against devkitPro + libounce + OunceVK.

The two targets should compile the same application, domain, networking, storage, and UI source wherever possible. Platform-specific behavior belongs behind narrow interfaces rather than being forked throughout the application.

### Native layers

1. **Application/domain layer** — navigation state, settings, library, playlists, history, queue, content filters, lyrics, and app-level models.
2. **YouTube Music protocol layer** — native implementation of the required InnerTube request, authentication/session, response parsing, player configuration, signature/cipher, and segmented-stream behavior. InnerTubeX is the reference for existing behavior; it is a Kotlin library for Android/JVM/iOS and cannot simply be linked into a Horizon NRO.
3. **Networking layer** — HTTPS, cookies/session storage, headers, redirects, bounded downloads, cancellation, and WebSocket support where required.
4. **Playback layer** — stream selection, buffered reads, supported codecs, seeking, pause/resume, queue transitions, volume, and audio output. The Android Media3 and desktop FFmpeg integrations are replaced with a native decoder/output pipeline.
5. **Persistence layer** — SQLite-backed library, settings, cache metadata, migration/import/export, and safe writes to Switch storage.
6. **UI layer** — a native renderer that reproduces the Android tablet UI. It must expose the same screen states and design tokens rather than inventing a different Switch-style interface.
7. **Platform adapters** — input/touch, audio output, filesystem, network initialization, lifecycle/suspend-resume, and graphics device setup.

### Graphics and input strategy

Use SDL 2 as the cross-target window, event, controller, and touch foundation. Put drawing behind a renderer interface so that the application and widget code remain common.

- Switch 1 can use a standard GL path where supported; deko3d remains an optional Switch 1-specific backend if profiling proves it necessary.
- Switch 2 can use OunceVK's EGL/OpenGL ES path or Vulkan backend.
- Do not bind the whole application to deko3d: it is Tegra X1-specific and would create a second UI renderer for Switch 2.

The UI should use one logical landscape coordinate system and scale it to the active display. Keep the original tablet navigation and page proportions; controller focus states must be added without changing the touch layout.

## Feature-parity checklist

Every feature below needs a real implementation or an explicit documented platform limitation before release.

- [ ] YouTube Music browse, search, artist/album/playlist pages, and track details
- [ ] Account sign-in, session persistence, sign-out, and unauthenticated playback
- [ ] Streaming audio, seek, queue, repeat/shuffle, next/previous, and volume
- [ ] Library, favorites/likes, playlists, history, and local persistence
- [ ] Full tablet-landscape navigation and all primary screens
- [ ] Expanded player, mini-player-equivalent in-app state, artwork, and player styles
- [ ] Lyrics, translation, and romanization
- [ ] Settings, themes, fonts, icons, and language selection
- [ ] AI/explicit/SFW content filters
- [ ] Backup/restore and supported playlist imports
- [ ] Last.fm and ListenBrainz scrobbling
- [ ] Listen Together and its real-time synchronization
- [ ] Video playback, if retained in the Android feature set
- [ ] Music recognition and Canvas integrations
- [ ] DLNA / other casting integrations where the target APIs and network environment permit them
- [ ] Suspend/resume, controller navigation, touchscreen input, and error recovery

Android operating-system integrations such as Android notifications, Android intents, Android widgets, and Android background services do not have direct Horizon OS equivalents. Their in-app user-facing behavior should be preserved where possible, and any unavoidable difference must be documented rather than silently omitted.

## Acceptance gates

A release candidate is not complete until:

- Both NRO targets build from the same revision in reproducible CI.
- Each supported screen matches the Android tablet landscape reference in layout, visual hierarchy, typography, and state transitions.
- Every checked feature has a working end-to-end implementation; no mock data or placeholder controls remain.
- Account/session behavior, stream extraction, playback, seeking, and queue transitions have been tested on both consoles.
- Persistence survives app exit and console suspend/resume.
- Handheld and TV output, touch, Joy-Con navigation, focus visibility, and back/navigation behavior are tested.
- Memory, network failure, stream failure, and suspend/resume paths are checked on real hardware.

## Development rule

Do not add a throwaway demo app or mark a blank NRO as a port. Build the production architecture in the repository and complete the real application flows behind it. Intermediate engineering changes may be incremental, but they must contribute directly to the final product and must not be presented as feature-complete.
