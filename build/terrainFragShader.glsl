#version 330 core
out vec4 FragColor;
in float height;

void main() {
    // Normalize height [-16, 48] to [0.0, 1.0] for grayscale shading
    float h = height + 16.0 / 64.0;
    FragColor = vec4(h, h, h, 1.0);
}