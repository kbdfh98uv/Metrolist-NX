#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

#include <metrolist/AndroidTabletLayout.hpp>
#include <metrolist/gpu_api.hpp>

namespace metrolist {

struct UiTextureRegion {
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool valid = false;
};

class UiRenderer final {
public:
    static constexpr std::uint32_t MaxQuads = 4096;
    static constexpr std::uint32_t SwapchainBufferCount = 3;
    static constexpr std::uint32_t AtlasWidth = 1024;
    static constexpr std::uint32_t AtlasHeight = 1024;
    static constexpr std::uint32_t AtlasPitch = AtlasWidth * 4;

    UiRenderer() = default;
    ~UiRenderer();

    UiRenderer(const UiRenderer&) = delete;
    UiRenderer& operator=(const UiRenderer&) = delete;

    // The fragment shader must be ui_image.frag (binding 0 is the atlas).
    // Solid rectangles and glyphs are sampled from the same RGBA atlas.
    bool initialize(
        DkDevice device,
        const DkShader* vertexShader,
        const DkShader* imageFragmentShader
    ) noexcept;

    void shutdown() noexcept;

    bool isReady() const noexcept {
        return device_ != nullptr &&
            staging_ != nullptr &&
            vertexMemory_[0] != nullptr &&
            vertexMemory_[1] != nullptr &&
            vertexMemory_[2] != nullptr &&
            textureMemory_ != nullptr &&
            imageDescriptorMemory_ != nullptr &&
            samplerDescriptorMemory_ != nullptr &&
            atlasCpu_ != nullptr;
    }

    void beginFrame(const ui::DisplayViewport& viewport) noexcept;

    // Registers tightly packed RGBA8 pixels in the shared atlas. Register
    // images before drawing them; a false result means the atlas is full.
    bool registerImage(
        const std::uint8_t* rgbaPixels,
        std::uint32_t width,
        std::uint32_t height,
        UiTextureRegion& output
    ) noexcept;

    bool drawImageDp(
        const UiTextureRegion& image,
        float x,
        float y,
        float width,
        float height,
        float red = 1.0f,
        float green = 1.0f,
        float blue = 1.0f,
        float alpha = 1.0f
    ) noexcept;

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

    // Bitmap text is ASCII U+0020..U+007E. Unsupported UTF-8 bytes are
    // replaced with '?'; pixelScale is in logical dp per source bitmap pixel.
    bool drawTextDp(
        float x,
        float y,
        float pixelScale,
        const char* text,
        float red = 1.0f,
        float green = 1.0f,
        float blue = 1.0f,
        float alpha = 1.0f
    ) noexcept;

    float measureTextDp(const char* text, float pixelScale) const noexcept;

    // Uses the GPU buffer belonging to the just-acquired swapchain image.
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
    static constexpr std::uint32_t AtlasMemoryAlignment = DK_MEMBLOCK_ALIGNMENT;
    static constexpr std::uint32_t DescriptorMemorySize = DK_MEMBLOCK_ALIGNMENT;

    bool initializeTextureAtlas() noexcept;
    bool initializeFontAtlas() noexcept;
    bool allocateDescriptorMemory() noexcept;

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

    bool appendQuadDp(
        float x,
        float y,
        float width,
        float height,
        float u0,
        float v0,
        float u1,
        float v1,
        float red,
        float green,
        float blue,
        float alpha
    ) noexcept;

    DkDevice device_ = nullptr;
    DkShader vertexShader_{};
    DkShader imageFragmentShader_{};

    std::unique_ptr<Vertex[]> staging_;
    std::array<DkMemBlock, SwapchainBufferCount> vertexMemory_{};
    std::array<Vertex*, SwapchainBufferCount> gpuVertices_{};

    DkImageLayout textureLayout_{};
    DkImage textureImage_{};
    DkMemBlock textureMemory_ = nullptr;
    std::uint8_t* atlasCpu_ = nullptr;

    DkMemBlock imageDescriptorMemory_ = nullptr;
    DkMemBlock samplerDescriptorMemory_ = nullptr;
    DkImageDescriptor* imageDescriptor_ = nullptr;
    DkSamplerDescriptor* samplerDescriptor_ = nullptr;

    std::uint32_t atlasWriteX_ = 0;
    std::uint32_t atlasWriteY_ = 64;
    std::uint32_t atlasRowHeight_ = 0;

    std::uint32_t vertexCount_ = 0;
    ui::DisplayViewport viewport_{};
};

} // namespace metrolist
