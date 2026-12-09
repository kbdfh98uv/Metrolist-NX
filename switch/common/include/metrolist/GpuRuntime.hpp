#pragma once

#include <array>
#include <cstdint>

#include <metrolist/gpu_api.hpp>

namespace metrolist {

class GpuRuntime final {
public:
    static constexpr std::uint32_t SwapchainImageCount = 3;

    GpuRuntime() = default;
    ~GpuRuntime();

    GpuRuntime(const GpuRuntime&) = delete;
    GpuRuntime& operator=(const GpuRuntime&) = delete;

    bool initialize() noexcept;
    bool presentFrame() noexcept;
    void shutdown() noexcept;

    bool isReady() const noexcept {
        return device_ != nullptr && queue_ != nullptr && swapchain_ != nullptr;
    }

    std::uint32_t width() const noexcept { return width_; }
    std::uint32_t height() const noexcept { return height_; }

private:
    bool initializeDevice() noexcept;
    bool initializeSwapchain() noexcept;
    bool initializeCommandBuffers() noexcept;
    void releaseSwapchain() noexcept;
    void releaseCommandBuffers() noexcept;

    static void onGpuDebugMessage(
        void* userData,
        const char* context,
        DkResult result,
        const char* message
    );

    DkDevice device_ = nullptr;
    DkQueue queue_ = nullptr;
    DkSwapchain swapchain_ = nullptr;

    DkImageLayout imageLayout_{};
    std::array<DkImage, SwapchainImageCount> images_{};
    std::array<DkMemBlock, SwapchainImageCount> imageMemory_{};

    std::array<DkCmdBuf, SwapchainImageCount> commandBuffers_{};
    std::array<DkMemBlock, SwapchainImageCount> commandMemory_{};

    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
};

} // namespace metrolist
