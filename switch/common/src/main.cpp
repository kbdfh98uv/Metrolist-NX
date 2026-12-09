#include <switch.h>

#include <cstdio>

#include <metrolist/GpuRuntime.hpp>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    consoleInit(nullptr);

#if defined(METROLIST_SWITCH2)
    std::printf("Metrolist NX — Nintendo Switch 2\n");
    std::printf("Graphics backend: Drako3D\n");
#elif defined(METROLIST_SWITCH1)
    std::printf("Metrolist NX — Nintendo Switch\n");
    std::printf("Graphics backend: Deko3D\n");
#endif

    const u32 supportedStyles =
        HidNpadStyleTag_NpadFullKey |
        HidNpadStyleTag_NpadHandheld |
        HidNpadStyleTag_NpadJoyDual |
        HidNpadStyleTag_NpadJoyLeft |
        HidNpadStyleTag_NpadJoyRight;
    padConfigureInput(1, supportedStyles);

    PadState pad{};
    padInitializeDefault(&pad);

    metrolist::GpuRuntime gpu;
    if (!gpu.initialize()) {
        std::printf("\nGPU initialization failed. See the log output for details.\n");
        std::printf("Press PLUS to exit.\n");

        while (appletMainLoop()) {
            padUpdate(&pad);
            if ((padGetButtonsDown(&pad) & HidNpadButton_Plus) != 0) {
                break;
            }
            consoleUpdate(nullptr);
            svcSleepThread(16'000'000LL);
        }

        consoleExit(nullptr);
        return 1;
    }

    std::printf("\nNative GPU device and graphics queue initialized.\n");
    std::printf("Press PLUS to exit.\n");

    // This entry point owns the Horizon applet lifecycle. The production UI,
    // swapchain, shader pipeline, and playback services are added in their
    // respective native modules; they are not simulated by this bootstrap.
    while (appletMainLoop()) {
        padUpdate(&pad);
        if ((padGetButtonsDown(&pad) & HidNpadButton_Plus) != 0) {
            break;
        }
        consoleUpdate(nullptr);
        svcSleepThread(16'000'000LL);
    }

    gpu.shutdown();
    consoleExit(nullptr);
    return 0;
}
