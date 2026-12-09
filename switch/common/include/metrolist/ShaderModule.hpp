#pragma once

#include <metrolist/gpu_api.hpp>

namespace metrolist {

struct ShaderModule {
    DkShader shader{};
    DkMemBlock codeMemory = nullptr;

    bool isLoaded() const noexcept {
        return codeMemory != nullptr && dkShaderIsValid(&shader);
    }
};

bool loadShaderModule(
    DkDevice device,
    const char* romfsPath,
    DkStage expectedStage,
    ShaderModule& output
) noexcept;

void unloadShaderModule(ShaderModule& module) noexcept;

} // namespace metrolist
