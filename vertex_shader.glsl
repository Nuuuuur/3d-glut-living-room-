#version 120
// If your GPU supports newer GLSL you can switch to #version 330,
// but for CodeBlocks/FreeGLUT old setups, 120 is safer.

attribute vec3 aPos;
attribute vec3 aNormal;
attribute vec2 aUV;

uniform mat4 uProjection;
uniform mat4 uView;
uniform mat4 uModel;
uniform mat3 uNormalMatrix;

varying vec3 vPosWorld;
varying vec3 vNormalWorld;
varying vec2 vUV;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vPosWorld = worldPos.xyz;

    vNormalWorld = normalize(uNormalMatrix * aNormal);
    vUV = aUV;

    gl_Position = uProjection * uView * worldPos;
}
