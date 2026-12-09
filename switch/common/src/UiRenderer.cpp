#include <metrolist/UiRenderer.hpp>

#include <metrolist/Font8x8Basic.hpp>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>

namespace metrolist {
namespace {

constexpr float ClipMinimum = -1.0f;
constexpr std::uint32_t FontCellSize = 8;
constexpr std::uint32_t FontColumns = 16;
constexpr std::uint32_t FontFirstCharacter = 32;
constexpr std::uint32_t FontCharacterCount = 95;
constexpr std::uint32_t WhiteTexelX = UiRenderer::AtlasWidth - 1;
constexpr std::uint32_t WhiteTexelY = UiRenderer::AtlasHeight - 1;

bool alignToMemBlock(std::uint64_t value, std::uint32_t& result) noexcept {
    const std::uint64_t alignment = DK_MEMBLOCK_ALIGNMENT;
    const std::uint64_t aligned =
        (value + alignment - 1U) & ~(alignment - 1U);
    if (aligned > std::numeric_limits<std::uint32_t>::max()) {
        return false;
    }
    result = static_cast<std::uint32_t>(aligned);
    return true;
}

} // namespace

UiRenderer::~UiRenderer() {
    shutdown();
}

bool UiRenderer::allocateDescriptorMemory() noexcept {
    static_assert(sizeof(DkImageDescriptor) == 32, "Unexpected DkImageDescriptor size");
    static_assert(sizeof(DkSamplerDescriptor) == 32, "Unexpected DkSamplerDescriptor size");

    DkMemBlockMaker imageMaker{};
    dkMemBlockMakerDefaults(&imageMaker, device_, DescriptorMemorySize);
    imageMaker.flags = DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached;
    imageDescriptorMemory_ = dkMemBlockCreate(&imageMaker);
    if (imageDescriptorMemory_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] Image descriptor allocation failed.\n");
        return false;
    }

    DkMemBlockMaker samplerMaker{};
    dkMemBlockMakerDefaults(&samplerMaker, device_, DescriptorMemorySize);
    samplerMaker.flags = DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached;
    samplerDescriptorMemory_ = dkMemBlockCreate(&samplerMaker);
    if (samplerDescriptorMemory_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] Sampler descriptor allocation failed.\n");
        return false;
    }

    imageDescriptor_ = static_cast<DkImageDescriptor*>(
        dkMemBlockGetCpuAddr(imageDescriptorMemory_)
    );
    samplerDescriptor_ = static_cast<DkSamplerDescriptor*>(
        dkMemBlockGetCpuAddr(samplerDescriptorMemory_)
    );
    if (imageDescriptor_ == nullptr || samplerDescriptor_ == nullptr ||
        dkMemBlockGetGpuAddr(imageDescriptorMemory_) == DK_GPU_ADDR_INVALID ||
        dkMemBlockGetGpuAddr(samplerDescriptorMemory_) == DK_GPU_ADDR_INVALID) {
        std::fprintf(stderr, "[Metrolist NX] Descriptor memory is not GPU-visible.\n");
        return false;
    }

    DkImageView view{};
    dkImageViewDefaults(&view, &textureImage_);
    dkImageDescriptorInitialize(imageDescriptor_, &view, false, false);

    DkSampler sampler{};
    dkSamplerDefaults(&sampler);
    sampler.minFilter = DkFilter_Linear;
    sampler.magFilter = DkFilter_Linear;
    sampler.mipFilter = DkMipFilter_None;
    sampler.wrapMode[0] = DkWrapMode_ClampToEdge;
    sampler.wrapMode[1] = DkWrapMode_ClampToEdge;
    sampler.wrapMode[2] = DkWrapMode_ClampToEdge;
    dkSamplerDescriptorInitialize(samplerDescriptor_, &sampler);

    return true;
}

