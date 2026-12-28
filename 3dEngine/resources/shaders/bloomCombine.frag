#version 460
#extension GL_ARB_separate_shader_objects : enable

#include "_samplingFunctions.frag"

layout(constant_id = 0) const uint QUALITY_TEXTURE_FETCH = 0;
layout(constant_id = 1) const float SAMPLE_SCALE = 1.0;

layout(std140, set = 0, binding = 0) uniform Tex {
    vec2 texelSize;
} tex;
layout(binding = 1) uniform sampler2D lastBloomStepTexture;
layout(binding = 2) uniform sampler2D inputHdrTexture;

layout(location = 0) in vec2 texCoordinates;

layout(location = 0) out vec4 fragColor;

vec3 toneMapping(vec3 hdrColor) {
    //Khronos PBR Neutral tone mapping: https://github.com/KhronosGroup/ToneMapping/tree/main/PBR_Neutral
    const float START_COMPRESSION = 0.8 - 0.04;
    const float DESATURATION = 0.15;

    vec3 color = max(hdrColor, vec3(0.0, 0.0, 0.0));
    float minChannel = min(min(color.r, color.g), color.b);
    float offset = (minChannel < 0.08) ? minChannel - 6.25 * minChannel * minChannel : 0.04;
    color -= offset;

    float peak = max(max(color.r, color.g), color.b);
    if (peak < START_COMPRESSION) {
        return color;
    }

    const float COMPRESSION_RANGE = 1.0 - START_COMPRESSION;
    float newPeak = 1.0 - COMPRESSION_RANGE * COMPRESSION_RANGE / (peak + COMPRESSION_RANGE - START_COMPRESSION);
    color *= newPeak / peak;

    float whiteFactor = 1.0 - 1.0 / (DESATURATION * (peak - newPeak) + 1.0); //very bright colors tend to white
    return mix(color, vec3(newPeak), whiteFactor);
}

void main() {
    vec3 bloomValue;
    if (QUALITY_TEXTURE_FETCH == 0) {
        bloomValue = upSample9Fetch(lastBloomStepTexture, texCoordinates, tex.texelSize, SAMPLE_SCALE);
    } else if (QUALITY_TEXTURE_FETCH == 1) {
        bloomValue = upSample4Fetch(lastBloomStepTexture, texCoordinates, tex.texelSize, SAMPLE_SCALE);
    } else if (QUALITY_TEXTURE_FETCH == 2) {
        bloomValue = texture(lastBloomStepTexture, texCoordinates).rgb;
    }
    vec3 hdrColor = texture(inputHdrTexture, texCoordinates).rgb;

    vec3 ldrColor = toneMapping(hdrColor + bloomValue);
    fragColor = vec4(ldrColor, 1.0);
}
