# Mejoras en Física y Matemática: Análisis del Desplazamiento de la Galaxia

**Fecha:** 2024  
**Problema Identificado:** La galaxia se desplaza cuando se adelanta el tiempo

---

## 🔴 PROBLEMA PRINCIPAL: Desplazamiento de la Galaxia

### Causa Raíz

El desplazamiento de la galaxia al adelantar el tiempo se debe a **falta de conservación del momento lineal** y **centro de masa no corregido**. Esto es un problema clásico en simulaciones N-Body.

### Análisis del Problema Actual

1. **Condiciones iniciales no garantizan centro de masa en reposo**
   - El generador no verifica que el momento lineal total sea cero
   - El centro de masa puede no estar exactamente en el origen

2. **No hay corrección del centro de masa durante la simulación**
   - El centro de masa puede moverse debido a:
     - Errores numéricos acumulativos
     - Asimetrías en la distribución
     - Imprecisiones en la integración

3. **Escalado de tiempo amplifica errores**
   - Cuando `timeScale > 1.0`, los errores numéricos se amplifican
   - Pasos de tiempo grandes degradan la precisión

---

## ✅ SOLUCIONES RECOMENDADAS

### 1. Corrección del Centro de Masa (CRÍTICO)

#### A. Al Inicializar (en `GalaxyGenerator.hpp`)

Agregar corrección para asegurar que el centro de masa esté en el origen y en reposo:

```cpp
std::vector<Particle> generateGalaxy(int numParticles, float galaxyRadius = 1000.0f) {
    // ... código existente de generación ...
    
    // DESPUÉS de generar todas las partículas:
    
    // 1. Calcular centro de masa
    glm::vec3 com = glm::vec3(0.0f);
    float totalMass = 0.0f;
    for (const auto& p : particles) {
        totalMass += p.pos.w;
        com += glm::vec3(p.pos.x, p.pos.y, p.pos.z) * p.pos.w;
    }
    if (totalMass > 0.0f) {
        com /= totalMass;
    }
    
    // 2. Calcular momento lineal total
    glm::vec3 totalMomentum = glm::vec3(0.0f);
    for (auto& p : particles) {
        totalMomentum += glm::vec3(p.vel.x, p.vel.y, p.vel.z) * p.pos.w;
    }
    glm::vec3 comVelocity = totalMass > 0.0f ? totalMomentum / totalMass : glm::vec3(0.0f);
    
    // 3. Corregir todas las partículas
    for (auto& p : particles) {
        // Centrar en el origen
        p.pos.x -= com.x;
        p.pos.y -= com.y;
        p.pos.z -= com.z;
        
        // Restar velocidad del centro de masa
        p.vel.x -= comVelocity.x;
        p.vel.y -= comVelocity.y;
        p.vel.z -= comVelocity.z;
    }
    
    return particles;
}
```

#### B. Durante la Simulación (en el compute shader)

Agregar un paso de corrección periódica del centro de masa. Esto requiere un paso adicional después del compute shader:

**Opción 1: Corrección en CPU (más fácil)**
```cpp
// En el loop principal, después del compute shader:
if (frameCount % 60 == 0) { // Cada 60 frames
    // Leer partículas
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    std::vector<Particle> particlesVec(numParticles);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, 
                      numParticles * sizeof(Particle), 
                      particlesVec.data());
    
    // Calcular y corregir centro de masa
    glm::vec3 com = calculateCenterOfMass(particlesVec);
    glm::vec3 comVel = calculateCenterOfMassVelocity(particlesVec);
    
    // Aplicar corrección
    for (auto& p : particlesVec) {
        p.pos.x -= com.x;
        p.pos.y -= com.y;
        p.pos.z -= com.z;
        p.vel.x -= comVel.x;
        p.vel.y -= comVel.y;
        p.vel.z -= comVel.z;
    }
    
    // Escribir de vuelta
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                   numParticles * sizeof(Particle),
                   particlesVec.data());
}
```

**Opción 2: Corrección en GPU (más eficiente)**
Crear un compute shader separado para corrección del centro de masa.

### 2. Mejora del Método de Integración

El método actual (Semi-Implicit Euler) es bueno, pero para mayor fidelidad:

#### A. Implementar Leapfrog (Verlet Velocity)

