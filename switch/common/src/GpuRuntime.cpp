#include <metrolist/GpuRuntime.hpp>

#include <switch.h>

#include <cstdio>
#include <limits>

namespace metrolist {
namespace {

constexpr std::uint32_t CommandMemorySize = 0x10000;
constexpr std::uint32_t MemBlockAlignment = DK_MEMBLOCK_ALIGNMENT;

bool alignToMemBlock(std::uint64_t value, std::uint32_t& result) noexcept {
    const std::uint64_t aligned =
        (value + MemBlockAlignment - 1U) & ~(static_cast<std::uint64_t>(MemBlockAlignment) - 1U);
    if (aligned > std::numeric_limits<std::uint32_t>::max()) {
        return false;
    }
    result = static_cast<std::uint32_t>(aligned);
    return true;
}

} // namespace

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

bool GpuRuntime::initializeDevice() noexcept {
    DkDeviceMaker deviceMaker{};
    dkDeviceMakerDefaults(&deviceMaker);
    deviceMaker.cbDebug = &GpuRuntime::onGpuDebugMessage;

    // The devkitPro Switch image currently ships Deko3D 0.5.x, which does
    // not expose YAxisPointsDown. With OriginUpperLeft, clip-space Y remains
    // upward; UiRenderer performs the logical top-left to clip-space flip.
    deviceMaker.flags =
        DkDeviceFlags_DepthZeroToOne |
        DkDeviceFlags_OriginUpperLeft;

    device_ = dkDeviceCreate(&deviceMaker);
    if (device_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] Failed to create DkDevice.\n");
        return false;
    }

    DkQueueMaker queueMaker{};
    dkQueueMakerDefaults(&queueMaker, device_);
    queueMaker.flags =
        DkQueueFlags_Graphics |
        DkQueueFlags_MediumPrio |
        DkQueueFlags_DisableZcull;

    queue_ = dkQueueCreate(&queueMaker);
    if (queue_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] Failed to create graphics queue.\n");
        return false;
    }

    return true;
}

bool GpuRuntime::initializeSwapchain() noexcept {
    NWindow* window = nwindowGetDefault();
    if (window == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] Default NWindow is unavailable.\n");
        return false;
    }

    if (R_FAILED(nwindowGetDimensions(window, &width_, &height_)) || width_ == 0 || height_ == 0) {
        std::fprintf(stderr, "[Metrolist NX] Could not query display dimensions.\n");
        return false;
    }

    // Use a fixed logical tablet canvas. The viewport preserves its aspect
    // ratio and scales the same UI to handheld and docked output.
    viewport_ = ui::makeDisplayViewport(width_, height_, 1280.0f, 720.0f);

    DkImageLayoutMaker layoutMaker{};
    dkImageLayoutMakerDefaults(&layoutMaker, device_);
    layoutMaker.flags = DkImageFlags_UsageRender | DkImageFlags_UsagePresent;
    layoutMaker.format = DkImageFormat_RGBA8_Unorm;
    layoutMaker.dimensions[0] = width_;
    layoutMaker.dimensions[1] = height_;
    layoutMaker.dimensions[2] = 1;
    dkImageLayoutInitialize(&imageLayout_, &layoutMaker);

    std::uint32_t imageMemorySize = 0;
    if (!alignToMemBlock(dkImageLayoutGetSize(&imageLayout_), imageMemorySize)) {
        std::fprintf(stderr, "[Metrolist NX] Display image allocation is too large.\n");
        return false;
    }

    std::array<DkImage const*, SwapchainImageCount> imagePointers{};

    for (std::uint32_t index = 0; index < SwapchainImageCount; ++index) {
        DkMemBlockMaker imageMemoryMaker{};
        dkMemBlockMakerDefaults(&imageMemoryMaker, device_, imageMemorySize);
        imageMemoryMaker.flags =
            DkMemBlockFlags_CpuUncached |
            DkMemBlockFlags_GpuCached |
            DkMemBlockFlags_Image;

        imageMemory_[index] = dkMemBlockCreate(&imageMemoryMaker);
        if (imageMemory_[index] == nullptr) {
            std::fprintf(stderr, "[Metrolist NX] Failed to allocate swapchain image memory.\n");
            return false;
        }

        dkImageInitialize(&images_[index], &imageLayout_, imageMemory_[index], 0);
        imagePointers[index] = &images_[index];
    }

    DkSwapchainMaker swapchainMaker{};
    dkSwapchainMakerDefaults(
        &swapchainMaker,
        device_,
        window,
        imagePointers.data(),
        static_cast<std::uint32_t>(imagePointers.size())
    );

    swapchain_ = dkSwapchainCreate(&swapchainMaker);
    if (swapchain_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] Failed to create display swapchain.\n");
        return false;
    }

    dkSwapchainSetSwapInterval(swapchain_, 1);
    return true;
}

bool GpuRuntime::initializeCommandBuffers() noexcept {
    for (std::uint32_t index = 0; index < SwapchainImageCount; ++index) {
        DkCmdBufMaker commandBufferMaker{};
        dkCmdBufMakerDefaults(&commandBufferMaker, device_);

        commandBuffers_[index] = dkCmdBufCreate(&commandBufferMaker);
        if (commandBuffers_[index] == nullptr) {
            std::fprintf(stderr, "[Metrolist NX] Failed to create command buffer.\n");
            return false;
        }

        DkMemBlockMaker commandMemoryMaker{};
        dkMemBlockMakerDefaults(&commandMemoryMaker, device_, CommandMemorySize);
        commandMemory_[index] = dkMemBlockCreate(&commandMemoryMaker);
        if (commandMemory_[index] == nullptr) {
            std::fprintf(stderr, "[Metrolist NX] Failed to allocate command memory.\n");
            return false;
        }

        dkCmdBufAddMemory(commandBuffers_[index], commandMemory_[index], 0, CommandMemorySize);
    }

    return true;
}

