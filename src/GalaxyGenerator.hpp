#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <random>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Particle {
    glm::vec4 pos; // xyz = posición, w = masa
    glm::vec4 vel; // xyz = velocidad, w = padding
};

// Genera una galaxia espiral con distribución de masa realista
std::vector<Particle> generateGalaxy(int numParticles, float galaxyRadius = 1000.0f) {
    std::vector<Particle> particles;
    particles.reserve(numParticles);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    
    // Distribución radial exponencial (disco galáctico)
    std::exponential_distribution<float> radialDist(1.0f / (galaxyRadius * 0.3f));
    
    // Distribución de altura (disco delgado)
    std::normal_distribution<float> heightDist(0.0f, galaxyRadius * 0.05f);
    
    // Distribución de masa (más masa en el centro)
    std::uniform_real_distribution<float> massDist(0.5f, 2.0f);
    
    // Distribución angular uniforme
    std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * M_PI);
    
    for (int i = 0; i < numParticles; i++) {
        Particle p;
        
        // Posición radial y angular
        float r = radialDist(gen);
        r = std::min(r, galaxyRadius); // Limitar al radio máximo
        
        float angle = angleDist(gen);
        float height = heightDist(gen);
        
        // Convertir a coordenadas cartesianas
        p.pos.x = r * std::cos(angle);
        p.pos.y = height;
        p.pos.z = r * std::sin(angle);
        
        // Masa (más masa cerca del centro)
        float massFactor = 1.0f + (1.0f - r / galaxyRadius) * 2.0f;
        p.pos.w = massDist(gen) * massFactor;
        
        // Velocidad orbital (velocidad circular para equilibrio)
        // Para una distribución de masa, v_circular = sqrt(G * M(r) / r)
        // Aproximación para disco exponencial: M(r) ≈ M_total * (1 - exp(-r/R_d))
        // Usamos una aproximación más física: v = sqrt(G * M_enc(r) / r)
        // Para simplicidad, asumimos perfil de masa: M(r) ∝ r para r pequeño
        float centralMass = 1000.0f; // Masa del agujero negro central
        float diskMass = numParticles * 1.5f; // Masa aproximada del disco
        float scaleRadius = galaxyRadius * 0.3f; // Radio de escala del disco
        // Masa encerrada: M(r) ≈ M_central + M_disk * (1 - exp(-r/scaleRadius))
        float enclosedMass = centralMass + diskMass * (1.0f - std::exp(-r / scaleRadius));
        float orbitalSpeed = std::sqrt(1.0f * enclosedMass / (r + 1.0f)); // G=1.0 implícito
        
        // Velocidad tangencial (perpendicular al radio)
        p.vel.x = -orbitalSpeed * std::sin(angle);
        p.vel.y = 0.0f; // Sin movimiento vertical inicial
        p.vel.z = orbitalSpeed * std::cos(angle);
        p.vel.w = 0.0f; // Padding
        
        particles.push_back(p);
    }
    
    // Agregar un agujero negro central (partícula masiva)
    Particle blackHole;
    blackHole.pos = glm::vec4(0.0f, 0.0f, 0.0f, 1000.0f); // Masa muy alta
    blackHole.vel = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
    particles.push_back(blackHole);
    
    // ============================================
    // CORRECCIÓN: Centro de Masa y Momento Lineal
    // ============================================
    // Garantizar que el centro de masa esté en el origen
    // y que el momento lineal total sea cero para evitar desplazamiento
    
    // 1. Calcular centro de masa inicial
    glm::vec3 com = glm::vec3(0.0f);
    float totalMass = 0.0f;
    for (const auto& p : particles) {
        totalMass += p.pos.w;
        com += glm::vec3(p.pos.x, p.pos.y, p.pos.z) * p.pos.w;
    }
    if (totalMass > 0.0f) {
        com /= totalMass;
    }
    
    // 2. Calcular velocidad del centro de masa (momento lineal total)
    glm::vec3 totalMomentum = glm::vec3(0.0f);
    for (const auto& p : particles) {
        totalMomentum += glm::vec3(p.vel.x, p.vel.y, p.vel.z) * p.pos.w;
    }
    glm::vec3 comVelocity = totalMass > 0.0f ? totalMomentum / totalMass : glm::vec3(0.0f);
    
    // 3. Corregir todas las partículas
    for (auto& p : particles) {
        // Centrar en el origen
        p.pos.x -= com.x;
        p.pos.y -= com.y;
        p.pos.z -= com.z;
        
        // Restar velocidad del centro de masa (anular momento lineal)
        p.vel.x -= comVelocity.x;
        p.vel.y -= comVelocity.y;
        p.vel.z -= comVelocity.z;
    }
    
    return particles;
}