bool UiRenderer::initializeTextureAtlas() noexcept {
    DkImageLayoutMaker layoutMaker{};
    dkImageLayoutMakerDefaults(&layoutMaker, device_);
    layoutMaker.flags = DkImageFlags_PitchLinear;
    layoutMaker.format = DkImageFormat_RGBA8_Unorm;
    layoutMaker.dimensions[0] = AtlasWidth;
    layoutMaker.dimensions[1] = AtlasHeight;
    layoutMaker.dimensions[2] = 1;
    layoutMaker.pitchStride = AtlasPitch;
    dkImageLayoutInitialize(&textureLayout_, &layoutMaker);

    std::uint32_t allocationSize = 0;
    if (!alignToMemBlock(dkImageLayoutGetSize(&textureLayout_), allocationSize)) {
        std::fprintf(stderr, "[Metrolist NX] UI texture atlas is too large.\n");
        return false;
    }

    DkMemBlockMaker textureMaker{};
    dkMemBlockMakerDefaults(&textureMaker, device_, allocationSize);
    textureMaker.flags =
        DkMemBlockFlags_CpuUncached |
        DkMemBlockFlags_GpuCached |
        DkMemBlockFlags_Image;
    textureMemory_ = dkMemBlockCreate(&textureMaker);
    if (textureMemory_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] UI texture atlas allocation failed.\n");
        return false;
    }

    atlasCpu_ = static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(textureMemory_));
    if (atlasCpu_ == nullptr || dkMemBlockGetGpuAddr(textureMemory_) == DK_GPU_ADDR_INVALID) {
        std::fprintf(stderr, "[Metrolist NX] UI texture atlas is not CPU/GPU visible.\n");
        return false;
    }

    std::memset(atlasCpu_, 0, allocationSize);
    dkImageInitialize(&textureImage_, &textureLayout_, textureMemory_, 0);

    // Reserve the bottom-right texel as opaque white. Solid-color quads
    // sample this one texel and multiply it by their per-vertex color.
    std::uint8_t* white = atlasCpu_ +
        static_cast<std::size_t>(WhiteTexelY) * AtlasPitch +
        static_cast<std::size_t>(WhiteTexelX) * 4U;
    white[0] = 255;
    white[1] = 255;
    white[2] = 255;
    white[3] = 255;

    if (!initializeFontAtlas()) {
        return false;
    }

    return allocateDescriptorMemory();
}

bool UiRenderer::initializeFontAtlas() noexcept {
    for (std::uint32_t glyph = 0; glyph < FontCharacterCount; ++glyph) {
        const std::uint32_t cellX = (glyph % FontColumns) * FontCellSize;
        const std::uint32_t cellY = (glyph / FontColumns) * FontCellSize;
        const std::uint8_t* bitmap = Font8x8Basic[glyph];

        for (std::uint32_t row = 0; row < FontCellSize; ++row) {
            for (std::uint32_t column = 0; column < FontCellSize; ++column) {
                const bool set = (bitmap[row] & (1U << column)) != 0;
                std::uint8_t* pixel = atlasCpu_ +
                    static_cast<std::size_t>(cellY + row) * AtlasPitch +
                    static_cast<std::size_t>(cellX + column) * 4U;
                pixel[0] = 255;
                pixel[1] = 255;
                pixel[2] = 255;
                pixel[3] = set ? 255 : 0;
            }
        }
    }
    return true;
}

