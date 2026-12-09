#include <metrolist/AndroidTabletLayout.hpp>

#include <cassert>
#include <cmath>

using namespace metrolist::ui;

static bool near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}

int main() {
    const auto tablet = calculateAdaptiveLayout(1280.0f, 720.0f, false, true);
    assert(tablet.widthBreakpoint == WidthBreakpoint::Large);
    assert(tablet.heightBreakpoint == HeightBreakpoint::Medium);
    assert(tablet.navigationSuiteType == NavigationSuiteType::WideNavigationRailCollapsed);
    assert(tablet.recommendedPaneCount == 2);
    assert(tablet.maximumPaneCount == 2);
    assert(tablet.horizontalHomeShelves);
    assert(near(tablet.homeShelfSpacingDp, 16.0f));

    const auto compact = calculateAdaptiveLayout(390.0f, 844.0f, false, true);
    assert(compact.navigationSuiteType == NavigationSuiteType::ShortNavigationBarCompact);
    assert(compact.recommendedPaneCount == 1);
    assert(compact.maximumPaneCount == 1);

    const auto forcedBar = calculateAdaptiveLayout(1280.0f, 720.0f, true, false);
    assert(forcedBar.navigationSuiteType == NavigationSuiteType::NavigationBar);

    const auto compactFullBar = calculateAdaptiveLayout(390.0f, 844.0f, false, false);
    assert(compactFullBar.navigationSuiteType == NavigationSuiteType::NavigationBar);

    const auto viewport = makeDisplayViewport(1920, 1080, 1280.0f, 720.0f);
    assert(near(viewport.scale, 1.5f));
    assert(near(viewport.offsetX, 0.0f));
    assert(near(viewport.offsetY, 0.0f));

    const auto letterboxed = makeDisplayViewport(1280, 800, 1280.0f, 720.0f);
    assert(near(letterboxed.scale, 1.0f));
    assert(near(letterboxed.offsetX, 0.0f));
    assert(near(letterboxed.offsetY, 40.0f));

    const TabletPlayerTokens tokens{320.0f, 24.0f, 16.0f};
    const auto touchViewport = makeDisplayViewport(1920, 1080, 1280.0f, 720.0f);
    const auto centerTouch = mapTouchToLogicalDp(touchViewport, 960.0f, 540.0f);
    assert(centerTouch.insideViewport);
    assert(near(centerTouch.xDp, 640.0f));
    assert(near(centerTouch.yDp, 360.0f));

    const auto outsideTouch = mapTouchToLogicalDp(touchViewport, -1.0f, 540.0f);
    assert(!outsideTouch.insideViewport);

    const auto invalidTouch = mapTouchToLogicalDp(
        makeDisplayViewport(0, 0, 1280.0f, 720.0f),
        100.0f,
        100.0f
    );
    assert(!invalidTouch.insideViewport);

    const auto player = calculateTabletPlayerLayout(1280.0f, 800.0f, true, tokens);
    assert(!player.compactHeight);
    assert(!player.compactWidth);
    assert(near(player.primaryControlSizeDp, 104.0f));
    assert(near(player.horizontalPaddingDp, 24.0f));
    assert(near(player.verticalPaddingDp, 16.0f));
    assert(near(player.sectionGapDp, 28.0f));
    assert(near(player.artworkSizeDp, 226.0f));
    assert(near(player.topButtonSizeDp, 48.0f));
    assert(near(player.lyricsDrawerWidthDp, 616.0f));
    assert(near(player.contentMaxWidthDp, 616.0f));

    return 0;
}
