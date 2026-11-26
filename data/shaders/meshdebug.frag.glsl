#version 330 core

flat in vec4 vPlane;
out vec4 FragColor;

void main() {
    vec3 n = normalize(vPlane.xyz);
    FragColor = vec4(0.7 + 0.3 * n, 1.);
}