```glsl
// En nbody.comp
// Requiere almacenar aceleración anterior o calcular en dos pasos

// Paso 1: Actualizar velocidad a medio paso
particles[id].vel.xyz += acc * dt * 0.5;

// Paso 2: Actualizar posición
particles[id].pos.xyz += particles[id].vel.xyz * dt;

// Paso 3: Calcular nueva aceleración (ya hecho arriba)
// Paso 4: Actualizar velocidad el otro medio paso
particles[id].vel.xyz += acc * dt * 0.5;
```

**Problema:** Requiere calcular aceleración dos veces por paso. Necesita reorganizar el código.

#### B. Paso de Tiempo Adaptativo

Reducir automáticamente el paso de tiempo cuando las fuerzas son grandes:

```cpp
// Calcular máximo de fuerza/aceleración
float maxAccel = 0.0f;
// ... calcular en compute shader ...

// Ajustar dt dinámicamente
float adaptiveDt = baseDt;
if (maxAccel > threshold) {
    adaptiveDt = baseDt / (1.0f + maxAccel / threshold);
}
```

### 3. Softening Adaptativo

El softening actual es constante, pero debería adaptarse:

```glsl
// En lugar de softening constante:
// float softSq = softening * softening;

// Usar softening adaptativo basado en densidad:
float localDensity = estimateLocalDensity(myPos, particles);
float adaptiveSoftening = baseSoftening * (1.0f + densityFactor * localDensity);
float softSq = adaptiveSoftening * adaptiveSoftening;
```

---

## 📊 NUEVAS GRÁFICAS Y CÁLCULOS PARA MAYOR FIDELIDAD

### Gráficas Físicas Recomendadas

#### 1. **Diagrama de Fase (Espacio de Fases)**
Muestra la relación entre energía cinética y potencial:
- **X:** Energía Potencial
- **Y:** Energía Cinética
- **Útil para:** Detectar deriva de energía, verificar conservación

#### 2. **Análisis de Estabilidad (Toomre Q)**
Parámetro de estabilidad del disco galáctico:
```
Q = (κ * σ_r) / (π * G * Σ)
```
- **κ:** Epicyclic frequency (frecuencia epicíclica)
- **σ_r:** Dispersión de velocidades radiales
- **Σ:** Densidad superficial
- **Q < 1:** Disco inestable (formación de espirales)
- **Q > 1:** Disco estable

#### 3. **Anisotropía de Velocidades (β)**
Mide la diferencia entre velocidades radiales y tangenciales:
```
β = 1 - (σ_t² / σ_r²)
```
- **β = 0:** Isotrópico
- **β > 0:** Predominio radial
- **β < 0:** Predominio tangencial

#### 4. **Perfil de Densidad Radial (Σ(r))**
Densidad superficial en función del radio:
- Comparar con modelos teóricos (exponencial, de Vaucouleurs, etc.)
- Detectar colapso o dispersión del disco

#### 5. **Mapa de Velocidad Radial (v_r vs posición)**
Muestra patrones de flujo radial:
- Detecta ondas espirales
- Muestra flujo hacia adentro/afuera

#### 6. **Frecuencia Epicíclica (κ(r))**
Para análisis de estabilidad:
```
κ² = (1/r³) * d(r² * Ω²) / dr
Ω = v_rot / r
```
- Detecta resonancias
- Importante para formación de barras/espirales

#### 7. **Diagrama de Poincaré (Sección de Poincaré)**
Para órbitas individuales:
- Seleccionar partículas en diferentes radios
- Graficar posición radial vs velocidad radial cada vez que cruzan un plano

#### 8. **Espectro de Potencia (Análisis de Fourier)**
Para detectar patrones espirales:
- Transformada de Fourier 2D de la densidad
- Detecta modos espirales (m=1, m=2, etc.)

### Cálculos Físicos Adicionales

#### 1. **Tiempo de Relajación (T_relax)**
Tiempo característico para que las órbitas cambien:
```
T_relax ≈ (N / ln(N)) * T_cross
```
- Útil para estimar escala temporal de la evolución

#### 2. **Coeficiente de Correlación de Velocidades**
Mide correlación entre velocidades de partículas cercanas:
- Detecta estructuras coherentes
- Identifica cúmulos locales

#### 3. **Tensor de Inercia**
Para análisis de forma:
- Encontrar ejes principales
- Detectar barras, elipses

#### 4. **Análisis de Energía por Región**
Energía cinética vs potencial por bins radiales:
- Detecta desequilibrios locales
- Identifica regiones inestables