bool UiRenderer::initialize(
    DkDevice device,
    const DkShader* vertexShader,
    const DkShader* imageFragmentShader
) noexcept {
    if (device == nullptr ||
        vertexShader == nullptr ||
        imageFragmentShader == nullptr ||
        !dkShaderIsValid(vertexShader) ||
        !dkShaderIsValid(imageFragmentShader) ||
        dkShaderGetStage(vertexShader) != DkStage_Vertex ||
        dkShaderGetStage(imageFragmentShader) != DkStage_Fragment) {
        return false;
    }

    if (device_ != nullptr) {
        return device_ == device;
    }

    device_ = device;
    vertexShader_ = *vertexShader;
    imageFragmentShader_ = *imageFragmentShader;

    staging_.reset(new (std::nothrow) Vertex[MaxVertices]);
    if (!staging_) {
        std::fprintf(stderr, "[Metrolist NX] UI CPU staging allocation failed.\n");
        shutdown();
        return false;
    }

    for (std::uint32_t slot = 0; slot < SwapchainBufferCount; ++slot) {
        DkMemBlockMaker memoryMaker{};
        dkMemBlockMakerDefaults(&memoryMaker, device_, VertexMemorySize);
        memoryMaker.flags =
            DkMemBlockFlags_CpuUncached |
            DkMemBlockFlags_GpuCached;

        vertexMemory_[slot] = dkMemBlockCreate(&memoryMaker);
        if (vertexMemory_[slot] == nullptr) {
            std::fprintf(stderr, "[Metrolist NX] UI vertex-buffer allocation failed for slot %u.\n", slot);
            shutdown();
            return false;
        }

        gpuVertices_[slot] = static_cast<Vertex*>(dkMemBlockGetCpuAddr(vertexMemory_[slot]));
        if (gpuVertices_[slot] == nullptr ||
            dkMemBlockGetGpuAddr(vertexMemory_[slot]) == DK_GPU_ADDR_INVALID) {
            std::fprintf(stderr, "[Metrolist NX] UI vertex-buffer slot %u is not GPU-visible.\n", slot);
            shutdown();
            return false;
        }
    }

    if (!initializeTextureAtlas()) {
        shutdown();
        return false;
    }

    return true;
}

void UiRenderer::shutdown() noexcept {
    if (imageDescriptorMemory_ != nullptr) {
        dkMemBlockDestroy(imageDescriptorMemory_);
        imageDescriptorMemory_ = nullptr;
    }
    if (samplerDescriptorMemory_ != nullptr) {
        dkMemBlockDestroy(samplerDescriptorMemory_);
        samplerDescriptorMemory_ = nullptr;
    }
    imageDescriptor_ = nullptr;
    samplerDescriptor_ = nullptr;

    if (textureMemory_ != nullptr) {
        dkMemBlockDestroy(textureMemory_);
        textureMemory_ = nullptr;
    }
    atlasCpu_ = nullptr;
    textureImage_ = {};
    textureLayout_ = {};

    for (std::uint32_t slot = 0; slot < SwapchainBufferCount; ++slot) {
        if (vertexMemory_[slot] != nullptr) {
            dkMemBlockDestroy(vertexMemory_[slot]);
            vertexMemory_[slot] = nullptr;
        }
        gpuVertices_[slot] = nullptr;
    }

    staging_.reset();
    device_ = nullptr;
    vertexShader_ = {};
    imageFragmentShader_ = {};
    atlasWriteX_ = 0;
    atlasWriteY_ = 64;
    atlasRowHeight_ = 0;
    vertexCount_ = 0;
    viewport_ = {};
}

void UiRenderer::beginFrame(const ui::DisplayViewport& viewport) noexcept {
    viewport_ = viewport;
    vertexCount_ = 0;
}

bool UiRenderer::registerImage(
    const std::uint8_t* rgbaPixels,
    std::uint32_t width,
    std::uint32_t height,
    UiTextureRegion& output
) noexcept {
    output = {};
    if (atlasCpu_ == nullptr || rgbaPixels == nullptr ||
        width == 0 || height == 0 ||
        width >= AtlasWidth || height >= AtlasHeight - 64U) {
        return false;
    }

    if (atlasWriteX_ + width > AtlasWidth) {
        atlasWriteX_ = 0;
        atlasWriteY_ += atlasRowHeight_ + 2U;
        atlasRowHeight_ = 0;
    }
    if (atlasWriteY_ + height >= AtlasHeight - 1U) {
        return false;
    }

    const std::size_t sourcePitch = static_cast<std::size_t>(width) * 4U;
    for (std::uint32_t row = 0; row < height; ++row) {
        std::uint8_t* destination = atlasCpu_ +
            static_cast<std::size_t>(atlasWriteY_ + row) * AtlasPitch +
            static_cast<std::size_t>(atlasWriteX_) * 4U;
        const std::uint8_t* source = rgbaPixels + static_cast<std::size_t>(row) * sourcePitch;
        std::memcpy(destination, source, sourcePitch);
    }

    output.u0 = (static_cast<float>(atlasWriteX_) + 0.5f) / static_cast<float>(AtlasWidth);
    output.v0 = (static_cast<float>(atlasWriteY_) + 0.5f) / static_cast<float>(AtlasHeight);
    output.u1 = (static_cast<float>(atlasWriteX_ + width) - 0.5f) / static_cast<float>(AtlasWidth);
    output.v1 = (static_cast<float>(atlasWriteY_ + height) - 0.5f) / static_cast<float>(AtlasHeight);
    output.width = width;
    output.height = height;
    output.valid = true;

    atlasWriteX_ += width + 2U;
    atlasRowHeight_ = std::max(atlasRowHeight_, height);
    return true;
}

