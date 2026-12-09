# Android tablet UI parity specification for Metrolist NX

This document records the actual Android/Kotlin UI structures that the native Switch application must reproduce. It is based on source inspection of the current repository, not a newly invented Switch layout.

## Product target

The target is the Android tablet experience in landscape orientation. Do not substitute the Android TV interface, a generic console launcher, a music-player-only shell, or desktop window chrome.

The Switch build must preserve the same content hierarchy, screen transitions, visual rhythm, artwork sizes/crops, typography, colors, settings, player states and feature behavior. Touchscreen input remains available in handheld mode. Every touch action must also have a practical controller equivalent, with visible focus and predictable back navigation.

## Android source-of-truth map

| Concern | Android source | Reuse/reference |
|---|---|---|
| Root app composition and route stack | `shared/src/commonMain/kotlin/com/metrolist/shared/ui/mobile/MobileApp.kt` | Root navigation, app-level state and screen wiring |
| Adaptive navigation | `ui/navigation/AdaptiveNavigationScaffold.kt` | Breakpoints, navigation rail/bar behavior and pane policy |
| Route model | `ui/navigation/Screen.kt` and `ui/mobile/MobileRoutes.kt` | Route inventory and navigation semantics |
| Home shelves | `ui/screens/HomeContent.kt` | Shelf types, spacing and horizontal shelf policy |
| Library | `ui/mobile/MobileLibrary.kt`, `ui/screens/LibraryContent.kt` | Library content and interactions |
| Search | `ui/screens/SearchScreen.kt`, `ui/screens/SearchContent.kt` | Query, filters, history and result presentations |
| Landscape/tablet player | `ui/player/PlayerLayout.kt`, `ui/player/PlayerScreen.kt` | Tablet player composition, artwork, controls and lyrics |
| Shared player components | `ui/components/MiniPlayer.kt`, `PlayerControls.kt`, artwork and lyrics components | Component appearance and interaction rules |
| Theme and typography | `ui/theme/` and `shared/src/commonMain/composeResources/` | Colors, type styles, icons, fonts, illustrations and localized strings |
| State and data behavior | `shared/.../viewmodels/`, `api/`, `auth/`, `db/`, `playback/`, `settings/` | Real data and user-visible state transitions |

The common Kotlin sources are the behavior and appearance reference. The current Gradle configuration does not declare a Horizon/Switch target, and Android Compose/Media3 code cannot be linked directly into a native NRO. The Switch application therefore needs native implementations driven by the same route, design-token, data-model and behavior specifications.

## Root app and navigation behavior

`MobileApp.kt` creates the home, search, library and player view models, connects the database and playback controller, owns the selected tab and nested route stack, and renders the route's real content. It calls:

```kotlin
currentAdaptiveLayout(
    AdaptiveFormFactor.TOUCH,
    forceBottomNavBar = Settings.shared.forceBottomNavBar,
    slimNavBar = Settings.shared.slimNavBar,
)
```

The Switch adaptation must use the TOUCH/tablet layout policy as its basis, not set the app to a TV form factor merely because a controller exists. Controller focus and key handling are an additional input layer.

