#pragma once

#include <cstdint>

#include <metrolist/AndroidTabletLayout.hpp>
#include <metrolist/gpu_api.hpp>

namespace metrolist {

class UiRenderer final {
public:
    static constexpr std::uint32_t MaxQuads = 4096;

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

    bool flush(DkCmdBuf commandBuffer) noexcept;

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
    static constexpr std::uint32_t VertexMemorySize =
        MaxQuads * VertexCountPerQuad * sizeof(Vertex);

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
    const DkShader* vertexShader_ = nullptr;
    const DkShader* fragmentShader_ = nullptr;
    DkMemBlock vertexMemory_ = nullptr;
    Vertex* vertices_ = nullptr;
    std::uint32_t vertexCount_ = 0;
    ui::DisplayViewport viewport_{};
};

} // namespace metrolist
