#include <metrolist/UiRenderer.hpp>

#include <cstdio>

namespace metrolist {
namespace {

constexpr float ClipMinimum = -1.0f;
constexpr float ClipMaximum = 1.0f;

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

    if (vertexMemory_ != nullptr) {
        return true;
    }

    device_ = device;
    vertexShader_ = vertexShader;
    fragmentShader_ = solidFragmentShader;

    DkMemBlockMaker memoryMaker{};
    dkMemBlockMakerDefaults(&memoryMaker, device_, VertexMemorySize);
    memoryMaker.flags =
        DkMemBlockFlags_CpuUncached |
        DkMemBlockFlags_GpuCached;

    vertexMemory_ = dkMemBlockCreate(&memoryMaker);
    if (vertexMemory_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] UI vertex-buffer allocation failed.\n");
        shutdown();
        return false;
    }

    vertices_ = static_cast<Vertex*>(dkMemBlockGetCpuAddr(vertexMemory_));
    if (vertices_ == nullptr) {
        std::fprintf(stderr, "[Metrolist NX] UI vertex-buffer is not CPU-visible.\n");
        shutdown();
        return false;
    }

    return true;
}

void UiRenderer::shutdown() noexcept {
    if (vertexMemory_ != nullptr) {
        dkMemBlockDestroy(vertexMemory_);
        vertexMemory_ = nullptr;
    }

    vertices_ = nullptr;
    vertexShader_ = nullptr;
    fragmentShader_ = nullptr;
    device_ = nullptr;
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
    vertices_[vertexCount_++] = {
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
    if (vertices_ == nullptr ||
        viewport_.scale <= 0.0f ||
        viewport_.logicalWidthDp <= 0.0f ||
        viewport_.logicalHeightDp <= 0.0f ||
        width <= 0.0f ||
        height <= 0.0f ||
        vertexCount_ > (MaxQuads - 1U) * VertexCountPerQuad) {
        return false;
    }

    const float leftPx = viewport_.offsetX + x * viewport_.scale;
    const float topPx = viewport_.offsetY + y * viewport_.scale;
    const float rightPx = viewport_.offsetX + (x + width) * viewport_.scale;
    const float bottomPx = viewport_.offsetY + (y + height) * viewport_.scale;

    const float clipLeft =
        (leftPx / static_cast<float>(viewport_.pixelWidth)) * 2.0f + ClipMinimum;
    const float clipTop =
        (topPx / static_cast<float>(viewport_.pixelHeight)) * 2.0f + ClipMinimum;
    const float clipRight =
        (rightPx / static_cast<float>(viewport_.pixelWidth)) * 2.0f + ClipMinimum;
    const float clipBottom =
        (bottomPx / static_cast<float>(viewport_.pixelHeight)) * 2.0f + ClipMinimum;

    // DkDeviceFlags_YAxisPointsDown is enabled, so logical top maps to -1
    // and logical bottom maps to +1 in clip space.
    appendVertex(clipLeft, clipTop, 0.0f, 0.0f, red, green, blue, alpha);
    appendVertex(clipRight, clipTop, 1.0f, 0.0f, red, green, blue, alpha);
    appendVertex(clipRight, clipBottom, 1.0f, 1.0f, red, green, blue, alpha);

    appendVertex(clipLeft, clipTop, 0.0f, 0.0f, red, green, blue, alpha);
    appendVertex(clipRight, clipBottom, 1.0f, 1.0f, red, green, blue, alpha);
    appendVertex(clipLeft, clipBottom, 0.0f, 1.0f, red, green, blue, alpha);

    return true;
}

bool UiRenderer::flush(DkCmdBuf commandBuffer) noexcept {
    if (commandBuffer == nullptr || vertices_ == nullptr ||
        vertexShader_ == nullptr || fragmentShader_ == nullptr) {
        return false;
    }

    if (vertexCount_ == 0) {
        return true;
    }

    if (viewport_.pixelWidth == 0 || viewport_.pixelHeight == 0) {
        return false;
    }

    const DkShader* shaders[] = {
        vertexShader_,
        fragmentShader_,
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
    vertexBuffer.addr = dkMemBlockGetGpuAddr(vertexMemory_);
    vertexBuffer.size = vertexCount_ * sizeof(Vertex);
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