void UiRenderer::appendVertex(
    float x,
    float y,
    float u,
    float v,
    float red,
    float green,
    float blue,
    float alpha
) noexcept {
    staging_[vertexCount_++] = {x, y, u, v, red, green, blue, alpha};
}

bool UiRenderer::appendQuadDp(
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
) noexcept {
    if (!staging_ ||
        viewport_.scale <= 0.0f ||
        viewport_.pixelWidth == 0 ||
        viewport_.pixelHeight == 0 ||
        viewport_.logicalWidthDp <= 0.0f ||
        viewport_.logicalHeightDp <= 0.0f ||
        width <= 0.0f ||
        height <= 0.0f ||
        vertexCount_ > MaxVertices - VertexCountPerQuad) {
        return false;
    }

    const float leftPx = viewport_.offsetX + x * viewport_.scale;
    const float topPx = viewport_.offsetY + y * viewport_.scale;
    const float rightPx = viewport_.offsetX + (x + width) * viewport_.scale;
    const float bottomPx = viewport_.offsetY + (y + height) * viewport_.scale;

    const float pixelWidth = static_cast<float>(viewport_.pixelWidth);
    const float pixelHeight = static_cast<float>(viewport_.pixelHeight);

    const float clipLeft = (leftPx / pixelWidth) * 2.0f + ClipMinimum;
    const float clipTop = 1.0f - (topPx / pixelHeight) * 2.0f;
    const float clipRight = (rightPx / pixelWidth) * 2.0f + ClipMinimum;
    const float clipBottom = 1.0f - (bottomPx / pixelHeight) * 2.0f;

    appendVertex(clipLeft, clipTop, u0, v0, red, green, blue, alpha);
    appendVertex(clipRight, clipTop, u1, v0, red, green, blue, alpha);
    appendVertex(clipRight, clipBottom, u1, v1, red, green, blue, alpha);

    appendVertex(clipLeft, clipTop, u0, v0, red, green, blue, alpha);
    appendVertex(clipRight, clipBottom, u1, v1, red, green, blue, alpha);
    appendVertex(clipLeft, clipBottom, u0, v1, red, green, blue, alpha);
    return true;
}

bool UiRenderer::drawImageDp(
    const UiTextureRegion& image,
    float x,
    float y,
    float width,
    float height,
    float red,
    float green,
    float blue,
    float alpha
) noexcept {
    if (!image.valid) {
        return false;
    }
    return appendQuadDp(
        x, y, width, height,
        image.u0, image.v0, image.u1, image.v1,
        red, green, blue, alpha
    );
}

bool UiRenderer::drawSolidRectDp(
    float x,
    float y,
    float width,
    float height,
    float red,
    float green,
    float blue,
    float alpha
) noexcept {
    const float u = (static_cast<float>(WhiteTexelX) + 0.5f) / static_cast<float>(AtlasWidth);
    const float v = (static_cast<float>(WhiteTexelY) + 0.5f) / static_cast<float>(AtlasHeight);
    return appendQuadDp(x, y, width, height, u, v, u, v, red, green, blue, alpha);
}

