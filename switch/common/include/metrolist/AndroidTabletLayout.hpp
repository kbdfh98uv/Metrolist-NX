#pragma once

#include <cstdint>

namespace metrolist::ui {

enum class WidthBreakpoint : std::uint8_t {
    Compact,
    Medium,
    Expanded,
    Large,
    ExtraLarge,
};

enum class HeightBreakpoint : std::uint8_t {
    Compact,
    Medium,
    Expanded,
};

enum class NavigationSuiteType : std::uint8_t {
    ShortNavigationBarCompact,
    ShortNavigationBarMedium,
    NavigationBar,
    WideNavigationRailCollapsed,
};

struct AdaptiveLayout {
    WidthBreakpoint widthBreakpoint;
    HeightBreakpoint heightBreakpoint;
    NavigationSuiteType navigationSuiteType;
    std::uint8_t recommendedPaneCount;
    std::uint8_t maximumPaneCount;
    bool horizontalHomeShelves;
    float homeShelfSpacingDp;
};

struct DisplayViewport {
    std::uint32_t pixelWidth;
    std::uint32_t pixelHeight;
    float logicalWidthDp;
    float logicalHeightDp;
    float scale;
    float offsetX;
    float offsetY;
};

// Mirrors shared/ui/navigation/AdaptiveNavigationScaffold.kt.
// The dimensions passed here are logical dp, never raw framebuffer pixels.
AdaptiveLayout calculateAdaptiveLayout(
    float widthDp,
    float heightDp,
    bool forceBottomNavBar,
    bool slimNavBar
) noexcept;

// Computes a centered, aspect-preserving mapping from the logical UI surface
// into the current native display. This avoids stretching the tablet layout.
DisplayViewport makeDisplayViewport(
    std::uint32_t pixelWidth,
    std::uint32_t pixelHeight,
    float logicalWidthDp,
    float logicalHeightDp
) noexcept;

struct LogicalTouchPoint {
    float xDp;
    float yDp;
    bool insideViewport;
};

// Converts native touchscreen pixels to the logical Android-tablet canvas.
// Letterbox/pillarbox touches are reported as outside instead of being
// incorrectly dispatched to a UI component.
LogicalTouchPoint mapTouchToLogicalDp(
    const DisplayViewport& viewport,
    float pixelX,
    float pixelY
) noexcept;

struct TabletPlayerTokens {
    float landscapeArtworkSizeDp;
    float landscapeHorizontalPaddingDp;
    float landscapeVerticalPaddingDp;
};

struct TabletPlayerLayout {
    bool compactHeight;
    bool compactWidth;
    float primaryControlSizeDp;
    float horizontalPaddingDp;
    float verticalPaddingDp;
    float sectionGapDp;
    float artworkSizeDp;
    float topButtonSizeDp;
    float lyricsDrawerWidthDp;
    float contentHorizontalPaddingDp;
    float contentMaxWidthDp;
};

// Mirrors the landscape branch of shared/ui/player/PlayerLayout.kt.
// The three design tokens are injected because their authoritative definitions
// must be reused rather than replaced with guessed Switch-specific values.
TabletPlayerLayout calculateTabletPlayerLayout(
    float maxWidthDp,
    float maxHeightDp,
    bool lyricsVisible,
    const TabletPlayerTokens& tokens
) noexcept;

} // namespace metrolist::ui
