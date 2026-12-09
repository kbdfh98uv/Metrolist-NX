#pragma once

#include <metrolist/gpu_api.hpp>

namespace metrolist {

class GpuRuntime final {
public:
    GpuRuntime() = default;
    ~GpuRuntime();

    GpuRuntime(const GpuRuntime&) = delete;
    GpuRuntime& operator=(const GpuRuntime&) = delete;

    bool initialize() noexcept;
    void shutdown() noexcept;

    bool isReady() const noexcept {
        return device_ != nullptr && queue_ != nullptr;
    }

private:
    static void onGpuDebugMessage(
        void* userData,
        const char* context,
        DkResult result,
        const char* message
    );

    DkDevice device_ = nullptr;
    DkQueue queue_ = nullptr;
};

} // namespace metrolist