bool GpuRuntime::initializeShaders() noexcept {
    if (!loadShaderModule(device_, "romfs:/shaders/ui_quad.dksh", DkStage_Vertex, shaders_[0]) ||
        !loadShaderModule(device_, "romfs:/shaders/ui_image.dksh", DkStage_Fragment, shaders_[1]) ||
        !loadShaderModule(device_, "romfs:/shaders/ui_solid.dksh", DkStage_Fragment, shaders_[2])) {
        return false;
    }

    return uiRenderer_.initialize(
        device_,
        &shaders_[0].shader,
        &shaders_[1].shader
    );
}

void GpuRuntime::releaseShaders() noexcept {
    uiRenderer_.shutdown();
    for (auto& shader : shaders_) {
        unloadShaderModule(shader);
    }
}

bool GpuRuntime::initialize() noexcept {
    if (isReady()) {
        return true;
    }

    if (!initializeDevice()) {
        shutdown();
        return false;
    }

    if (!initializeSwapchain()) {
        shutdown();
        return false;
    }

    if (!initializeCommandBuffers()) {
        shutdown();
        return false;
    }

    if (!initializeShaders()) {
        shutdown();
        return false;
    }

    std::fprintf(
        stderr,
        "[Metrolist NX] Native display ready: %ux%u, %s\n",
        width_,
        height_,
#if defined(METROLIST_SWITCH2)
        "Drako3D"
#else
        "Deko3D"
#endif
    );
    return true;
}

void GpuRuntime::beginUiFrame() noexcept {
    uiRenderer_.beginFrame(viewport_);
}

bool GpuRuntime::drawSolidRectDp(
    float x,
    float y,
    float width,
    float height,
    float red,
    float green,
    float blue,
    float alpha
) noexcept {
    return uiRenderer_.drawSolidRectDp(x, y, width, height, red, green, blue, alpha);
}

bool GpuRuntime::presentFrame() noexcept {
    if (!isReady()) {
        return false;
    }

    // The swapchain acquire waits for the compositor to release this image.
    // Command memory is ringed by swapchain slot, so a slot's command buffer
    // is only reset when that same display image becomes available again.
    const int imageSlot = dkQueueAcquireImage(queue_, swapchain_);
    if (imageSlot < 0 || imageSlot >= static_cast<int>(SwapchainImageCount)) {
        std::fprintf(stderr, "[Metrolist NX] Swapchain returned an invalid image slot.\n");
        return false;
    }

    DkCmdBuf commandBuffer = commandBuffers_[static_cast<std::size_t>(imageSlot)];
    dkCmdBufClear(commandBuffer);

    DkImageView colorView{};
    dkImageViewDefaults(&colorView, &images_[static_cast<std::size_t>(imageSlot)]);
    DkImageView const* colorTargets[] = { &colorView };

    dkCmdBufBindRenderTargets(commandBuffer, colorTargets, 1, nullptr);

    // Clear the frame first, then let the native UI batch renderer overlay
    // the current frame's Android-tablet layout commands.
    dkCmdBufClearColorFloat(
        commandBuffer,
        0,
        DkColorMask_RGBA,
        0.035f,
        0.040f,
        0.055f,
        1.0f
    );

    if (!uiRenderer_.flush(commandBuffer, static_cast<std::uint32_t>(imageSlot))) {
        std::fprintf(stderr, "[Metrolist NX] UI batch submission failed.\n");
        return false;
    }

    const DkCmdList commands = dkCmdBufFinishList(commandBuffer);
    dkQueueSubmitCommands(queue_, commands);
    dkQueuePresentImage(queue_, swapchain_, imageSlot);
    return !dkQueueIsInErrorState(queue_);
}

void GpuRuntime::releaseCommandBuffers() noexcept {
    for (std::size_t index = 0; index < SwapchainImageCount; ++index) {
        if (commandBuffers_[index] != nullptr) {
            dkCmdBufDestroy(commandBuffers_[index]);
            commandBuffers_[index] = nullptr;
        }
        if (commandMemory_[index] != nullptr) {
            dkMemBlockDestroy(commandMemory_[index]);
            commandMemory_[index] = nullptr;
        }
    }
}

void GpuRuntime::releaseSwapchain() noexcept {
    if (swapchain_ != nullptr) {
        dkSwapchainDestroy(swapchain_);
        swapchain_ = nullptr;
    }

    for (std::size_t index = 0; index < SwapchainImageCount; ++index) {
        if (imageMemory_[index] != nullptr) {
            dkMemBlockDestroy(imageMemory_[index]);
            imageMemory_[index] = nullptr;
        }
    }
}

void GpuRuntime::shutdown() noexcept {
    if (queue_ != nullptr) {
        dkQueueWaitIdle(queue_);
    }

    releaseCommandBuffers();
    releaseShaders();
    releaseSwapchain();

    if (queue_ != nullptr) {
        dkQueueDestroy(queue_);
        queue_ = nullptr;
    }

    if (device_ != nullptr) {
        dkDeviceDestroy(device_);
        device_ = nullptr;
    }

    width_ = 0;
    height_ = 0;
    viewport_ = {};
}

} // namespace metrolist
