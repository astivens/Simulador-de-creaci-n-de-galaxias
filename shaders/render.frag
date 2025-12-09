#version 430 core
out vec4 FragColor;
in float vVelocity;

void main() {
    // Mapa de calor basado en velocidad (Energía Cinética)
    // Termodinámica Visual: Lento = Azul profundo, Medio = Verde/Amarillo, Rápido = Naranja, Muy Rápido = Blanco
    vec3 cold = vec3(0.1, 0.3, 0.8);      // Azul profundo (núcleos lentos)
    vec3 medium = vec3(0.2, 0.8, 0.4);    // Verde (velocidades medias)
    vec3 hot = vec3(1.0, 0.6, 0.1);       // Naranja fuego (núcleos rápidos)
    vec3 veryHot = vec3(1.0, 1.0, 1.0);   // Blanco (muy alta energía cinética)
    
    // Normalizar velocidad (ajusta el 20.0 según tu escala de velocidades)
    float t = clamp(vVelocity / 20.0, 0.0, 1.0);
    
    vec3 color;
    if (t < 0.33) {
        // Azul a Verde
        color = mix(cold, medium, t * 3.0);
    } else if (t < 0.66) {
        // Verde a Naranja
        color = mix(medium, hot, (t - 0.33) * 3.0);
    } else {
        // Naranja a Blanco
        color = mix(hot, veryHot, (t - 0.66) * 3.0);
    }
    
    // Alpha bajo es CRUCIAL para el Additive Blending (Densidad Volumétrica)
    // Permite que las acumulaciones de materia generen "brillo" natural
    FragColor = vec4(color, 0.15); 
}

