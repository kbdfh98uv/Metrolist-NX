#include <switch.h>

#include <array>
#include <cstdint>
#include <cstdio>

#include <metrolist/GpuRuntime.hpp>
#include <metrolist/UiComponents.hpp>

namespace {

using metrolist::UiComponents;
using metrolist::UiTextureRegion;
using metrolist::UiColor;
using metrolist::UiRect;

enum class Page : std::uint8_t { Home = 0, Search = 1, Library = 2 };

constexpr UiColor Background{0.035f, 0.043f, 0.060f, 1.0f};
constexpr UiColor Surface{0.055f, 0.068f, 0.088f, 1.0f};
constexpr UiColor Border{0.14f, 0.17f, 0.21f, 1.0f};
constexpr UiColor Primary{0.94f, 0.96f, 0.98f, 1.0f};
constexpr UiColor Muted{0.60f, 0.65f, 0.72f, 1.0f};
constexpr UiColor Accent{0.25f, 0.72f, 0.60f, 1.0f};

constexpr std::uint32_t CoverSize = 256;
using CoverPixels = std::array<std::uint8_t, CoverSize * CoverSize * 4U>;

void buildDemoCover(CoverPixels& pixels) noexcept {
    for (std::uint32_t y = 0; y < CoverSize; ++y) {
        for (std::uint32_t x = 0; x < CoverSize; ++x) {
            const std::uint32_t offset = (y * CoverSize + x) * 4U;
            const std::uint32_t diagonal = (x + y) / 2U;
            const std::uint32_t band = ((x / 24U) + (y / 24U)) % 2U;
            const std::int32_t dx = static_cast<std::int32_t>(x) - 128;
            const std::int32_t dy = static_cast<std::int32_t>(y) - 128;
            const bool center = (dx * dx + dy * dy) < 4300;
            pixels[offset] = static_cast<std::uint8_t>(center ? 230U - diagonal / 3U : 30U + diagonal / 7U);
            pixels[offset + 1] = static_cast<std::uint8_t>(center ? 85U + x / 3U : 35U + y / 5U + band * 18U);
            pixels[offset + 2] = static_cast<std::uint8_t>(center ? 155U + y / 5U : 90U + x / 4U);
            pixels[offset + 3] = 255;
        }
    }
}

void drawNavItem(UiComponents& ui, Page page, Page item, const char* text, float y) noexcept {
    const bool selected = page == item;
    const UiRect bounds{24.0f, y, 68.0f, 48.0f};
    if (selected) {
        ui.card(bounds, {0.10f, 0.22f, 0.20f, 1.0f}, {0.18f, 0.43f, 0.36f, 1.0f});
    }
    ui.label(31.0f, y + 16.0f, 1.15f, text, selected ? Accent : Muted);
}

void drawScaffold(UiComponents& ui, Page page) noexcept {
    ui.card({16.0f, 16.0f, 84.0f, 688.0f}, Surface, Border);
    ui.label(39.0f, 34.0f, 3.0f, "M", Accent);
    drawNavItem(ui, page, Page::Home, "HOME", 112.0f);
    drawNavItem(ui, page, Page::Search, "FIND", 174.0f);
    drawNavItem(ui, page, Page::Library, "SAVED", 236.0f);

    ui.label(128.0f, 30.0f, 2.8f, "METROLIST", Primary);
    ui.label(130.0f, 64.0f, 1.35f, "Native Nintendo Switch interface", Muted);
    ui.card({120.0f, 610.0f, 1128.0f, 82.0f}, Surface, Border);
    ui.label(144.0f, 638.0f, 1.5f, "NOW PLAYING", Muted);
    ui.label(330.0f, 638.0f, 1.5f, "No track selected", Primary);
    ui.label(920.0f, 638.0f, 1.2f, "AUDIO BACKEND PENDING", Muted);
}

void drawHome(UiComponents& ui, const UiTextureRegion& cover) noexcept {
    ui.card({120.0f, 108.0f, 1128.0f, 252.0f}, {0.075f, 0.095f, 0.115f, 1.0f}, Border);
    ui.image(cover, {144.0f, 128.0f, 212.0f, 212.0f});
    ui.label(390.0f, 144.0f, 1.5f, "WELCOME BACK", Accent);
    ui.label(390.0f, 184.0f, 3.0f, "Discover your music", Primary);
    ui.label(392.0f, 232.0f, 1.65f, "Your listening space, ready to explore.", Muted);
    ui.button({390.0f, 278.0f, 190.0f, 54.0f}, "EXPLORE", Accent, {0.02f, 0.06f, 0.05f, 1.0f}, {0.38f, 0.88f, 0.74f, 1.0f});

    ui.label(122.0f, 392.0f, 2.3f, "QUICK PICKS", Primary);
    ui.trackRow({120.0f, 434.0f, 350.0f, 112.0f}, cover, "Night Drive", "Demo Artist", true);
    ui.trackRow({486.0f, 434.0f, 350.0f, 112.0f}, cover, "Afterglow", "Demo Artist", false);
    ui.trackRow({852.0f, 434.0f, 350.0f, 112.0f}, cover, "Blue Horizon", "Demo Artist", false);
}

void drawSearch(UiComponents& ui, const UiTextureRegion& cover) noexcept {
    ui.label(124.0f, 112.0f, 2.8f, "SEARCH", Primary);
    ui.label(126.0f, 151.0f, 1.5f, "Find artists, albums and tracks", Muted);
    ui.card({120.0f, 190.0f, 1080.0f, 66.0f}, Surface, {0.20f, 0.25f, 0.30f, 1.0f});
    ui.label(148.0f, 214.0f, 1.8f, "Search is ready for the music service connection", Muted);
    ui.label(124.0f, 292.0f, 2.1f, "POPULAR IN THIS DEMO", Primary);
    ui.trackRow({120.0f, 334.0f, 520.0f, 104.0f}, cover, "Night Drive", "Demo Artist - Track", false);
    ui.trackRow({664.0f, 334.0f, 520.0f, 104.0f}, cover, "Afterglow", "Demo Artist - Track", false);
    ui.trackRow({120.0f, 454.0f, 520.0f, 104.0f}, cover, "Blue Horizon", "Demo Artist - Track", false);
    ui.trackRow({664.0f, 454.0f, 520.0f, 104.0f}, cover, "Quiet Streets", "Demo Artist - Track", false);
    ui.label(124.0f, 570.0f, 1.2f, "Search backend and on-screen keyboard are not connected yet.", Muted);
}

void drawLibrary(UiComponents& ui, const UiTextureRegion& cover) noexcept {
    ui.label(124.0f, 112.0f, 2.8f, "YOUR LIBRARY", Primary);
    ui.label(126.0f, 151.0f, 1.5f, "Your saved music, playlists and albums", Muted);
    ui.button({120.0f, 196.0f, 160.0f, 48.0f}, "PLAYLISTS", Accent, {0.02f, 0.06f, 0.05f, 1.0f}, Accent);
    ui.button({294.0f, 196.0f, 140.0f, 48.0f}, "ALBUMS", Surface, Primary, Border);
    ui.button({448.0f, 196.0f, 140.0f, 48.0f}, "ARTISTS", Surface, Primary, Border);
    ui.label(124.0f, 282.0f, 2.1f, "PLAYLISTS", Primary);
    ui.trackRow({120.0f, 324.0f, 520.0f, 104.0f}, cover, "Favorites", "0 saved tracks", false);
    ui.trackRow({664.0f, 324.0f, 520.0f, 104.0f}, cover, "Recently played", "Listening history", false);
    ui.trackRow({120.0f, 444.0f, 520.0f, 104.0f}, cover, "Downloads", "Offline collection", false);
    ui.trackRow({664.0f, 444.0f, 520.0f, 104.0f}, cover, "Your playlists", "Saved collections", false);
    ui.label(124.0f, 570.0f, 1.2f, "Library persistence and service sync are not connected yet.", Muted);
}

void drawPage(UiComponents& ui, Page page, const UiTextureRegion& cover) noexcept {
    drawScaffold(ui, page);
    switch (page) {
        case Page::Home: drawHome(ui, cover); break;
        case Page::Search: drawSearch(ui, cover); break;
        case Page::Library: drawLibrary(ui, cover); break;
    }
}

Page pageFromX(float x, float y) noexcept {
    if (x < 112.0f && y >= 100.0f && y < 166.0f) return Page::Home;
    if (x < 112.0f && y >= 166.0f && y < 228.0f) return Page::Search;
    if (x < 112.0f && y >= 228.0f && y < 292.0f) return Page::Library;
    return Page::Home;
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    padConfigureInput(1, HidNpadStyleTag_NpadFullKey | HidNpadStyleTag_NpadHandheld |
        HidNpadStyleTag_NpadJoyDual | HidNpadStyleTag_NpadJoyLeft | HidNpadStyleTag_NpadJoyRight);
    PadState pad{};
    padInitializeDefault(&pad);
    hidInitializeTouchScreen();

    if (R_FAILED(romfsInit())) {
        std::fprintf(stderr, "[Metrolist NX] Failed to mount RomFS.\n");
        return 1;
    }

    metrolist::GpuRuntime gpu;
    if (!gpu.initialize()) {
        // Initialize the CPU console only after Deko3D has shut down. This avoids
        // sharing the default NWindow framebuffer with the native GPU runtime.
        // The previous path returned immediately and hid all stderr diagnostics.
        consoleInit(nullptr);
        consoleClear();
        std::printf("METROLIST NX - GRAPHICS INIT FAILED\\n\\n");
        std::printf("Deko3D could not initialize.\\n");
        std::printf("The app is being kept open so this is not\\n");
        std::printf("mistaken for an unexplained crash.\\n\\n");
        std::printf("Press + to exit.\\n");
        while (appletMainLoop()) {
            padUpdate(&pad);
            if ((padGetButtonsDown(&pad) & HidNpadButton_Plus) != 0) break;
        }
        romfsExit();
        while (appletMainLoop()) {
            padUpdate(&pad);
            if ((padGetButtonsDown(&pad) & HidNpadButton_Plus) != 0) break;
        }
        consoleExit(nullptr);
        romfsExit();
        return 1;
    }
    consoleExit(nullptr);

    static CoverPixels coverPixels{};
    buildDemoCover(coverPixels);
    UiTextureRegion cover{};
    if (!gpu.uiRenderer().registerImage(coverPixels.data(), CoverSize, CoverSize, cover)) {
        std::fprintf(stderr, "[Metrolist NX] Demo artwork could not be registered.\n");
    }

    UiComponents ui(gpu.uiRenderer());
    Page page = Page::Home;
    while (appletMainLoop()) {
        padUpdate(&pad);
        const u64 buttons = padGetButtonsDown(&pad);
        if ((buttons & HidNpadButton_Plus) != 0) break;
        if ((buttons & HidNpadButton_Left) != 0) {
            page = static_cast<Page>((static_cast<unsigned>(page) + 2U) % 3U);
        }
        if ((buttons & HidNpadButton_Right) != 0) {
            page = static_cast<Page>((static_cast<unsigned>(page) + 1U) % 3U);
        }

        HidTouchScreenState touch{};
        if (hidGetTouchScreenStates(&touch, 1) > 0 && touch.count > 0) {
            const auto logical = metrolist::ui::mapTouchToLogicalDp(
                gpu.viewport(), static_cast<float>(touch.touches[0].x),
                static_cast<float>(touch.touches[0].y));
            if (logical.insideViewport) page = pageFromX(logical.xDp, logical.yDp);
        }

        if ((buttons & HidNpadButton_A) != 0) {
            // A confirms the current page; Left/Right changes the section.
        }

        gpu.beginUiFrame();
        drawPage(ui, page, cover);
        if (!gpu.presentFrame()) {
            std::fprintf(stderr, "[Metrolist NX] Frame presentation failed.\n");
            break;
        }
    }

    gpu.shutdown();
    romfsExit();
    return 0;
}
