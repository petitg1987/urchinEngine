#version 460
#extension GL_ARB_separate_shader_objects : enable

layout(location = 0) out float fragOutlineMask;

void main() {
    fragOutlineMask = 1.0;
}
