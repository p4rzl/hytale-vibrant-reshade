#version 410 core

out vec2 vTexCoord;

void main() {
    // Branchless fullscreen triangle covering clip space [-1, 1] x [-1, 1]
    // without needing any vertex buffer binding.
    vec2 pos = vec2(
        (gl_VertexID == 1) ? 3.0 : -1.0,
        (gl_VertexID == 2) ? 3.0 : -1.0
    );
    vTexCoord = pos * 0.5 + 0.5;
    gl_Position = vec4(pos, 0.0, 1.0);
}
