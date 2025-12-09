#version 430 core
layout(location = 0) in vec3 aPos; // Dummy, no se usa realmente

struct Particle {
    vec4 pos;
    vec4 vel;
};
layout(std430, binding = 0) buffer PosBuffer {
    Particle particles[];
};

uniform mat4 view;
uniform mat4 projection;

out float vVelocity; // Pasamos la velocidad al fragment shader

void main() {
    // Leer datos directo de la simulación
    vec4 p = particles[gl_VertexID].pos;
    
    // Pasar la magnitud de la velocidad para colorear
    vVelocity = length(particles[gl_VertexID].vel.xyz);

    gl_Position = projection * view * vec4(p.xyz, 1.0);
    gl_PointSize = 2.0; // Puntos pequeños para ver densidad
}

