#include "_transformFunctions.frag"

const float BLUR_DEPTH_TOLERANCE = 0.05; //in units
const float BLUR_DEPTH_TOLERANCE_DISTANCE_FACTOR = 0.005; //additional tolerance in units for each unit of distance

//Surface visible at the center of a blurred texel
struct BlurSurface {
    ivec2 depthTexel;
    float depth;
    float depthSlope; //depth variation by depth texel on the blur direction
    float linearDepth;
};

float gaussian(float x, float sigma) {
    const float sqrt2pi = 2.50662827463;
    return exp(-0.5 * (x * x) / (sigma * sigma)) / (sqrt2pi * sigma);
}

ivec2 toDepthTexel(ivec2 texel, ivec2 texSize, ivec2 depthTexSize) {
    return ((2 * clamp(texel, ivec2(0), texSize - 1) + 1) * depthTexSize) / (2 * texSize);
}

float toLinearDepth(float depth, float nearPlane, float farPlane) {
    return linearizeDepth(depth, nearPlane, farPlane) * farPlane;
}

BlurSurface computeBlurSurface(sampler2D depthTex, ivec2 texel, ivec2 texSize, ivec2 blurDirection, float nearPlane, float farPlane) {
    ivec2 depthTexSize = textureSize(depthTex, 0);
    ivec2 centerTexel = toDepthTexel(texel, texSize, depthTexSize);
    ivec2 previousTexel = toDepthTexel(texel - blurDirection, texSize, depthTexSize);
    ivec2 nextTexel = toDepthTexel(texel + blurDirection, texSize, depthTexSize);
    int previousDistance = (centerTexel.x - previousTexel.x) + (centerTexel.y - previousTexel.y);
    int nextDistance = (nextTexel.x - centerTexel.x) + (nextTexel.y - centerTexel.y);

    //non-linear depth is used because it varies linearly in screen space on a plane
    float centerDepth = texelFetch(depthTex, centerTexel, 0).r;
    float previousSlope = (centerDepth - texelFetch(depthTex, previousTexel, 0).r) / float(max(previousDistance, 1));
    float nextSlope = (texelFetch(depthTex, nextTexel, 0).r - centerDepth) / float(max(nextDistance, 1));

    float depthSlope;
    if (previousDistance == 0) { //texture border
        depthSlope = nextSlope;
    } else if (nextDistance == 0) { //texture border
        depthSlope = previousSlope;
    } else { //use smallest slope: the other one could cross the edge of an object
        depthSlope = abs(previousSlope) < abs(nextSlope) ? previousSlope : nextSlope;
    }

    return BlurSurface(centerTexel, centerDepth, depthSlope, toLinearDepth(centerDepth, nearPlane, farPlane));
}

//Return a weight between 0.0 (sample is not on the blurred surface) and 1.0 (sample is on the blurred surface)
float computeBlurDepthWeight(sampler2D depthTex, BlurSurface surface, ivec2 sampleTexel, ivec2 texSize, float nearPlane, float farPlane) {
    ivec2 sampleDepthTexel = toDepthTexel(sampleTexel, texSize, textureSize(depthTex, 0));
    ivec2 depthTexelOffset = sampleDepthTexel - surface.depthTexel;
    float expectedDepth = clamp(surface.depth + surface.depthSlope * float(depthTexelOffset.x + depthTexelOffset.y), 0.0, 1.0);

    float sampleLinearDepth = toLinearDepth(texelFetch(depthTex, sampleDepthTexel, 0).r, nearPlane, farPlane);
    float depthDifference = abs(sampleLinearDepth - toLinearDepth(expectedDepth, nearPlane, farPlane));
    float depthTolerance = BLUR_DEPTH_TOLERANCE + (surface.linearDepth * BLUR_DEPTH_TOLERANCE_DISTANCE_FACTOR);
    return max(0.0, 1.0 - (depthDifference / depthTolerance));
}
