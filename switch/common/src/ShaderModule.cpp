#include <metrolist/ShaderModule.hpp>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <vector>

namespace metrolist {
namespace {

constexpr std::uint32_t DkshMagic = 0x48534B44U;

struct DkshHeader {
    std::uint32_t magic;
    std::uint32_t headerSize;
    std::uint32_t controlSize;
    std::uint32_t codeSize;
    std::uint32_t programsOffset;
    std::uint32_t programCount;
};

static_assert(sizeof(DkshHeader) == 24, "Unexpected DKSH header layout");

bool alignMemBlockSize(std::uint64_t requested, std::uint32_t& output) noexcept {
    const std::uint64_t alignment = DK_MEMBLOCK_ALIGNMENT;
    const std::uint64_t aligned = (requested + alignment - 1U) & ~(alignment - 1U);
    if (aligned > std::numeric_limits<std::uint32_t>::max()) {
        return false;
    }
    output = static_cast<std::uint32_t>(aligned);
    return true;
}

} // namespace

bool loadShaderModule(
    DkDevice device,
    const char* romfsPath,
    DkStage expectedStage,
    ShaderModule& output
) noexcept {
    unloadShaderModule(output);

    if (device == nullptr || romfsPath == nullptr) {
        return false;
    }

    try {
        std::ifstream file(romfsPath, std::ios::binary | std::ios::ate);
        if (!file) {
            std::fprintf(stderr, "[Metrolist NX] Cannot open shader: %s\n", romfsPath);
            return false;
        }

        const std::streamoff fileLength = file.tellg();
        if (fileLength < static_cast<std::streamoff>(sizeof(DkshHeader)) ||
            static_cast<std::uint64_t>(fileLength) > std::numeric_limits<std::uint32_t>::max()) {
            std::fprintf(stderr, "[Metrolist NX] Invalid DKSH file length: %s\n", romfsPath);
            return false;
        }

        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(fileLength));
        file.seekg(0, std::ios::beg);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), fileLength)) {
            std::fprintf(stderr, "[Metrolist NX] Failed to read shader: %s\n", romfsPath);
            return false;
        }

        DkshHeader header{};
        std::memcpy(&header, bytes.data(), sizeof(header));

        if (header.magic != DkshMagic ||
            header.headerSize < sizeof(DkshHeader) ||
            header.headerSize > header.controlSize ||
            header.controlSize == 0 ||
            header.codeSize == 0 ||
            header.programCount == 0 ||
            (header.controlSize % DK_SHADER_CODE_ALIGNMENT) != 0 ||
            (header.codeSize % DK_SHADER_CODE_ALIGNMENT) != 0) {
            std::fprintf(stderr, "[Metrolist NX] Invalid DKSH header: %s\n", romfsPath);
            return false;
        }

        const std::uint64_t payloadSize =
            static_cast<std::uint64_t>(header.controlSize) + header.codeSize;

        if (payloadSize > bytes.size()) {
            std::fprintf(stderr, "[Metrolist NX] Truncated DKSH payload: %s\n", romfsPath);
            return false;
        }

        std::uint32_t allocationSize = 0;
        const std::uint64_t requestedSize = payloadSize + DK_SHADER_CODE_UNUSABLE_SIZE;
        if (!alignMemBlockSize(requestedSize, allocationSize)) {
            std::fprintf(stderr, "[Metrolist NX] DKSH allocation too large: %s\n", romfsPath);
            return false;
        }

        DkMemBlockMaker memoryMaker{};
        dkMemBlockMakerDefaults(&memoryMaker, device, allocationSize);
        memoryMaker.flags =
            DkMemBlockFlags_CpuUncached |
            DkMemBlockFlags_GpuCached |
            DkMemBlockFlags_Code;

        output.codeMemory = dkMemBlockCreate(&memoryMaker);
        if (output.codeMemory == nullptr) {
            std::fprintf(stderr, "[Metrolist NX] Shader code allocation failed: %s\n", romfsPath);
            return false;
        }

        void* cpuAddress = dkMemBlockGetCpuAddr(output.codeMemory);
        if (cpuAddress == nullptr) {
            std::fprintf(stderr, "[Metrolist NX] Shader memory is not CPU-visible: %s\n", romfsPath);
            unloadShaderModule(output);
            return false;
        }

        // Store the complete DKSH control + code payload in a Code memory
        // block. DkShader reads the control header from offset zero and uses
        // controlSize to locate the native GPU code section.
        std::memcpy(cpuAddress, bytes.data(), static_cast<std::size_t>(payloadSize));

        DkShaderMaker shaderMaker{};
        dkShaderMakerDefaults(&shaderMaker, output.codeMemory, 0);
        dkShaderInitialize(&output.shader, &shaderMaker);

        if (!dkShaderIsValid(&output.shader) || dkShaderGetStage(&output.shader) != expectedStage) {
            std::fprintf(
                stderr,
                "[Metrolist NX] Shader stage mismatch or invalid module: %s\n",
                romfsPath
            );
            unloadShaderModule(output);
            return false;
        }

        std::fprintf(stderr, "[Metrolist NX] Loaded DKSH: %s\n", romfsPath);
        return true;
    } catch (...) {
        // The application is built with exceptions disabled on Horizon. This
        // catch is retained for host-side static analysis builds only.
        std::fprintf(stderr, "[Metrolist NX] Exception while loading shader: %s\n", romfsPath);
        unloadShaderModule(output);
        return false;
    }
}

void unloadShaderModule(ShaderModule& module) noexcept {
    if (module.codeMemory != nullptr) {
        dkMemBlockDestroy(module.codeMemory);
        module.codeMemory = nullptr;
    }
    module.shader = {};
}

} // namespace metrolist
