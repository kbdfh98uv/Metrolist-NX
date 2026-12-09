#pragma once

#include <array>
#include <cstdint>
#include <memory>

#include <metrolist/AndroidTabletLayout.hpp>
#include <metrolist/gpu_api.hpp>

namespace metrolist {

class UiRenderer final {
public:
    static constexpr std::uint32_t MaxQuads = 4096;
    static constexpr std::uint32_t SwapchainBufferCount = 3;

    UiRenderer() = default;
    ~UiRenderer();

    UiRenderer(const UiRenderer&) = delete;
    UiRenderer& operator=(const UiRenderer&) = delete;

    bool initialize(
        DkDevice device,
        const DkShader* vertexShader,
        const DkShader* solidFragmentShader
    ) noexcept;

    void shutdown() noexcept;

    bool isReady() const noexcept {
        return device_ != nullptr &&
            staging_ != nullptr &&
            vertexMemory_[0] != nullptr &&
            vertexMemory_[1] != nullptr &&
            vertexMemory_[2] != nullptr;
    }

    void beginFrame(const ui::DisplayViewport& viewport) noexcept;

    bool drawSolidRectDp(
        float x,
        float y,
        float width,
        float height,
        float red,
        float green,
        float blue,
        float alpha = 1.0f
    ) noexcept;

    // Uses the GPU buffer belonging to the just-acquired swapchain image.
    // This prevents CPU writes from racing the GPU's previous frame.
    bool flush(DkCmdBuf commandBuffer, std::uint32_t imageSlot) noexcept;

    std::uint32_t queuedQuadCount() const noexcept { return vertexCount_ / 6U; }

private:
    struct Vertex {
        float x;
        float y;
        float u;
        float v;
        float r;
        float g;
        float b;
        float a;
    };

    static constexpr std::uint32_t VertexCountPerQuad = 6;
    static constexpr std::uint32_t MaxVertices = MaxQuads * VertexCountPerQuad;
    static constexpr std::uint32_t VertexMemorySize = MaxVertices * sizeof(Vertex);

    void appendVertex(
        float x,
        float y,
        float u,
        float v,
        float red,
        float green,
        float blue,
        float alpha
    ) noexcept;

    DkDevice device_ = nullptr;
    DkShader vertexShader_{};
    DkShader fragmentShader_{};

    // CPU staging is never consumed by the GPU. Each acquired swapchain slot
    // receives its own GPU-visible copy before the corresponding draw.
    std::unique_ptr<Vertex[]> staging_;
    std::array<DkMemBlock, SwapchainBufferCount> vertexMemory_{};
    std::array<Vertex*, SwapchainBufferCount> gpuVertices_{};

    std::uint32_t vertexCount_ = 0;
    ui::DisplayViewport viewport_{};
};

} // namespace metrolist
