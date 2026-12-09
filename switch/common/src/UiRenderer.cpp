#include <metrolist/UiRenderer.hpp>

#include <cstdio>
#include <cstring>
#include <new>

namespace metrolist {
namespace {

constexpr float ClipMinimum = -1.0f;

} // namespace

UiRenderer::~UiRenderer() {
    shutdown();
}

bool UiRenderer::initialize(
    DkDevice device,
    const DkShader* vertexShader,
    const DkShader* solidFragmentShader
) noexcept {
    if (device == nullptr ||
        vertexShader == nullptr ||
        solidFragmentShader == nullptr ||
        !dkShaderIsValid(vertexShader) ||
        !dkShaderIsValid(solidFragmentShader) ||
        dkShaderGetStage(vertexShader) != DkStage_Vertex ||
        dkShaderGetStage(solidFragmentShader) != DkStage_Fragment) {
        return false;
    }

    if (device_ != nullptr) {
        return device_ == device;
    }

    device_ = device;
    vertexShader_ = *vertexShader;
    fragmentShader_ = *solidFragmentShader;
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
        if (gpuVertices_[slot] == nullptr) {
            std::fprintf(stderr, "[Metrolist NX] UI vertex-buffer slot %u is not CPU-visible.\n", slot);
            shutdown();
            return false;
        }
    }

    return true;
}

void UiRenderer::shutdown() noexcept {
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
    fragmentShader_ = {};
    vertexCount_ = 0;
    viewport_ = {};
}

void UiRenderer::beginFrame(const ui::DisplayViewport& viewport) noexcept {
    viewport_ = viewport;
    vertexCount_ = 0;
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
    staging_[vertexCount_++] = {
        x, y, u, v, red, green, blue, alpha
    };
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

    // Deko3D 0.5.x defaults to an upward clip-space Y axis. With
    // OriginUpperLeft, +1 maps to the first framebuffer row, so invert
    // logical top-left pixel coordinates here (top -> +1, bottom -> -1).
    appendVertex(clipLeft, clipTop, 0.0f, 0.0f, red, green, blue, alpha);
    appendVertex(clipRight, clipTop, 1.0f, 0.0f, red, green, blue, alpha);
    appendVertex(clipRight, clipBottom, 1.0f, 1.0f, red, green, blue, alpha);

    appendVertex(clipLeft, clipTop, 0.0f, 0.0f, red, green, blue, alpha);
    appendVertex(clipRight, clipBottom, 1.0f, 1.0f, red, green, blue, alpha);
    appendVertex(clipLeft, clipBottom, 0.0f, 1.0f, red, green, blue, alpha);

    return true;
}

bool UiRenderer::flush(DkCmdBuf commandBuffer, std::uint32_t imageSlot) noexcept {
    if (commandBuffer == nullptr ||
        !staging_ ||
        imageSlot >= SwapchainBufferCount ||
        vertexMemory_[imageSlot] == nullptr ||
        gpuVertices_[imageSlot] == nullptr) {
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
        &fragmentShader_,
    };
    dkCmdBufBindShaders(
        commandBuffer,
        DkStageFlag_Vertex | DkStageFlag_Fragment,
        shaders,
        2
    );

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
