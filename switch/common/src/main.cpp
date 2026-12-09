#include <switch.h>

#include <cstdio>

#include <metrolist/GpuRuntime.hpp>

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

    while (appletMainLoop()) {
        padUpdate(&pad);

        if ((padGetButtonsDown(&pad) & HidNpadButton_Plus) != 0) {
            break;
        }

        gpu.beginUiFrame();

        if (!gpu.presentFrame()) {
            std::fprintf(stderr, "[Metrolist NX] Frame presentation failed.\n");
            break;
        }
    }

    gpu.shutdown();
    romfsExit();
    return 0;
}
