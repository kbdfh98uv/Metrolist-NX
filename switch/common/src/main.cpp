#include <switch.h>

#include <array>
#include <cstdint>
#include <cstdio>

#include <metrolist/GpuRuntime.hpp>
#include <metrolist/UiComponents.hpp>

namespace {

using metrolist::UiColor;
using metrolist::UiComponents;
using metrolist::UiRect;
using metrolist::UiTextureRegion;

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

            pixels[offset + 0] = static_cast<std::uint8_t>(
                center ? 230U - (diagonal / 3U) : 30U + (diagonal / 7U)
            );
            pixels[offset + 1] = static_cast<std::uint8_t>(
                center ? 85U + (x / 3U) : 35U + (y / 5U) + band * 18U
            );
            pixels[offset + 2] = static_cast<std::uint8_t>(
                center ? 155U + (y / 5U) : 90U + (x / 4U)
            );
            pixels[offset + 3] = 255;
        }
    }
}

void drawHomeScreen(
    metrolist::GpuRuntime& gpu,
    UiComponents& ui,
    const UiTextureRegion& cover
) noexcept {
    using metrolist::UiColor;

    auto& renderer = gpu.uiRenderer();

    // Main canvas and navigation rail.
    renderer.drawSolidRectDp(0.0f, 0.0f, 1280.0f, 720.0f,
                             0.035f, 0.043f, 0.060f, 1.0f);
    ui.card(
        {16.0f, 16.0f, 84.0f, 688.0f},
        {0.055f, 0.065f, 0.085f, 1.0f},
        {0.12f, 0.14f, 0.18f, 1.0f}
    );
    ui.label(39.0f, 34.0f, 3.0f, "M", {0.38f, 0.82f, 0.70f, 1.0f});
    ui.label(28.0f, 116.0f, 1.35f, "HOME", {0.90f, 0.94f, 0.98f, 1.0f});
    ui.label(28.0f, 178.0f, 1.35f, "SEARCH", {0.58f, 0.63f, 0.70f, 1.0f});
    ui.label(28.0f, 240.0f, 1.35f, "LIBRARY", {0.58f, 0.63f, 0.70f, 1.0f});

    // Header.
    ui.label(128.0f, 34.0f, 3.0f, "METROLIST", {0.94f, 0.96f, 0.98f, 1.0f});
    ui.label(130.0f, 67.0f, 1.5f, "Your music, in one place", {0.58f, 0.64f, 0.72f, 1.0f});
    ui.button(
        {820.0f, 24.0f, 330.0f, 52.0f},
        "SEARCH MUSIC",
        {0.075f, 0.090f, 0.115f, 1.0f},
        {0.78f, 0.83f, 0.90f, 1.0f},
        {0.16f, 0.19f, 0.24f, 1.0f}
    );

    // Featured panel with a real GPU texture and text.
    ui.card(
        {120.0f, 108.0f, 1128.0f, 252.0f},
        {0.075f, 0.095f, 0.115f, 1.0f},
        {0.15f, 0.18f, 0.22f, 1.0f}
    );
    ui.image(cover, {144.0f, 128.0f, 212.0f, 212.0f});
    ui.label(390.0f, 144.0f, 1.5f, "MADE FOR YOU", {0.43f, 0.82f, 0.72f, 1.0f});
    ui.label(390.0f, 184.0f, 3.0f, "Your daily mix", {0.96f, 0.97f, 0.99f, 1.0f});
    ui.label(392.0f, 232.0f, 1.75f, "A fresh collection for this demo screen", {0.64f, 0.69f, 0.76f, 1.0f});
    ui.button(
        {390.0f, 278.0f, 164.0f, 54.0f},
        "PLAY",
        {0.25f, 0.72f, 0.60f, 1.0f},
        {0.025f, 0.060f, 0.050f, 1.0f},
        {0.38f, 0.88f, 0.74f, 1.0f}
    );
    ui.button(
        {570.0f, 278.0f, 164.0f, 54.0f},
        "SHUFFLE",
        {0.10f, 0.13f, 0.17f, 1.0f},
        {0.89f, 0.92f, 0.96f, 1.0f},
        {0.18f, 0.22f, 0.27f, 1.0f}
    );

    // Reusable track-row components.
    ui.label(122.0f, 392.0f, 2.5f, "RECENTLY PLAYED", {0.93f, 0.95f, 0.98f, 1.0f});
    ui.trackRow(
        {120.0f, 434.0f, 350.0f, 112.0f},
        cover,
        "Night Drive",
        "Demo Artist",
        true
    );
    ui.trackRow(
        {486.0f, 434.0f, 350.0f, 112.0f},
        cover,
        "Afterglow",
        "Demo Artist",
        false
    );
    ui.trackRow(
        {852.0f, 434.0f, 350.0f, 112.0f},
        cover,
        "Blue Horizon",
        "Demo Artist",
        false
    );

    // Bottom player strip is a visual component only; playback is not wired.
    ui.card(
        {120.0f, 610.0f, 1128.0f, 82.0f},
        {0.055f, 0.068f, 0.088f, 1.0f},
        {0.14f, 0.17f, 0.21f, 1.0f}
    );
    ui.image(cover, {136.0f, 620.0f, 60.0f, 60.0f});
    ui.label(214.0f, 626.0f, 1.8f, "Night Drive", {0.94f, 0.96f, 0.98f, 1.0f});
    ui.label(214.0f, 652.0f, 1.3f, "Demo Artist", {0.60f, 0.65f, 0.72f, 1.0f});
    ui.label(600.0f, 637.0f, 1.5f, "PREVIEW UI - AUDIO NOT CONNECTED", {0.54f, 0.61f, 0.69f, 1.0f});
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    const u32 supportedStyles =
        HidNpadStyleTag_NpadFullKey |
        HidNpadStyleTag_NpadHandheld |
        HidNpadStyleTag_NpadJoyDual |
        HidNpadStyleTag_NpadJoyLeft |
        HidNpadStyleTag_NpadJoyRight;
    padConfigureInput(1, supportedStyles);

    PadState pad{};
    padInitializeDefault(&pad);

    const Result romfsResult = romfsInit();
    if (R_FAILED(romfsResult)) {
        std::fprintf(stderr, "[Metrolist NX] Failed to mount RomFS: 0x%08X\n", static_cast<unsigned>(romfsResult));
        return 1;
    }

    metrolist::GpuRuntime gpu;
    if (!gpu.initialize()) {
        std::fprintf(stderr, "[Metrolist NX] Native graphics initialization failed.\n");
        romfsExit();
        return 1;
    }

    static CoverPixels coverPixels{};
    buildDemoCover(coverPixels);
    UiTextureRegion cover{};
    if (!gpu.uiRenderer().registerImage(
            coverPixels.data(), CoverSize, CoverSize, cover)) {
        std::fprintf(stderr, "[Metrolist NX] Demo artwork did not fit in the UI texture atlas.\n");
    }

    UiComponents ui(gpu.uiRenderer());

    while (appletMainLoop()) {
        padUpdate(&pad);

        if ((padGetButtonsDown(&pad) & HidNpadButton_Plus) != 0) {
            break;
        }

        gpu.beginUiFrame();
        drawHomeScreen(gpu, ui, cover);

        if (!gpu.presentFrame()) {
            std::fprintf(stderr, "[Metrolist NX] Frame presentation failed.\n");
            break;
        }
    }

    gpu.shutdown();
    romfsExit();
    return 0;
}
