#version 430 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D scene;
uniform sampler2D bloomBlur;
uniform float bloomIntensity;

void main() {
    vec3 sceneColor = texture(scene, TexCoords).rgb;
    vec3 bloomColor = texture(bloomBlur, TexCoords).rgb;
    
    // Combinar: escena original + bloom
    vec3 result = sceneColor + bloomColor * bloomIntensity;
    
    // Tone mapping simple (opcional, previene sobreexposición)
    result = vec3(1.0) - exp(-result * 1.0);
    
    FragColor = vec4(result, 1.0);
}

