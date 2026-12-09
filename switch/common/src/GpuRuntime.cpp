#include <metrolist/GpuRuntime.hpp>

#include <cstdio>

namespace metrolist {

GpuRuntime::~GpuRuntime() {
    shutdown();
}

void GpuRuntime::onGpuDebugMessage(
    void* userData,
    const char* context,
    DkResult result,
    const char* message
) {
    (void)userData;
    std::fprintf(
        stderr,
        "[Metrolist NX][GPU] %s (result=%d): %s\n",
        context != nullptr ? context : "unknown context",
        static_cast<int>(result),
        message != nullptr ? message : "no message"
    );
}

bool GpuRuntime::initialize() noexcept {
    if (isReady()) {
        return true;
    }

    DkDeviceMaker deviceMaker{};
    dkDeviceMakerDefaults(&deviceMaker);
    deviceMaker.cbDebug = &GpuRuntime::onGpuDebugMessage;

    device_ = dkDeviceCreate(&deviceMaker);
    if (device_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] Failed to create DkDevice.\n");
        return false;
    }

    DkQueueMaker queueMaker{};
    dkQueueMakerDefaults(&queueMaker, device_);

    // The first renderer workload is a 2D UI. Do not reserve compute or
    // Zcull resources until a concrete workload requires them.
    queueMaker.flags =
        DkQueueFlags_Graphics |
        DkQueueFlags_MediumPrio |
        DkQueueFlags_DisableZcull;

    queue_ = dkQueueCreate(&queueMaker);
    if (queue_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] Failed to create graphics queue.\n");
        dkDeviceDestroy(device_);
        device_ = nullptr;
        return false;
    }

    return true;
}

void GpuRuntime::shutdown() noexcept {
    if (queue_ != nullptr) {
        dkQueueWaitIdle(queue_);
        dkQueueDestroy(queue_);
        queue_ = nullptr;
    }

    if (device_ != nullptr) {
        dkDeviceDestroy(device_);
        device_ = nullptr;
    }
}

} // namespace metrolist
