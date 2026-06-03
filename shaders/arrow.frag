#version 450 core

uniform vec3 arrowColor;
out vec4 FragColor;

void main() {
    FragColor = vec4(arrowColor, 1.0);
}