bool UiRenderer::drawTextDp(
    float x,
    float y,
    float pixelScale,
    const char* text,
    float red,
    float green,
    float blue,
    float alpha
) noexcept {
    if (text == nullptr || pixelScale <= 0.0f) {
        return false;
    }

    const float originX = x;
    const float advance = static_cast<float>(FontCellSize) * pixelScale;
    const float lineHeight = advance + pixelScale * 2.0f;
    bool complete = true;

    for (const unsigned char* cursor = reinterpret_cast<const unsigned char*>(text);
         *cursor != 0; ++cursor) {
        if (*cursor == '\n') {
            x = originX;
            y += lineHeight;
            continue;
        }
        if (*cursor == '\r') {
            continue;
        }

        std::uint32_t character = *cursor;
        if (character < FontFirstCharacter || character >= FontFirstCharacter + FontCharacterCount) {
            character = static_cast<std::uint32_t>('?');
        }
        const std::uint32_t glyph = character - FontFirstCharacter;
        const std::uint32_t cellX = (glyph % FontColumns) * FontCellSize;
        const std::uint32_t cellY = (glyph / FontColumns) * FontCellSize;

        if (character != static_cast<std::uint32_t>(' ')) {
            const float u0 = (static_cast<float>(cellX) + 0.5f) / static_cast<float>(AtlasWidth);
            const float v0 = (static_cast<float>(cellY) + 0.5f) / static_cast<float>(AtlasHeight);
            const float u1 = (static_cast<float>(cellX + FontCellSize) - 0.5f) / static_cast<float>(AtlasWidth);
            const float v1 = (static_cast<float>(cellY + FontCellSize) - 0.5f) / static_cast<float>(AtlasHeight);
            if (!appendQuadDp(
                x, y, advance, advance,
                u0, v0, u1, v1,
                red, green, blue, alpha
            )) {
                complete = false;
                break;
            }
        }
        x += advance;
    }
    return complete;
}

float UiRenderer::measureTextDp(const char* text, float pixelScale) const noexcept {
    if (text == nullptr || pixelScale <= 0.0f) {
        return 0.0f;
    }
    const float advance = static_cast<float>(FontCellSize) * pixelScale;
    float current = 0.0f;
    float maximum = 0.0f;
    for (const unsigned char* cursor = reinterpret_cast<const unsigned char*>(text);
         *cursor != 0; ++cursor) {
        if (*cursor == '\n') {
            maximum = std::max(maximum, current);
            current = 0.0f;
        } else if (*cursor != '\r') {
            current += advance;
        }
    }
    return std::max(maximum, current);
}

