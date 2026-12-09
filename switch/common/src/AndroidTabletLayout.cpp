#include <metrolist/AndroidTabletLayout.hpp>

#include <algorithm>

namespace metrolist::ui {
namespace {

WidthBreakpoint widthBreakpointOf(float widthDp) noexcept {
    if (widthDp >= 1600.0f) return WidthBreakpoint::ExtraLarge;
    if (widthDp >= 1200.0f) return WidthBreakpoint::Large;
    if (widthDp >= 840.0f) return WidthBreakpoint::Expanded;
    if (widthDp >= 600.0f) return WidthBreakpoint::Medium;
    return WidthBreakpoint::Compact;
}

HeightBreakpoint heightBreakpointOf(float heightDp) noexcept {
    if (heightDp >= 900.0f) return HeightBreakpoint::Expanded;
    if (heightDp >= 480.0f) return HeightBreakpoint::Medium;
    return HeightBreakpoint::Compact;
}

float coerceAtLeast(float value, float minimum) noexcept {
    return std::max(value, minimum);
}

} // namespace

AdaptiveLayout calculateAdaptiveLayout(
    float widthDp,
    float heightDp,
    bool forceBottomNavBar,
    bool slimNavBar
) noexcept {
    const auto width = widthBreakpointOf(widthDp);
    const auto height = heightBreakpointOf(heightDp);

    const bool hasRoomForMultiplePanes =
        height != HeightBreakpoint::Compact &&
        width >= WidthBreakpoint::Expanded;

    const std::uint8_t recommendedPaneCount =
        hasRoomForMultiplePanes ? 2 : 1;

    std::uint8_t maximumPaneCount = 1;
    if (height != HeightBreakpoint::Compact) {
        if (width == WidthBreakpoint::ExtraLarge) {
            maximumPaneCount = 3;
        } else if (width >= WidthBreakpoint::Medium) {
            maximumPaneCount = 2;
        }
    }

    NavigationSuiteType navigationType =
        width == WidthBreakpoint::Compact
            ? NavigationSuiteType::ShortNavigationBarCompact
            : NavigationSuiteType::WideNavigationRailCollapsed;

    if (forceBottomNavBar) {
        navigationType =
            width == WidthBreakpoint::Compact
                ? NavigationSuiteType::ShortNavigationBarCompact
                : NavigationSuiteType::ShortNavigationBarMedium;
    }

    const bool usesNavigationBar =
        navigationType == NavigationSuiteType::ShortNavigationBarCompact ||
        navigationType == NavigationSuiteType::ShortNavigationBarMedium;
    if (usesNavigationBar && !slimNavBar) {
        navigationType = NavigationSuiteType::NavigationBar;
    }

    const bool horizontalShelves =
        width >= WidthBreakpoint::Medium ||
        height == HeightBreakpoint::Compact;

    return {
        width,
        height,
        navigationType,
        recommendedPaneCount,
        maximumPaneCount,
        horizontalShelves,
        width >= WidthBreakpoint::Expanded ? 16.0f : 8.0f,
    };
}

DisplayViewport makeDisplayViewport(
    std::uint32_t pixelWidth,
    std::uint32_t pixelHeight,
    float logicalWidthDp,
    float logicalHeightDp
) noexcept {
    if (pixelWidth == 0 || pixelHeight == 0 ||
        logicalWidthDp <= 0.0f || logicalHeightDp <= 0.0f) {
        return {pixelWidth, pixelHeight, logicalWidthDp, logicalHeightDp, 0.0f, 0.0f, 0.0f};
    }

    const float scaleX = static_cast<float>(pixelWidth) / logicalWidthDp;
    const float scaleY = static_cast<float>(pixelHeight) / logicalHeightDp;
    const float scale = std::min(scaleX, scaleY);

    const float contentWidth = logicalWidthDp * scale;
    const float contentHeight = logicalHeightDp * scale;

    return {
        pixelWidth,
        pixelHeight,
        logicalWidthDp,
        logicalHeightDp,
        scale,
        (static_cast<float>(pixelWidth) - contentWidth) * 0.5f,
        (static_cast<float>(pixelHeight) - contentHeight) * 0.5f,
    };
}

LogicalTouchPoint mapTouchToLogicalDp(
    const DisplayViewport& viewport,
    float pixelX,
    float pixelY
) noexcept {
    if (viewport.scale <= 0.0f ||
        viewport.pixelWidth == 0 ||
        viewport.pixelHeight == 0 ||
        viewport.logicalWidthDp <= 0.0f ||
        viewport.logicalHeightDp <= 0.0f) {
        return {0.0f, 0.0f, false};
    }

    const float contentWidth = viewport.logicalWidthDp * viewport.scale;
    const float contentHeight = viewport.logicalHeightDp * viewport.scale;
    const float localX = pixelX - viewport.offsetX;
    const float localY = pixelY - viewport.offsetY;

    const bool inside =
        localX >= 0.0f && localY >= 0.0f &&
        localX < contentWidth && localY < contentHeight;

    return {
        localX / viewport.scale,
        localY / viewport.scale,
        inside,
    };
}

TabletPlayerLayout calculateTabletPlayerLayout(
    float maxWidthDp,
    float maxHeightDp,
    bool lyricsVisible,
    const TabletPlayerTokens& tokens
) noexcept {
    const bool compactHeight = maxHeightDp < 720.0f;
    const bool compactWidth = maxWidthDp < 600.0f;

    const float horizontalPadding =
        compactWidth ? 8.0f :
        compactHeight ? 16.0f :
        tokens.landscapeHorizontalPaddingDp;

    const float verticalPadding =
        compactHeight ? 8.0f : tokens.landscapeVerticalPaddingDp;

    const float sectionGap = compactHeight ? 12.0f : 28.0f;
    const float chromeHeight = compactHeight ? 460.0f : 574.0f;
    const float artworkHeightLimit = coerceAtLeast(maxHeightDp - chromeHeight, 160.0f);
    const float artworkWidthLimit = coerceAtLeast(maxWidthDp - horizontalPadding * 2.0f, 0.0f);
    const float artworkSize = std::min({
        tokens.landscapeArtworkSizeDp,
        artworkHeightLimit,
        artworkWidthLimit,
    });

    const float drawerWidth =
        coerceAtLeast((maxWidthDp - horizontalPadding * 2.0f) / 2.0f, 0.0f);
    const bool useLyricsDrawer = lyricsVisible && !compactWidth;

    return {
        compactHeight,
        compactWidth,
        compactHeight ? 64.0f : 104.0f,
        horizontalPadding,
        verticalPadding,
        sectionGap,
        artworkSize,
        48.0f,
        drawerWidth,
        compactWidth ? 0.0f : 32.0f,
        useLyricsDrawer ? drawerWidth : 760.0f,
    };
}

} // namespace metrolist::ui