#### 5. **Masa Encerrada M(r)**
Masa dentro de un radio dado:
- Comparar con modelos teóricos
- Detectar colapso/expansión

#### 6. **Parámetro de Espín (λ)**
Relación entre momento angular y energía:
```
λ = J * |E|^(1/2) / (G * M^(5/2))
```
- Clasifica sistemas (disco vs halo)

---

## 🔬 IMPLEMENTACIÓN SUGERIDA

### Prioridad Alta (Solucionar desplazamiento)

1. ✅ **Corrección de centro de masa en inicialización**
2. ✅ **Corrección periódica durante simulación**
3. ✅ **Verificación de momento lineal cero**

### Prioridad Media (Mejorar fidelidad)

4. ⭐ **Mejorar método de integración (Leapfrog)**
5. ⭐ **Softening adaptativo**
6. ⭐ **Paso de tiempo adaptativo**

### Prioridad Baja (Análisis avanzado)

7. 📊 **Implementar gráficas nuevas**
8. 📊 **Calcular parámetros físicos adicionales**

---

## 📐 FÓRMULAS MATEMÁTICAS CLAVE

### 1. Conservación del Momento Lineal

El momento lineal total debe ser cero:
```
P_total = Σ (m_i * v_i) = 0
```

### 2. Conservación del Centro de Masa

El centro de masa debe estar fijo:
```
R_CM = (1/M_total) * Σ (m_i * r_i) = constante
V_CM = (1/M_total) * Σ (m_i * v_i) = 0
```

### 3. Energía Total

```
E = T + U = (1/2) * Σ m_i * v_i² - G * Σ Σ (m_i * m_j) / r_ij
```

### 4. Momento Angular Total

```
L = Σ m_i * (r_i × v_i)
```

### 5. Parámetro de Toomre Q

```
Q = (κ * σ_r) / (π * G * Σ)

donde:
κ² = (1/r³) * d(r² * Ω²) / dr  (frecuencia epicíclica)
Ω = v_rot / r                   (velocidad angular)
σ_r = <(v_r - <v_r>²)>^(1/2)   (dispersión radial)
Σ = densidad superficial
```

---

## 🎯 PLAN DE IMPLEMENTACIÓN

### Fase 1: Solucionar Desplazamiento (Urgente)

```cpp
// 1. Modificar GalaxyGenerator.hpp
//    - Agregar corrección de centro de masa
//    - Verificar momento lineal cero

// 2. Agregar función de corrección periódica
//    - En main.cpp, después del compute shader
//    - Cada N frames

// 3. Agregar gráfica de desplazamiento del centro de masa
//    - En ImGui, nueva pestaña "Estabilidad"
//    - Mostrar ||R_CM|| vs tiempo
```

### Fase 2: Mejoras Físicas

```cpp
// 1. Implementar Leapfrog en compute shader
//    - Requiere reestructurar el código

// 2. Agregar cálculos de nuevos parámetros
//    - Toomre Q
//    - Anisotropía de velocidades
//    - Frecuencia epicíclica
```

### Fase 3: Nuevas Gráficas

```cpp
// 1. Diagrama de fase (E_cinética vs E_potencial)
// 2. Toomre Q vs radio
// 3. Anisotropía vs radio
// 4. Perfil de densidad comparado con teórico
```

---

## 📚 REFERENCIAS TÉCNICAS

1. **Binney & Tremaine (2008)** - "Galactic Dynamics" - Referencia estándar
2. **Springel et al. (2005)** - "GADGET-2: A Code for Cosmological Simulations"
3. **Hernquist (1993)** - "Numerical Techniques for Simulating Galaxy Collisions"
4. **Toomre (1964)** - "On the Gravitational Stability of a Disk of Stars"

---

## ⚠️ ADVERTENCIAS IMPORTANTES

1. **Corrección muy frecuente puede afectar la física**
   - Solo corregir cada 60-120 frames
   - O usar corrección suave (smooth correction)

2. **Leapfrog requiere reorganización**
   - No es trivial implementar sin calcular aceleración dos veces
   - Considerar mantener Semi-Implicit Euler si funciona bien

3. **Softening adaptativo puede ser costoso**
   - Calcular densidad local es O(N) por partícula
   - Considerar aproximaciones o look-up tables

---

**Documento creado para mejorar la fidelidad física y matemática del simulador**