bool UiRenderer::flush(DkCmdBuf commandBuffer, std::uint32_t imageSlot) noexcept {
    if (commandBuffer == nullptr ||
        !staging_ ||
        imageSlot >= SwapchainBufferCount ||
        vertexMemory_[imageSlot] == nullptr ||
        gpuVertices_[imageSlot] == nullptr ||
        textureMemory_ == nullptr ||
        imageDescriptorMemory_ == nullptr ||
        samplerDescriptorMemory_ == nullptr) {
        return false;
    }

    if (vertexCount_ == 0) {
        return true;
    }

    if (viewport_.pixelWidth == 0 || viewport_.pixelHeight == 0) {
        return false;
    }

    const std::uint32_t vertexBytes = vertexCount_ * sizeof(Vertex);
    std::memcpy(gpuVertices_[imageSlot], staging_.get(), vertexBytes);

    const DkShader* shaders[] = {
        &vertexShader_,
        &imageFragmentShader_,
    };
    dkCmdBufBindShaders(
        commandBuffer,
        DkStageFlag_Vertex | DkStageFlag_Fragment,
        shaders,
        2
    );

    dkCmdBufBarrier(
        commandBuffer,
        DkBarrier_Fragments,
        DkInvalidateFlags_Image | DkInvalidateFlags_Descriptors
    );
    dkCmdBufBindImageDescriptorSet(
        commandBuffer,
        dkMemBlockGetGpuAddr(imageDescriptorMemory_),
        1
    );
    dkCmdBufBindSamplerDescriptorSet(
        commandBuffer,
        dkMemBlockGetGpuAddr(samplerDescriptorMemory_),
        1
    );
    const DkResHandle texture = dkMakeTextureHandle(0, 0);
    dkCmdBufBindTexture(commandBuffer, DkStage_Fragment, 0, texture);

    DkRasterizerState rasterizer{};
    dkRasterizerStateDefaults(&rasterizer);
    rasterizer.cullMode = DkFace_None;
    dkCmdBufBindRasterizerState(commandBuffer, &rasterizer);

    DkMultisampleState multisample{};
    dkMultisampleStateDefaults(&multisample);
    dkCmdBufBindMultisampleState(commandBuffer, &multisample);

    DkDepthStencilState depthStencil{};
    dkDepthStencilStateDefaults(&depthStencil);
    depthStencil.depthTestEnable = false;
    depthStencil.depthWriteEnable = false;
    dkCmdBufBindDepthStencilState(commandBuffer, &depthStencil);

    DkColorState colorState{};
    dkColorStateDefaults(&colorState);
    dkColorStateSetBlendEnable(&colorState, 0, true);
    dkCmdBufBindColorState(commandBuffer, &colorState);

    DkColorWriteState colorWrite{};
    dkColorWriteStateDefaults(&colorWrite);
    dkCmdBufBindColorWriteState(commandBuffer, &colorWrite);

    DkBlendState blend{};
    dkBlendStateDefaults(&blend);
    dkBlendStateSetFactors(
        &blend,
        DkBlendFactor_SrcAlpha,
        DkBlendFactor_InvSrcAlpha,
        DkBlendFactor_One,
        DkBlendFactor_InvSrcAlpha
    );
    dkCmdBufBindBlendStates(commandBuffer, 0, &blend, 1);

    DkVtxAttribState attributes[3]{};
    attributes[0].bufferId = 0;
    attributes[0].offset = 0;
    attributes[0].size = DkVtxAttribSize_2x32;
    attributes[0].type = DkVtxAttribType_Float;

    attributes[1].bufferId = 0;
    attributes[1].offset = 8;
    attributes[1].size = DkVtxAttribSize_2x32;
    attributes[1].type = DkVtxAttribType_Float;

    attributes[2].bufferId = 0;
    attributes[2].offset = 16;
    attributes[2].size = DkVtxAttribSize_4x32;
    attributes[2].type = DkVtxAttribType_Float;
    dkCmdBufBindVtxAttribState(commandBuffer, attributes, 3);

    DkVtxBufferState vertexBufferState{};
    vertexBufferState.stride = sizeof(Vertex);
    vertexBufferState.divisor = 0;
    dkCmdBufBindVtxBufferState(commandBuffer, &vertexBufferState, 1);

    DkBufExtents vertexBuffer{};
    vertexBuffer.addr = dkMemBlockGetGpuAddr(vertexMemory_[imageSlot]);
    vertexBuffer.size = vertexBytes;
    dkCmdBufBindVtxBuffers(commandBuffer, 0, &vertexBuffer, 1);

    DkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(viewport_.pixelWidth);
    viewport.height = static_cast<float>(viewport_.pixelHeight);
    viewport.near = 0.0f;
    viewport.far = 1.0f;
    dkCmdBufSetViewports(commandBuffer, 0, &viewport, 1);

    DkScissor scissor{};
    scissor.x = 0;
    scissor.y = 0;
    scissor.width = viewport_.pixelWidth;
    scissor.height = viewport_.pixelHeight;
    dkCmdBufSetScissors(commandBuffer, 0, &scissor, 1);

    dkCmdBufDraw(
        commandBuffer,
        DkPrimitive_Triangles,
        vertexCount_,
        1,
        0,
        0
    );

    return true;
}

} // namespace metrolist
