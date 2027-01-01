#version 460
#extension GL_ARB_separate_shader_objects : enable

#include "_blurFunctions.frag"

layout(constant_id = 0) const uint IS_VERTICAL_BLUR = 1;
layout(constant_id = 1) const uint BLUR_RADIUS = 1;
layout(constant_id = 2) const float MAX_BLUR_DISTANCE = 10.0;
layout(constant_id = 3) const float CAMERA_NEAR_PLANE = 0.01;
layout(constant_id = 4) const float CAMERA_FAR_PLANE = 100.0;

layout(binding = 0) uniform sampler2D tex;
layout(binding = 1) uniform sampler2D depthTex;

layout(location = 0) in vec2 texCoordinates; //not used: texels are directly fetched

layout(location = 0) out float fragColor;

float computeBlurWeightedValue(ivec2 texel, ivec2 texelOffset, ivec2 texSize, float i, BlurSurface surface, inout float totalWeight) {
    ivec2 sampleTexel = clamp(texel + texelOffset, ivec2(0), texSize - 1);
    float weight = gaussian(i, float(BLUR_RADIUS)) * computeBlurDepthWeight(depthTex, surface, sampleTexel, texSize, CAMERA_NEAR_PLANE, CAMERA_FAR_PLANE);

    totalWeight += weight;
    return texelFetch(tex, sampleTexel, 0).r * weight;
}

void main() {
    ivec2 texel = ivec2(gl_FragCoord.xy);
    ivec2 texSize = textureSize(tex, 0);
    ivec2 blurDirection = ivec2(1 - int(IS_VERTICAL_BLUR), int(IS_VERTICAL_BLUR)); //Note: do not use ternary condition because it crashs on AMD Windows driver !

    BlurSurface surface = computeBlurSurface(depthTex, texel, texSize, blurDirection, CAMERA_NEAR_PLANE, CAMERA_FAR_PLANE);
    float blurRadius = mix(0.0, BLUR_RADIUS, max(0.0, 1.0 - (surface.linearDepth / MAX_BLUR_DISTANCE)));
    int blurRadiusInt = int(ceil(blurRadius));

    float totalWeight = gaussian(0.0, float(BLUR_RADIUS));
    fragColor = texelFetch(tex, texel, 0).r * totalWeight;
    for (int i = 1; i <= blurRadiusInt; ++i) {
        ivec2 texelOffset = i * blurDirection;
        fragColor += computeBlurWeightedValue(texel, texelOffset, texSize, float(i), surface, totalWeight);
        fragColor += computeBlurWeightedValue(texel, -texelOffset, texSize, float(i), surface, totalWeight);
    }
    fragColor /= totalWeight;
}