The primary top-level tabs in the mobile application are Home, Search and Library (subject to the user's visibility settings). The remaining route stack includes detail pages, settings and integrations. The native implementation must preserve route history and back behavior rather than replacing all screens with a flat tab switcher.

## Adaptive layout rules to preserve

The Android source defines width breakpoints COMPACT, MEDIUM, EXPANDED, LARGE and EXTRA_LARGE, and height breakpoints COMPACT, MEDIUM and EXPANDED.

Important source rules:

- A compact-width window uses a compact short navigation bar by default.
- Wider windows use a collapsed wide navigation rail by default. User settings can force a bottom navigation bar.
- Two panes are recommended only when height is not compact and width is at least EXPANDED.
- The maximum pane count is one for compact height, three at EXTRA_LARGE width, two at MEDIUM-or-wider, otherwise one.
- Home shelves are horizontal when width is at least MEDIUM or the height breakpoint is compact.
- Home content uses 16 dp vertical shelf spacing at the wide breakpoint and 8 dp otherwise.

The native layout engine must mirror the same breakpoint thresholds and should work in logical dp coordinates. Do not hard-code physical pixel widths as if they were dp.

## Landscape/tablet player geometry

`PlayerScreen.kt` selects the landscape layout from the app's player layout policy. In the landscape path it uses `TabletPlayerContent` for the tablet layout or when the landscape queue is visible.

The current `PlayerLayout.kt` source defines:

- `TabletPlayerChromeHeight = 574 dp`
- `TabletPlayerCompactChromeHeight = 460 dp`
- compact height when the player height is below 720 dp
- compact width when the player width is below 600 dp
- primary transport control size of 64 dp in compact height and 104 dp otherwise
- top-row button size of 48 dp
- horizontal padding of 8 dp in compact width, 16 dp when height is compact, otherwise the shared landscape-player padding token
- vertical padding of 8 dp in compact height, otherwise the shared landscape-player vertical padding token
- section gap of 12 dp in compact height and 28 dp otherwise
- artwork size is constrained by the configured landscape artwork size, available height minus the corresponding tablet chrome height, available width, and a 160 dp minimum
- the lyrics drawer uses half of the available content width on non-compact widths; the main content width is limited to 760 dp when lyrics are not taking that drawer

The native player must also preserve the behavior attached to these regions: artwork swipe/seek, playback controls, repeat/shuffle, queue, cast controls where supported, lyrics visibility/scrolling/seeking, track navigation, and loading/error presentation. Layout dimensions are reference values, not permission to drop the underlying controls.

## Route and feature inventory

The existing `Screen.kt` model includes the following routes. The Switch release must account for every applicable route; routes tied exclusively to an Android OS integration may require a platform-specific replacement, but must not disappear without documentation.

- Primary: Home, Search, Library, History.
- Content/detail: Album, Artist, AboutArtist, Playlist, Podcast, Browse, HomeSection, AutoPlaylist.
- Player and listening: queue/player state, ListenTogether, ListenTogetherSettings, ListenTogetherServer, ListenTogetherBlockedUsers, ListenTogetherLogs.
- Account: Login, TokenLogin, SwitchChannel.
- Library/data management: Downloads, Storage, BackupRestore, PlaylistImport.
- Personalization: Settings, SettingsPage, Integrations, Discord, LastFm, ListenBrainz.
- Insights and utility: Statistics, StatisticsDetail, Wrapped, Recognition, RecognitionHistory, Updates, UpdateDetails, About, Devtools, PlaybackBenchmark.
- EasterEgg.

Android-only behavior such as intents, background services, app widgets, notifications, Android Auto and platform account pickers must be mapped to a suitable Horizon in-app flow or identified as a documented platform limitation.

## Native implementation rules

1. Maintain a shared logical dp layout model for Switch 1 and Switch 2.
2. Keep the same typography roles, iconography, colors, spacing tokens, shapes and artwork crops as the Android UI.
3. Load local font and image resources from the repository's shared Compose resources where licensing and native decoding permit; do not silently substitute a different font.
4. Separate UI state from Deko3D/Drako3D drawing code. A page should describe what to render; the renderer should decide how to submit GPU commands.
5. Keep one renderer abstraction with compile-time Deko3D and Drako3D API selection. No OpenGL/GL ES/Vulkan/Mesa path is allowed.
6. Controller support must include directional focus traversal, activation, back, scroll, seek and text-input handling. Touch support must remain intact.
7. Verify representative screenshots side by side against the Android tablet app at matching logical dimensions. Compare loading, populated, empty, error, selected, pressed/focused and player states.

## Current Switch status

The native runtime now creates the Dk device, graphics queue, three-image native NWindow swapchain, per-image command buffers, and submits a render-target clear before presenting the image. This validates the low-level frame/present path in source, not the Android UI. The current frame is still a background clear; the production widget renderer, text, artwork, layouts, route handling, network, persistence and playback remain to be implemented.

No Switch 1/2 NRO build or console execution has been verified yet in this environment.


## Native layout model added

The native source now contains `switch/common/include/metrolist/AndroidTabletLayout.hpp` and `switch/common/src/AndroidTabletLayout.cpp`.

The module implements:

- AndroidX WindowSizeClass thresholds used by the Android source: width 600 / 840 / 1200 / 1600 dp and height 480 / 900 dp.
- TOUCH/tablet navigation policy, recommended and maximum pane counts, horizontal Home shelf behavior and the 16 dp / 8 dp shelf spacing rule.
- An aspect-preserving logical-dp viewport transform for native pixel dimensions. It calculates scale and letterbox offsets instead of stretching the tablet layout.
- The landscape/tablet player geometry from `PlayerLayout.kt`: 720 dp compact-height threshold, 600 dp compact-width threshold, 574 dp / 460 dp chrome heights, 64 dp / 104 dp main controls, 48 dp top controls, compact padding and section gaps, 160 dp artwork minimum, lyrics drawer sizing and 760 dp content maximum.

The player geometry requires `TabletPlayerTokens` to be supplied with the existing Android artwork-size and landscape-padding design-token values. Those values are intentionally not guessed or replaced with Switch-only values.

Host unit tests are available through:

```sh
make -C switch test-ui
```

These tests cover the adaptive breakpoints, navigation type, pane counts, Home shelf spacing, aspect-preserving viewport mapping, and landscape player geometry. They validate the layout math only; they do not constitute a rendered screen or a hardware test.


## Native GPU UI draw layer added

`switch/common/include/metrolist/UiRenderer.hpp` and `switch/common/src/UiRenderer.cpp` implement the first reusable native widget-drawing primitive.

- Rectangles are specified in logical dp coordinates and converted through the shared aspect-preserving tablet viewport.
- Each rectangle becomes two triangles with position, UV and per-vertex color attributes.
- The renderer binds the Deko3D/Drako3D vertex and solid-fragment shader pair, vertex attributes/buffer state, viewport/scissor, rasterizer, multisample and color/blend state.
- Alpha blending is enabled for translucent surfaces.
- A CPU staging array is copied into one of three GPU vertex buffers chosen by the swapchain image slot. This avoids rewriting the same GPU memory while an earlier frame may still be in flight.

The frame entry point calls `beginUiFrame()` before each presentation. Native page code can enqueue rectangles with `drawSolidRectDp(...)`. No Home/Search/Library/player page currently feeds this renderer, so the visible application is still only the background clear. Textures, cover art, font rasterization, text shaping, rounded geometry, clipping, scroll behavior and actual screen composition remain outstanding.


## Touch coordinate mapping

The shared viewport now exposes `mapTouchToLogicalDp()`. It converts raw display-pixel coordinates into the same 1280×720 logical dp surface used by the landscape tablet layout. Touches that land in the aspect-ratio letterbox/pillarbox margins are explicitly marked outside the UI viewport and must not activate controls. Host tests cover center-point conversion, out-of-viewport rejection and invalid viewport dimensions.

The helper is independent of libnx HID polling so it can be tested on the host and reused by both the Switch 1 and Switch 2 input backends.
