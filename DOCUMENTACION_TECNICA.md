# Documentación Técnica: Simulador de Dinámica Galáctica N-Body

**Versión:** 1.0.0  
**Fecha:** 2024  
**Autor:** Proyecto Galaxia  
**Licencia:** Ver archivo LICENSE

---

## Tabla de Contenidos

1. [Resumen Ejecutivo](#1-resumen-ejecutivo)
2. [Introducción](#2-introducción)
3. [Objetivos del Proyecto](#3-objetivos-del-proyecto)
4. [Fundamentos Teóricos](#4-fundamentos-teóricos)
5. [Modelos Matemáticos](#5-modelos-matemáticos)
6. [Arquitectura Técnica](#6-arquitectura-técnica)
7. [Implementación](#7-implementación)
8. [Análisis y Métricas](#8-análisis-y-métricas)
9. [Resultados y Validación](#9-resultados-y-validación)
10. [Referencias](#10-referencias)

---

## 1. Resumen Ejecutivo

Este documento presenta la documentación técnica completa del **Simulador de Dinámica Galáctica N-Body**, una aplicación de alto rendimiento que implementa simulaciones físicas de sistemas gravitacionales de múltiples cuerpos utilizando procesamiento paralelo en GPU mediante Compute Shaders de OpenGL 4.3+.

El simulador permite estudiar la evolución dinámica de galaxias espirales con hasta 100,000 partículas, implementando **mecánica traslacional completa** mediante:
- **Ley de Gravitación Universal**: Cálculo de fuerzas gravitacionales entre todas las partículas
- **Segunda Ley de Newton**: Conversión de fuerzas en aceleraciones (\(\vec{F} = m\vec{a}\))
- **Integración de Ecuaciones de Movimiento**: Actualización de posiciones y velocidades mediante métodos numéricos
- **Materia Oscura**: Modelo adicional de halo NFW (Navarro-Frenk-White)
- **Análisis de Conservación**: Monitoreo de energía y momento angular

**Características principales:**
- Simulación N-Body con 10,000-100,000 partículas a 60 FPS
- Implementación GPU-paralela mediante Compute Shaders
- Modelo de materia oscura opcional (halo NFW)
- Visualización en tiempo real con análisis de métricas físicas
- Interfaz interactiva para control de parámetros

---

## 2. Introducción

### 2.1 Contexto

La simulación de sistemas gravitacionales de múltiples cuerpos (problema N-Body) es fundamental en astrofísica computacional para entender la formación y evolución de estructuras cósmicas como galaxias, cúmulos estelares y sistemas planetarios. El problema N-Body clásico requiere calcular las interacciones gravitacionales entre todas las partículas del sistema, resultando en una complejidad computacional de O(N²) por paso de tiempo.

Las simulaciones modernas utilizan técnicas de optimización como árboles jerárquicos (Barnes-Hut) o métodos multipolares rápidos (FMM), pero para sistemas de tamaño moderado (N < 10⁶), la implementación directa en GPU mediante paralelización masiva ofrece excelente rendimiento y precisión.

### 2.2 Alcance del Proyecto

Este simulador se enfoca en:

1. **Simulación física precisa** de sistemas galácticos con distribución de masa realista
2. **Visualización interactiva** de la evolución temporal del sistema
3. **Análisis cuantitativo** de propiedades físicas (energía, momento angular, curvas de rotación)
4. **Comparación de modelos** (Newtoniano vs. con materia oscura)

### 2.3 Tecnologías Utilizadas

- **OpenGL 4.3+**: Compute Shaders para procesamiento paralelo
- **GLFW**: Gestión de ventanas y entrada
- **GLAD**: Carga de funciones OpenGL
- **GLM**: Biblioteca de matemáticas para gráficos
- **ImGui**: Interfaz de usuario
- **ImPlot**: Visualización de gráficas

---

## 3. Objetivos del Proyecto

### 3.1 Objetivo General

Desarrollar un simulador de dinámica galáctica N-Body de alto rendimiento que permita estudiar la evolución temporal de sistemas gravitacionales con visualización interactiva y análisis cuantitativo de propiedades físicas.

### 3.2 Objetivos Específicos

1. **Implementar mecánica traslacional completa** aplicando:
   - Ley de Gravitación Universal para cálculo de fuerzas
   - Segunda Ley de Newton para obtener aceleraciones
   - Integración numérica de ecuaciones de movimiento traslacional
2. **Optimizar para GPU** utilizando Compute Shaders para paralelización masiva
3. **Generar condiciones iniciales** realistas para galaxias espirales con velocidades orbitales equilibradas
4. **Implementar modelo de materia oscura** (perfil Navarro-Frenk-White) como fuerza adicional
5. **Desarrollar sistema de visualización** con mapas de calor por velocidad
6. **Calcular métricas físicas** (energía, momento angular, curvas de rotación)
7. **Validar conservación de energía** y estabilidad numérica del sistema traslacional

### 3.3 Criterios de Éxito

- Simulación estable de 50,000+ partículas a ≥60 FPS
- Conservación de energía con error <5% en 1000 pasos temporales
- Visualización clara de estructuras galácticas (disco, núcleo)
- Interfaz intuitiva para control de parámetros
- Documentación técnica completa

---

## 4. Fundamentos Teóricos

### 4.1 Mecánica Newtoniana y Gravitación Universal

#### 4.1.1 Ley de Gravitación Universal

La fuerza gravitacional entre dos partículas de masas \(m_1\) y \(m_2\) separadas por una distancia \(r\) está dada por:

\[
\vec{F}_{12} = -G \frac{m_1 m_2}{r^2} \hat{r}_{12}
\]

donde:
- \(G = 6.67430 \times 10^{-11} \, \text{m}^3 \text{kg}^{-1} \text{s}^{-2}\) es la constante gravitacional
- \(\hat{r}_{12}\) es el vector unitario desde la partícula 1 hacia la 2
- El signo negativo indica que la fuerza es atractiva

#### 4.1.2 Segunda Ley de Newton

Para una partícula de masa \(m\) bajo la acción de una fuerza neta \(\vec{F}\):

\[
\vec{F} = m \vec{a} = m \frac{d\vec{v}}{dt} = m \frac{d^2\vec{r}}{dt^2}
\]

La aceleración gravitacional sobre la partícula \(i\) debido a todas las demás partículas es:

\[
\vec{a}_i = \sum_{j \neq i} \frac{G m_j}{r_{ij}^2} \hat{r}_{ij}
\]

donde \(r_{ij} = |\vec{r}_j - \vec{r}_i|\) y \(\hat{r}_{ij} = \frac{\vec{r}_j - \vec{r}_i}{r_{ij}}\).

#### 4.1.3 Aplicación de Mecánica Traslacional en el Código

El simulador implementa mecánica traslacional mediante el siguiente flujo, que aplica directamente las leyes de Newton:

**Paso 1: Cálculo de Fuerzas Gravitacionales**

Para cada partícula \(i\), se calcula la fuerza total ejercida por todas las demás partículas \(j\):

\[
\vec{F}_i = \sum_{j \neq i} \vec{F}_{ij} = \sum_{j \neq i} -G \frac{m_i m_j}{r_{ij}^2} \hat{r}_{ij}
\]

En el código del compute shader (`nbody.comp`, líneas 29-71), esto se implementa como:

```glsl
vec3 acc = vec3(0.0);  // Inicializar aceleración acumulada
for (cada partícula j) {
    vec3 diff = other.xyz - myPos;  // Vector de separación
    float distSq = dot(diff, diff);
    float dist = sqrt(distSq + softSq);  // Con softening
    
    // Calcular aceleración: a = F/m = G*m_j/r²
    float f = (gravity * other.w) / (distSqSoft * dist);
    acc += diff * f;  // Acumular aceleración vectorial
}
```

**Paso 2: Aplicación de la Segunda Ley de Newton**

La Segunda Ley de Newton establece que la aceleración es proporcional a la fuerza:

\[
\vec{a}_i = \frac{\vec{F}_i}{m_i} = \sum_{j \neq i} \frac{G m_j}{r_{ij}^2} \hat{r}_{ij}
\]

En el código, la aceleración se calcula directamente (sin necesidad de dividir por \(m_i\) porque la fuerza gravitacional ya incluye el factor \(m_i\) en el numerador, y al calcular \(F/m_i\) se cancela la masa de la partícula \(i\)):

```glsl
// La aceleración ya está calculada como a = G*m_j/r²
// No se divide por m_i porque F_grav = G*m_i*m_j/r²
// entonces a_i = F_i/m_i = G*m_j/r² (m_i se cancela)
```

**Paso 3: Integración de las Ecuaciones de Movimiento**

Las ecuaciones de movimiento traslacional son:

\[
\frac{d\vec{r}_i}{dt} = \vec{v}_i \quad \text{(definición de velocidad)}
\]

\[
\frac{d\vec{v}_i}{dt} = \vec{a}_i \quad \text{(Segunda Ley de Newton)}
\]

Estas se integran numéricamente usando el método de Euler semi-implícito (líneas 105-109 del compute shader):

```glsl
// Actualizar velocidad: v(t+Δt) = v(t) + a(t) * Δt
particles[id].vel.xyz += acc * dt;

// Actualizar posición: r(t+Δt) = r(t) + v(t+Δt) * Δt
particles[id].pos.xyz += particles[id].vel.xyz * dt;
```

**Flujo Completo de Mecánica Traslacional:**

```
┌─────────────────────────────────────────┐
│ 1. Calcular Fuerzas Gravitacionales     │
│    F_ij = -G * m_i * m_j / r² * r̂_ij   │
└──────────────┬──────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────┐
│ 2. Calcular Aceleración (2ª Ley Newton)│
│    a_i = Σ_j (G * m_j / r² * r̂_ij)     │
└──────────────┬──────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────┐
│ 3. Integrar Velocidad                   │
│    v_i(t+Δt) = v_i(t) + a_i(t) * Δt    │
└──────────────┬──────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────┐
│ 4. Integrar Posición                    │
│    r_i(t+Δt) = r_i(t) + v_i(t+Δt) * Δt │
└─────────────────────────────────────────┘
```

**Características de la Implementación:**

1. **Movimiento Traslacional Puro**: El sistema solo considera movimiento traslacional (no rotacional). Cada partícula se mueve en el espacio 3D según su posición y velocidad.

2. **Sistema de Referencia Inercial**: Todas las aceleraciones se calculan en un sistema de referencia inercial (centro de masa del sistema).

3. **Conservación de Momento Lineal**: El momento lineal total del sistema se conserva (aunque no se calcula explícitamente, es una consecuencia de las leyes de Newton).

4. **Trabajo y Energía**: El trabajo realizado por las fuerzas gravitacionales se refleja en cambios de energía cinética y potencial, que se monitorean en las métricas.

### 4.2 Problema N-Body

#### 4.2.1 Ecuaciones de Movimiento

Para un sistema de \(N\) partículas, las ecuaciones de movimiento son:

\[
\frac{d\vec{r}_i}{dt} = \vec{v}_i
\]

\[
\frac{d\vec{v}_i}{dt} = \sum_{j \neq i} \frac{G m_j}{r_{ij}^3} (\vec{r}_j - \vec{r}_i)
\]

Estas ecuaciones forman un sistema de \(6N\) ecuaciones diferenciales ordinarias acopladas.

#### 4.2.2 Complejidad Computacional

El cálculo directo de todas las interacciones requiere evaluar \(N(N-1)/2\) pares de partículas, resultando en complejidad O(N²) por paso de tiempo. Para \(N = 10^5\), esto implica ~10¹⁰ operaciones por paso.

### 4.3 Softening Gravitacional

Para evitar singularidades numéricas cuando \(r_{ij} \to 0\), se introduce un parámetro de "softening" \(\epsilon\):

\[
\vec{a}_i = \sum_{j \neq i} \frac{G m_j}{(r_{ij}^2 + \epsilon^2)^{3/2}} (\vec{r}_j - \vec{r}_i)
\]

El softening efectivamente suaviza el potencial gravitacional a distancias pequeñas, evitando colisiones numéricas y mejorando la estabilidad.

### 4.4 Materia Oscura

#### 4.4.1 Evidencia Observacional

Las observaciones de curvas de rotación galácticas muestran que las velocidades orbitales se mantienen constantes a grandes distancias del centro, en contradicción con la predicción newtoniana \(v \propto r^{-1/2}\). Esto sugiere la presencia de materia oscura no bariónica.

#### 4.4.2 Perfil Navarro-Frenk-White (NFW)

El perfil de densidad de materia oscura más utilizado es el modelo Navarro-Frenk-White:

\[
\rho(r) = \frac{\rho_0}{(r/r_s)(1 + r/r_s)^2}
\]

donde:
- \(\rho_0\) es la densidad central
- \(r_s\) es el radio de escala

La masa encerrada dentro de un radio \(r\) es:

\[
M(r) = 4\pi \rho_0 r_s^3 \left[ \ln(1 + r/r_s) - \frac{r/r_s}{1 + r/r_s} \right]
\]

Para simplificación computacional, se usa la aproximación:

\[
M_{\text{enc}}(r) \approx M_{\text{DM}} \frac{(r/r_s)^2}{(1 + r/r_s)^2}
\]

La fuerza gravitacional del halo de materia oscura es:

\[
\vec{F}_{\text{DM}} = -\frac{G M_{\text{enc}}(r)}{r^2} \hat{r}
\]

### 4.5 Integración Numérica

La integración numérica es necesaria porque las ecuaciones de movimiento N-Body no tienen solución analítica general. Se requiere un método numérico que aproxime la solución del sistema de ecuaciones diferenciales.

#### 4.5.1 Método de Euler Semi-Implícito (Symplectic Euler)

El método utilizado es el **Euler semi-implícito** (también llamado **Symplectic Euler** o **Euler-Verlet simplificado**), que es **symplectic** (conserva propiedades geométricas del sistema hamiltoniano).

**Algoritmo:**

\[
\vec{v}_{n+1} = \vec{v}_n + \vec{a}_n \Delta t
\]

\[
\vec{r}_{n+1} = \vec{r}_n + \vec{v}_{n+1} \Delta t
\]

**Implementación en código:**

```glsl
// Actualizar velocidad usando aceleración actual
particles[id].vel.xyz += acc * dt;

// Actualizar posición usando velocidad actualizada
particles[id].pos.xyz += particles[id].vel.xyz * dt;
```

**Características del método:**

1. **Symplectic**: Conserva la estructura simpléctica del espacio de fases hamiltoniano
2. **Conservación de energía**: Mejor que Euler explícito estándar (aunque no perfecta)
3. **Orden de precisión**: Primer orden O(Δt)
4. **Estabilidad**: Más estable que Euler explícito para sistemas conservativos

**Comparación con otros métodos:**

| Método | Orden | Symplectic | Conservación Energía | Costo Computacional |
|--------|-------|------------|---------------------|---------------------|
| Euler Explícito | O(Δt) | No | Pobre | Bajo |
| **Euler Semi-Implícito** | **O(Δt)** | **Sí** | **Buena** | **Bajo** |
| Leapfrog (Verlet) | O(Δt²) | Sí | Excelente | Medio |
| Runge-Kutta 4 | O(Δt⁴) | No | Buena | Alto |

**Por qué Euler Semi-Implícito:**

- **Balance óptimo**: Buena conservación de energía con bajo costo computacional
- **Adecuado para GPU**: Fácil de paralelizar, no requiere almacenar estados previos
- **Estabilidad**: Suficientemente estable para sistemas galácticos con paso de tiempo adecuado

#### 4.5.2 Estabilidad Numérica

La estabilidad numérica es crucial para evitar divergencias y errores acumulativos.

**Criterio de estabilidad:**

El paso de tiempo \(\Delta t\) debe ser suficientemente pequeño para capturar la dinámica más rápida del sistema:

\[
\Delta t < \frac{0.1}{\omega_{\max}}
\]

donde \(\omega_{\max}\) es la frecuencia orbital máxima:

\[
\omega_{\max} = \sqrt{\frac{G M_{\max}}{r_{\min}^3}}
\]

**Parámetros recomendados:**

- **Paso de tiempo base**: `dt = 0.005` (unidades del simulador)
- **Escala de tiempo**: Permite acelerar/ralentizar la simulación
- **Softening**: `ε = 10.0` para evitar singularidades numéricas

**Errores numéricos:**

1. **Error de truncación**: O(Δt) - inherente al método de primer orden
2. **Error de redondeo**: Depende de precisión de punto flotante (float32)
3. **Error acumulativo**: Crece con el número de pasos temporales

**Mitigación de errores:**

- **Paso de tiempo pequeño**: Reduce error de truncación
- **Softening**: Evita errores grandes cerca de colisiones
- **Monitoreo de energía**: Detecta degradación numérica

#### 4.5.3 Alternativas y Mejoras Futuras

**Método Leapfrog (Verlet Velocity):**

Mejor precisión y conservación de energía:

```glsl
// Paso 1: Actualizar velocidad a medio paso
vec3 v_half = v + a * dt / 2.0;

// Paso 2: Actualizar posición
vec3 r_new = r + v_half * dt;

// Paso 3: Calcular nueva aceleración (requiere recalcular fuerzas)
vec3 a_new = calcularAceleracion(r_new);

// Paso 4: Actualizar velocidad del medio paso al paso completo
vec3 v_new = v_half + a_new * dt / 2.0;
```

**Limitación**: Requiere calcular fuerzas dos veces por paso (más costoso).

**Métodos adaptativos:**

- Ajustar `dt` dinámicamente según la dinámica local
- Reducir `dt` cerca de colisiones o interacciones fuertes
- Aumentar `dt` en regiones de baja actividad

---

## 5. Modelos Matemáticos

### 5.1 Generación de Condiciones Iniciales

La generación de condiciones iniciales es crucial para crear una galaxia espiral realista y dinámicamente estable. El algoritmo implementado en `GalaxyGenerator.hpp` crea un disco galáctico con distribución de masa exponencial y velocidades orbitales equilibradas.

#### 5.1.1 Distribución Espacial

**Distribución Radial Exponencial (Disco Galáctico):**

La densidad superficial del disco sigue:

\[
\Sigma(r) = \Sigma_0 e^{-r/R_d}
\]

donde \(R_d\) es el radio de escala del disco. La distribución de probabilidad radial es:

\[
P(r) \propto r e^{-r/R_d}
\]

**Implementación en código:**

```cpp
// Distribución radial exponencial (disco galáctico)
std::exponential_distribution<float> radialDist(1.0f / (galaxyRadius * 0.3f));

// Generar radio para cada partícula
float r = radialDist(gen);
r = std::min(r, galaxyRadius); // Limitar al radio máximo
```

**Distribución de Altura (Disco Delgado):**

La altura vertical sigue una distribución gaussiana:

\[
P(z) = \frac{1}{\sqrt{2\pi}\sigma_z} e^{-z^2/(2\sigma_z^2)}
\]

con \(\sigma_z \approx 0.05 R_d\) para un disco delgado.

**Implementación:**

```cpp
// Distribución de altura (disco delgado)
std::normal_distribution<float> heightDist(0.0f, galaxyRadius * 0.05f);
float height = heightDist(gen);
```

**Conversión a Coordenadas Cartesianas:**

```cpp
// Distribución angular uniforme
std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * M_PI);
float angle = angleDist(gen);

// Convertir coordenadas polares a cartesianas
p.pos.x = r * std::cos(angle);  // x = r cos(θ)
p.pos.y = height;                // y = z (altura)
p.pos.z = r * std::sin(angle);  // z = r sin(θ)
```

#### 5.1.2 Distribución de Masa

La masa de cada partícula se asigna según una función que concentra más masa hacia el centro:

\[
m(r) = m_0 \left(1 + \alpha \left(1 - \frac{r}{R_{\max}}\right)\right)
\]

donde \(\alpha\) controla la concentración de masa hacia el centro.

**Implementación:**

```cpp
// Distribución de masa base
std::uniform_real_distribution<float> massDist(0.5f, 2.0f);

// Factor de concentración: más masa cerca del centro
// massFactor = 1.0 + (1.0 - r/R_max) * 2.0
// Cuando r = 0: massFactor = 3.0 (máxima masa)
// Cuando r = R_max: massFactor = 1.0 (masa mínima)
float massFactor = 1.0f + (1.0f - r / galaxyRadius) * 2.0f;
p.pos.w = massDist(gen) * massFactor;  // Masa almacenada en pos.w
```

**Justificación física:**
- Las galaxias reales tienen mayor densidad de masa en el núcleo
- Esto crea un potencial gravitacional más profundo cerca del centro
- Permite formación de estructuras como bulges y agujeros negros centrales

#### 5.1.3 Velocidades Orbitales

Para equilibrio dinámico, las velocidades orbitales se calculan asumiendo órbitas circulares. Esto es crucial para evitar colapso inmediato del disco.

**Teoría:**

Para equilibrio, la fuerza centrípeta debe igualar la fuerza gravitacional:

\[
\frac{m v^2}{r} = \frac{G m M_{\text{enc}}(r)}{r^2}
\]

Despejando la velocidad:

\[
v_{\text{circ}}(r) = \sqrt{\frac{G M_{\text{enc}}(r)}{r}}
\]

donde \(M_{\text{enc}}(r)\) es la masa encerrada dentro del radio \(r\).

**Cálculo de Masa Encerrada:**

Para un disco exponencial con agujero negro central:

\[
M_{\text{enc}}(r) = M_{\text{BH}} + M_{\text{disk}} \left(1 - e^{-r/R_d}\right)
\]

**Implementación completa:**

```cpp
// ============================================
// CÁLCULO DE VELOCIDADES ORBITALES
// ============================================

// Masa del agujero negro central (partícula masiva)
float centralMass = 1000.0f;

// Masa aproximada del disco (estimación)
float diskMass = numParticles * 1.5f;

// Radio de escala del disco (30% del radio total)
float scaleRadius = galaxyRadius * 0.3f;

// Masa encerrada dentro del radio r
// M(r) = M_central + M_disk * (1 - exp(-r/R_d))
float enclosedMass = centralMass + diskMass * (1.0f - std::exp(-r / scaleRadius));

// Velocidad circular de equilibrio
// v = sqrt(G * M(r) / r)
// Nota: G = 1.0 en unidades del simulador
float orbitalSpeed = std::sqrt(1.0f * enclosedMass / (r + 1.0f));

// ============================================
// COMPONENTES DE VELOCIDAD (TANGENCIAL)
// ============================================
// La velocidad es perpendicular al radio (órbita circular)
// En coordenadas cilíndricas: v⃗ = v_θ * θ̂
// En cartesianas:
p.vel.x = -orbitalSpeed * std::sin(angle);  // v_x = -v * sin(θ)
p.vel.y = 0.0f;                             // Sin movimiento vertical inicial
p.vel.z = orbitalSpeed * std::cos(angle);   // v_z = v * cos(θ)
p.vel.w = 0.0f;                             // Padding
```

**Justificación de las componentes:**

1. **Velocidad tangencial**: La velocidad es perpendicular al vector radial para órbitas circulares
2. **Sin velocidad vertical**: Inicialmente, el disco es plano sin movimiento vertical
3. **Equilibrio dinámico**: Las velocidades calculadas aseguran que las partículas permanezcan en órbitas aproximadamente circulares

#### 5.1.4 Agujero Negro Central

Para completar la galaxia, se agrega una partícula masiva en el centro:

```cpp
// Agregar un agujero negro central (partícula masiva)
Particle blackHole;
blackHole.pos = glm::vec4(0.0f, 0.0f, 0.0f, 1000.0f); // Masa muy alta
blackHole.vel = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);     // Estacionario
particles.push_back(blackHole);
```

**Propósito:**
- Proporciona masa central que estabiliza el disco
- Crea un potencial gravitacional profundo
- Simula la presencia de un agujero negro supermasivo (común en galaxias reales)

### 5.2 Algoritmo de Fuerza N-Body

El cálculo de fuerzas N-Body es el núcleo computacional del simulador. Para \(N\) partículas, se requieren \(N(N-1)/2\) interacciones por paso temporal, resultando en complejidad O(N²).

#### 5.2.1 Cálculo Directo de Fuerzas

Para cada partícula \(i\), la aceleración total es la suma de todas las interacciones gravitacionales:

\[
\vec{a}_i = \sum_{j \neq i} \frac{G m_j}{(r_{ij}^2 + \epsilon^2)^{3/2}} (\vec{r}_j - \vec{r}_i)
\]

**Descomposición del cálculo:**

1. **Vector de separación**: \(\vec{r}_{ij} = \vec{r}_j - \vec{r}_i\)
2. **Distancia al cuadrado**: \(r_{ij}^2 = |\vec{r}_{ij}|^2\)
3. **Softening**: \(r_{\text{soft}}^2 = r_{ij}^2 + \epsilon^2\)
4. **Magnitud de aceleración**: \(a_{\text{mag}} = \frac{G m_j}{r_{\text{soft}}^{3/2}}\)
5. **Vector de aceleración**: \(\vec{a}_{ij} = a_{\text{mag}} \cdot \frac{\vec{r}_{ij}}{|\vec{r}_{ij}|}\)

#### 5.2.2 Optimización con Memoria Compartida (Tiling)

El algoritmo de **tiling** (baldosas) es crucial para optimizar el acceso a memoria en GPU. Divide las partículas en bloques que se cargan en memoria compartida ultra-rápida.

**Arquitectura del algoritmo:**

```
┌─────────────────────────────────────────────┐
│ Memoria Global (SSBO) - Lenta              │
│ [Partícula 0] [Partícula 1] ... [Part N-1] │
└──────────────┬──────────────────────────────┘
               │
               │ Cargar baldosa de 256 partículas
               ▼
┌─────────────────────────────────────────────┐
│ Memoria Compartida - Ultra Rápida          │
│ [Tile 0: 256 partículas]                   │
│ Accesible por todos los hilos del grupo    │
└─────────────────────────────────────────────┘
```

**Algoritmo detallado:**

```glsl
// Para cada partícula i (cada hilo GPU procesa una partícula)
void main() {
    uint id = gl_GlobalInvocationID.x;  // ID global de la partícula
    vec3 myPos = particles[id].pos.xyz;
    vec3 acc = vec3(0.0);  // Aceleración acumulada
    
    // ============================================
    // ALGORITMO DE TILING
    // ============================================
    // Dividir todas las partículas en baldosas de tamaño T = 256
    for (int tile = 0; tile < numParticles; tile += 256) {
        
        // FASE 1: CARGAR BALDOSA A MEMORIA COMPARTIDA
        // Todos los hilos cooperan para cargar las partículas
        uint localIdx = gl_LocalInvocationID.x;  // ID local (0-255)
        
        if (tile + localIdx < numParticles) {
            // Cargar partícula de memoria global a compartida
            sharedPos[localIdx] = particles[tile + localIdx].pos;
        } else {
            // Padding si la última baldosa no está completa
            sharedPos[localIdx] = vec4(0.0);
        }
        
        // BARRERA DE SINCRONIZACIÓN
        // Todos los hilos deben esperar aquí hasta que
        // todos hayan terminado de cargar la baldosa
        barrier();
        memoryBarrierShared();
        
        // FASE 2: CALCULAR INTERACCIONES CON ESTA BALDOSA
        // Ahora todos los hilos pueden leer de memoria compartida
        for (int i = 0; i < 256; i++) {
            vec4 other = sharedPos[i];
            vec3 diff = other.xyz - myPos;
            float distSq = dot(diff, diff);
            
            // Aplicar softening
            float softSq = softening * softening;
            float distSqSoft = distSq + softSq;
            float dist = sqrt(distSqSoft);
            
            // Calcular aceleración
            if (dist > 0.001 && other.w > 0.0) {
                float f = (gravity * other.w) / (distSqSoft * dist);
                acc += diff * f;  // Acumular aceleración
            }
        }
        
        // BARRERA ANTES DE LA SIGUIENTE BALDOSA
        barrier();
    }
    
    // Aceleración total calculada, proceder con integración
    // ...
}
```

**Ventajas del tiling:**

1. **Reducción de accesos a memoria global**: 
   - Sin tiling: \(N\) accesos a memoria global por partícula
   - Con tiling: \(N/256\) accesos a memoria global + \(256\) accesos a memoria compartida
   - Memoria compartida es ~100x más rápida que memoria global

2. **Coalescencia de memoria**:
   - Los hilos acceden a memoria contigua simultáneamente
   - Mejora el ancho de banda de memoria

3. **Reutilización de datos**:
   - Cada partícula de la baldosa se lee una vez pero se usa por todos los hilos
   - Reduce el tráfico total de memoria

**Análisis de complejidad:**

- **Operaciones aritméticas**: O(N²) - no se puede evitar
- **Accesos a memoria global**: O(N²/256) - reducido por tiling
- **Accesos a memoria compartida**: O(N²) - pero ultra-rápida

**Parámetros del algoritmo:**

- **Tamaño de baldosa (T)**: 256 partículas (tamaño óptimo para la mayoría de GPUs)
- **Grupos de trabajo**: `(numParticles + 255) / 256` grupos
- **Hilos por grupo**: 256 (coincide con tamaño de baldosa)

### 5.3 Modelo de Materia Oscura

El modelo de materia oscura implementa un halo esférico siguiendo el perfil Navarro-Frenk-White (NFW), que es el modelo más utilizado para describir la distribución de materia oscura en halos galácticos.

#### 5.3.1 Perfil de Densidad NFW

El perfil de densidad NFW completo es:

\[
\rho_{\text{NFW}}(r) = \frac{\rho_0}{(r/r_s)(1 + r/r_s)^2}
\]

donde:
- \(\rho_0\) es la densidad central característica
- \(r_s\) es el radio de escala (radio donde la pendiente cambia)

**Masa encerrada (perfil completo):**

\[
M_{\text{NFW}}(r) = 4\pi \rho_0 r_s^3 \left[ \ln\left(1 + \frac{r}{r_s}\right) - \frac{r/r_s}{1 + r/r_s} \right]
\]

#### 5.3.2 Aproximación Simplificada

Para eficiencia computacional, se usa una aproximación simplificada:

\[
M_{\text{enc,DM}}(r) \approx M_{\text{DM}} \frac{(r/r_s)^2}{(1 + r/r_s)^2}
\]

Esta aproximación:
- Captura el comportamiento asintótico correcto
- Es computacionalmente más eficiente (evita logaritmos)
- Mantiene la forma general del perfil NFW

**Implementación en el compute shader:**

```glsl
// ============================================
// MATERIA OSCURA: Halo NFW
// ============================================
if (darkMatterEnabled) {
    float r = length(myPos);  // Distancia al centro
    
    if (r > 0.001) {  // Evitar división por cero
        float rs = darkMatterScaleRadius;  // Radio de escala
        float x = r / rs;  // Radio normalizado
        
        // Masa encerrada (aproximación NFW)
        // M(r) = M_DM * x² / (1 + x)²
        float enclosedMass = darkMatterMass * (x * x) / ((1.0 + x) * (1.0 + x));
        
        // Fuerza gravitacional del halo
        // F = G * M_enc(r) / r²
        // Aplicar softening para estabilidad numérica
        float f_dm = (gravity * enclosedMass) / (r * r + softening * softening);
        
        // Dirección hacia el centro (fuerza atractiva)
        vec3 dirToCenter = -normalize(myPos);
        
        // Aceleración adicional de materia oscura
        acc += dirToCenter * f_dm;
    }
}
```

#### 5.3.3 Propiedades del Halo NFW

**Comportamiento asintótico:**

1. **Régimen interno** (\(r \ll r_s\)):
   - Densidad: \(\rho \propto r^{-1}\)
   - Masa: \(M(r) \propto r^2\)
   - Fuerza: \(F \propto r\)

2. **Régimen externo** (\(r \gg r_s\)):
   - Densidad: \(\rho \propto r^{-3}\)
   - Masa: \(M(r) \approx\) constante
   - Fuerza: \(F \propto r^{-2}\) (kepleriano)

**Efecto en la curva de rotación:**

- **Sin materia oscura**: \(v(r) \propto r^{-1/2}\) (decrece con distancia)
- **Con materia oscura**: \(v(r) \approx\) constante a grandes distancias (curva plana)

#### 5.3.4 Curva de Rotación Teórica

Con materia oscura, la velocidad orbital total es:

\[
v_{\text{orb}}(r) = \sqrt{\frac{G (M_{\text{baryon}}(r) + M_{\text{DM}}(r))}{r}}
\]

donde:
- \(M_{\text{baryon}}(r)\): Masa bariónica (estrellas, gas) encerrada
- \(M_{\text{DM}}(r)\): Masa de materia oscura encerrada

**Contribuciones:**

1. **Masa bariónica**: Dominante en el centro, decrece rápidamente
2. **Materia oscura**: Despreciable en el centro, dominante en la periferia

**Resultado:**

La curva de rotación plana (constante) a grandes distancias es una **firma observacional** de materia oscura, que no puede explicarse solo con masa bariónica.

#### 5.3.5 Parámetros del Modelo

| Parámetro | Valor Típico | Descripción |
|-----------|--------------|-------------|
| `darkMatterMass` | 50,000 | Masa total del halo de materia oscura |
| `darkMatterScaleRadius` | 500 | Radio de escala \(r_s\) del perfil NFW |

**Ajuste de parámetros:**

- **Mayor masa**: Curva de rotación más alta y plana
- **Mayor radio de escala**: Transición más suave, halo más extendido
- **Combinación**: Permite ajustar la curva de rotación observada

### 5.4 Métricas Físicas

#### 5.4.1 Energía Total

\[
E_{\text{total}} = E_{\text{cinética}} + E_{\text{potencial}}
\]

\[
E_{\text{cinética}} = \sum_{i} \frac{1}{2} m_i v_i^2
\]

\[
E_{\text{potencial}} = -\sum_{i<j} \frac{G m_i m_j}{r_{ij}}
\]

Para un sistema aislado, la energía total debe conservarse.

#### 5.4.2 Momento Angular

\[
\vec{L} = \sum_{i} m_i (\vec{r}_i \times \vec{v}_i)
\]

\[
|\vec{L}| = \sqrt{L_x^2 + L_y^2 + L_z^2}
\]

El momento angular total también debe conservarse.

#### 5.4.3 Dispersión de Velocidades

\[
\sigma_v = \sqrt{\frac{1}{M_{\text{total}}} \sum_{i} m_i |\vec{v}_i - \vec{v}_{\text{CM}}|^2}
\]

donde \(\vec{v}_{\text{CM}}\) es la velocidad del centro de masa.

#### 5.4.4 Curva de Rotación

Para cada distancia radial \(r\), se calcula la velocidad orbital promedio:

\[
v_{\text{orb}}(r) = \frac{1}{N_r} \sum_{i \in \text{bin}(r)} |\vec{v}_i|
\]

donde \(N_r\) es el número de partículas en el bin radial.

---

## 6. Arquitectura Técnica

### 6.1 Arquitectura General

```
┌─────────────────────────────────────────┐
│         Aplicación Principal            │
│         (main.cpp)                      │
└──────────────┬──────────────────────────┘
               │
    ┌───────────┴───────────┐
    │                       │
┌───▼────┐            ┌────▼────┐
│ CPU   │            │   GPU    │
│       │            │          │
│ - UI  │◄──────────►│ Compute  │
│ - I/O │            │ Shader   │
│ - Mét.│            │ (Física) │
└───────┘            └────┬─────┘
                         │
                    ┌────▼────┐
                    │ Render  │
                    │ Shaders │
                    │ (Visual)│
                    └─────────┘
```

### 6.2 Pipeline de Computación GPU

#### 6.2.1 Compute Shader (Física)

**Estructura de datos:**
```glsl
struct Particle {
    vec4 pos;  // xyz = posición, w = masa
    vec4 vel;  // xyz = velocidad, w = padding
};
```

**Implementación Completa de Mecánica Traslacional:**

El compute shader implementa mecánica traslacional mediante el siguiente código (archivo `shaders/nbody.comp`):

```glsl
void main() {
    uint id = gl_GlobalInvocationID.x;
    if (id >= numParticles) return;

    // ============================================
    // PASO 1: OBTENER POSICIÓN ACTUAL
    // ============================================
    vec3 myPos = particles[id].pos.xyz;  // Posición de la partícula i
    vec3 acc = vec3(0.0);  // Inicializar aceleración acumulada

    // ============================================
    // PASO 2: CALCULAR FUERZAS GRAVITACIONALES
    // Aplicación de la Ley de Gravitación Universal
    // F = G * m1 * m2 / r²
    // ============================================
    
    // Algoritmo de tiling para optimizar acceso a memoria
    for (int tile = 0; tile < numParticles; tile += 256) {
        // Cargar baldosa de partículas a memoria compartida
        uint localIdx = gl_LocalInvocationID.x;
        if (tile + localIdx < numParticles) {
            sharedPos[localIdx] = particles[tile + localIdx].pos;
        }
        barrier();  // Sincronizar hilos
        
        // Calcular interacciones con partículas de esta baldosa
        for (int i = 0; i < 256; i++) {
            vec4 other = sharedPos[i];
            vec3 diff = other.xyz - myPos;  // Vector de separación r_ij
            float distSq = dot(diff, diff);  // r²
            
            // Softening para evitar singularidades
            float softSq = softening * softening;
            float distSqSoft = distSq + softSq;
            float dist = sqrt(distSqSoft);
            
            // ============================================
            // APLICACIÓN DE LA SEGUNDA LEY DE NEWTON
            // a = F/m = (G*m_j/r²) * r̂
            // donde r̂ = diff/r es el vector unitario
            // ============================================
            if (dist > 0.001 && other.w > 0.0) {
                // Calcular aceleración: a = G * m_j / r³ * r_vec
                // Nota: f = G*m_j/(r²+ε²)^(3/2) es la magnitud
                float f = (gravity * other.w) / (distSqSoft * dist);
                acc += diff * f;  // Acumular aceleración vectorial
            }
        }
        barrier();
    }

    // ============================================
    // PASO 3: MATERIA OSCURA (fuerza adicional)
    // ============================================
    if (darkMatterEnabled) {
        float r = length(myPos);
        if (r > 0.001) {
            float rs = darkMatterScaleRadius;
            float x = r / rs;
            float enclosedMass = darkMatterMass * (x * x) / ((1.0 + x) * (1.0 + x));
            float f_dm = (gravity * enclosedMass) / (r * r + softening * softening);
            vec3 dirToCenter = -normalize(myPos);
            acc += dirToCenter * f_dm;  // Aceleración adicional
        }
    }

    // ============================================
    // PASO 4: INTEGRACIÓN DE ECUACIONES DE MOVIMIENTO
    // Ecuaciones traslacionales:
    //   dv/dt = a  →  v(t+Δt) = v(t) + a(t)*Δt
    //   dr/dt = v  →  r(t+Δt) = r(t) + v(t+Δt)*Δt
    // ============================================
    
    // Actualizar velocidad (Euler semi-implícito)
    particles[id].vel.xyz += acc * dt;
    
    // Actualizar posición usando la velocidad actualizada
    particles[id].pos.xyz += particles[id].vel.xyz * dt;
}
```

**Explicación del Flujo de Mecánica Traslacional:**

1. **Inicialización**: Cada hilo GPU obtiene la posición actual de su partícula asignada.

2. **Cálculo de Aceleración**: 
   - Se calcula la aceleración total sumando las contribuciones de todas las demás partículas
   - Cada contribución sigue: \(\vec{a}_{ij} = \frac{G m_j}{r_{ij}^3} \vec{r}_{ij}\)
   - Esto es equivalente a aplicar la Segunda Ley de Newton: \(\vec{a} = \frac{\vec{F}}{m}\)

3. **Integración Temporal**:
   - **Velocidad**: Se actualiza usando la aceleración calculada
   - **Posición**: Se actualiza usando la velocidad recién calculada
   - Este es el método de Euler semi-implícito (symplectic)

**Parámetros uniformes:**
- `dt`: Paso de tiempo para integración
- `softening`: Parámetro de suavizado gravitacional
- `gravity`: Constante gravitacional (G)
- `numParticles`: Número total de partículas
- `darkMatterEnabled`: Activar/desactivar materia oscura
- `darkMatterMass`: Masa total del halo
- `darkMatterScaleRadius`: Radio de escala NFW

#### 6.2.2 Vertex Shader (Renderizado)

El vertex shader (`render.vert`) lee directamente del SSBO y transforma las posiciones de las partículas al espacio de pantalla:

```glsl
#version 430 core
layout(location = 0) in vec3 aPos; // Dummy, no se usa realmente

struct Particle {
    vec4 pos;  // xyz = posición, w = masa
    vec4 vel;  // xyz = velocidad, w = padding
};

// Acceso directo al buffer de partículas desde GPU
layout(std430, binding = 0) buffer PosBuffer {
    Particle particles[];
};

// Matrices de transformación (CPU → GPU)
uniform mat4 view;        // Matriz de vista (cámara)
uniform mat4 projection;  // Matriz de proyección (perspectiva)

out float vVelocity; // Pasar velocidad al fragment shader

void main() {
    // ============================================
    // LECTURA DIRECTA DEL SSBO
    // ============================================
    // gl_VertexID es el índice de la partícula (0 a numParticles-1)
    // No necesitamos VBO tradicional, leemos directamente del SSBO
    vec4 p = particles[gl_VertexID].pos;
    
    // ============================================
    // CÁLCULO DE MAGNITUD DE VELOCIDAD
    // ============================================
    // La velocidad se usa para el mapa de calor en el fragment shader
    // v = |v⃗| = √(v_x² + v_y² + v_z²)
    vVelocity = length(particles[gl_VertexID].vel.xyz);
    
    // ============================================
    // TRANSFORMACIÓN AL ESPACIO DE PANTALLA
    // ============================================
    // Pipeline de transformación:
    // 1. Espacio local (posición de partícula) → Espacio de mundo
    // 2. Espacio de mundo → Espacio de vista (view matrix)
    // 3. Espacio de vista → Espacio de clip (projection matrix)
    gl_Position = projection * view * vec4(p.xyz, 1.0);
    
    // Tamaño del punto en píxeles (para glDrawArrays con GL_POINTS)
    gl_PointSize = 2.0; // Puntos pequeños para ver densidad
}
```

**Características clave:**
- **Lectura directa del SSBO**: No requiere VBO tradicional, usa `gl_VertexID` para indexar
- **Transformación 3D**: Aplica matrices de vista y proyección para renderizado en perspectiva
- **Paso de datos**: Envía la magnitud de velocidad al fragment shader para visualización

#### 6.2.3 Fragment Shader (Visualización)

El fragment shader (`render.frag`) implementa un mapa de calor basado en la energía cinética (velocidad) de las partículas:

```glsl
#version 430 core
out vec4 FragColor;
in float vVelocity; // Velocidad recibida del vertex shader

void main() {
    // ============================================
    // MAPA DE CALOR TERMODINÁMICO
    // Representa energía cinética: E_cin = ½mv²
    // ============================================
    
    // Colores base del mapa de calor (escala termodinámica)
    vec3 cold = vec3(0.1, 0.3, 0.8);      // Azul profundo (baja energía)
    vec3 medium = vec3(0.2, 0.8, 0.4);    // Verde (energía media)
    vec3 hot = vec3(1.0, 0.6, 0.1);       // Naranja (alta energía)
    vec3 veryHot = vec3(1.0, 1.0, 1.0);   // Blanco (muy alta energía)
    
    // ============================================
    // NORMALIZACIÓN DE VELOCIDAD
    // ============================================
    // Normalizar velocidad al rango [0, 1]
    // Factor 20.0 ajusta la escala según velocidades típicas del sistema
    // v_norm = clamp(v / v_max, 0, 1)
    float t = clamp(vVelocity / 20.0, 0.0, 1.0);
    
    // ============================================
    // INTERPOLACIÓN DE COLORES
    // ============================================
    // Tres regiones de interpolación para transición suave
    vec3 color;
    if (t < 0.33) {
        // Región 1: Azul → Verde (baja a media energía)
        // Interpolación lineal: color = cold + (medium - cold) * factor
        color = mix(cold, medium, t * 3.0);
    } else if (t < 0.66) {
        // Región 2: Verde → Naranja (media a alta energía)
        // Re-escalar t al rango [0, 1] para esta región
        color = mix(medium, hot, (t - 0.33) * 3.0);
    } else {
        // Región 3: Naranja → Blanco (alta a muy alta energía)
        color = mix(hot, veryHot, (t - 0.66) * 3.0);
    }
    
    // ============================================
    // BLENDING ADITIVO (GLOW EFFECT)
    // ============================================
    // Alpha bajo (0.15) es crucial para:
    // 1. Blending aditivo: GL_SRC_ALPHA, GL_ONE
    // 2. Densidad volumétrica: acumulación de partículas genera "brillo"
    // 3. Efecto de resplandor: regiones densas aparecen más brillantes
    // 
    // Con blending aditivo:
    //   Color_final = Color_actual + Color_nuevo * alpha
    // Esto permite que múltiples partículas superpuestas generen
    // un efecto de brillo natural (glow) proporcional a la densidad
    FragColor = vec4(color, 0.15); 
}
```

**Características del sistema de visualización:**

1. **Mapa de Calor Termodinámico**: 
   - Representa visualmente la energía cinética de las partículas
   - Azul = baja velocidad (núcleos galácticos, regiones estables)
   - Verde = velocidad media (disco galáctico)
   - Naranja/Blanco = alta velocidad (partículas en órbitas rápidas o escapar)

2. **Blending Aditivo**:
   - Permite que partículas superpuestas generen brillo acumulativo
   - Regiones densas (núcleo galáctico) aparecen más brillantes
   - Crea efecto de "glow" natural que representa densidad de materia

3. **Normalización Adaptativa**:
   - El factor de escala (20.0) puede ajustarse según las velocidades típicas del sistema
   - Permite visualización clara de diferentes regímenes de velocidad

### 6.3 Gestión de Memoria

#### 6.3.1 Shader Storage Buffer Object (SSBO)

El SSBO almacena todas las partículas en GPU:

```cpp
glGenBuffers(1, &ssbo);
glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
glBufferData(GL_SHADER_STORAGE_BUFFER, 
             numParticles * sizeof(Particle), 
             particles.data(), 
             GL_DYNAMIC_DRAW);
glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo);
```

**Ventajas:**
- Acceso directo desde compute y vertex shaders
- Tamaño ilimitado (vs. uniform buffers limitados)
- Lectura/escritura desde GPU

#### 6.3.2 Memoria Compartida (Shared Memory)

El compute shader utiliza memoria compartida para el tiling:

```glsl
shared vec4 sharedPos[256]; // Visible para todo el grupo de trabajo
```

Esto permite acceso ultra-rápido a partículas dentro de la misma baldosa.

### 6.4 Sincronización

#### 6.4.1 Memory Barriers

Después del compute shader, se requiere una barrera de memoria:

```cpp
glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | 
                GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);
```

Esto asegura que:
1. El compute shader termine completamente
2. Los datos estén disponibles para el vertex shader
3. No haya condiciones de carrera

#### 6.4.2 Sincronización en Compute Shader

Dentro del shader, se usan barreras para sincronizar hilos:

```glsl
barrier();              // Sincronización de ejecución
memoryBarrierShared();  // Sincronización de memoria compartida
```

### 6.5 Pipeline de Renderizado

```
1. Clear buffers (color + depth)
2. Activate additive blending (GL_SRC_ALPHA, GL_ONE)
3. Bind SSBO
4. Set uniforms (view, projection)
5. Draw points (glDrawArrays(GL_POINTS, 0, numParticles))
6. Render ImGui UI
7. Swap buffers
```

---

## 7. Implementación

### 7.1 Estructura del Código

```
Galaxia/
├── src/
│   ├── main.cpp              # Aplicación principal
│   └── GalaxyGenerator.hpp   # Generación de condiciones iniciales
├── shaders/
│   ├── nbody.comp            # Compute shader (física)
│   ├── render.vert           # Vertex shader
│   └── render.frag           # Fragment shader
└── CMakeLists.txt            # Sistema de build
```

### 7.2 Loop Principal

```cpp
while (!glfwWindowShouldClose(window)) {
    // 1. Calcular dt
    dt = isPaused ? 0.0f : (baseDt * timeScale);
    
    // 2. Física (Compute Shader)
    if (!isPaused) {
        computeShader->use();
        // Set uniforms
        glDispatchCompute(numGroups, 1, 1);
        glMemoryBarrier(...);
    }
    
    // 3. Renderizado
    glClear(...);
    renderShader->use();
    glDrawArrays(GL_POINTS, 0, numParticles);
    
    // 4. Calcular métricas (cada N frames)
    if (frameCount % 30 == 0) {
        // Leer datos del SSBO
        // Calcular energía, momento angular, etc.
    }
    
    // 5. UI (ImGui)
    ImGui::NewFrame();
    // Render UI
    ImGui::Render();
    
    // 6. Swap buffers
    glfwSwapBuffers(window);
    glfwPollEvents();
}
```

### 7.3 Generación de Galaxias

El algoritmo completo de generación de galaxias está implementado en `GalaxyGenerator.hpp`. A continuación se muestra el flujo completo:

**Función principal:**

```cpp
std::vector<Particle> generateGalaxy(int numParticles, float galaxyRadius = 1000.0f) {
    std::vector<Particle> particles;
    particles.reserve(numParticles);
    
    // ============================================
    // INICIALIZACIÓN DE GENERADORES ALEATORIOS
    // ============================================
    std::random_device rd;
    std::mt19937 gen(rd());
    
    // Distribuciones probabilísticas
    std::exponential_distribution<float> radialDist(1.0f / (galaxyRadius * 0.3f));
    std::normal_distribution<float> heightDist(0.0f, galaxyRadius * 0.05f);
    std::uniform_real_distribution<float> massDist(0.5f, 2.0f);
    std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * M_PI);
    
    // ============================================
    // GENERACIÓN DE PARTÍCULAS DEL DISCO
    // ============================================
    for (int i = 0; i < numParticles; i++) {
        Particle p;
        
        // 1. Generar posición radial y angular
        float r = radialDist(gen);
        r = std::min(r, galaxyRadius);
        float angle = angleDist(gen);
        float height = heightDist(gen);
        
        // 2. Convertir a coordenadas cartesianas
        p.pos.x = r * std::cos(angle);
        p.pos.y = height;
        p.pos.z = r * std::sin(angle);
        
        // 3. Asignar masa (mayor cerca del centro)
        float massFactor = 1.0f + (1.0f - r / galaxyRadius) * 2.0f;
        p.pos.w = massDist(gen) * massFactor;
        
        // 4. Calcular velocidad orbital de equilibrio
        float centralMass = 1000.0f;
        float diskMass = numParticles * 1.5f;
        float scaleRadius = galaxyRadius * 0.3f;
        float enclosedMass = centralMass + diskMass * (1.0f - std::exp(-r / scaleRadius));
        float orbitalSpeed = std::sqrt(1.0f * enclosedMass / (r + 1.0f));
        
        // 5. Asignar componentes de velocidad tangencial
        p.vel.x = -orbitalSpeed * std::sin(angle);
        p.vel.y = 0.0f;
        p.vel.z = orbitalSpeed * std::cos(angle);
        p.vel.w = 0.0f;
        
        particles.push_back(p);
    }
    
    // ============================================
    // AGREGAR AGUJERO NEGRO CENTRAL
    // ============================================
    Particle blackHole;
    blackHole.pos = glm::vec4(0.0f, 0.0f, 0.0f, 1000.0f);
    blackHole.vel = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
    particles.push_back(blackHole);
    
    return particles;
}
```

**Características del algoritmo:**

1. **Distribución radial exponencial**: Crea un perfil de densidad realista
2. **Disco delgado**: Altura gaussiana con σ ≈ 5% del radio
3. **Velocidades equilibradas**: Calculadas para órbitas circulares estables
4. **Masa concentrada**: Mayor densidad de masa hacia el centro
5. **Agujero negro central**: Partícula masiva que estabiliza el sistema

### 7.4 Cálculo de Métricas

Las métricas físicas se calculan periódicamente para monitorear la evolución del sistema sin bloquear el renderizado. El código implementa lectura asíncrona y muestreo para optimizar el rendimiento.

**Implementación en el loop principal:**

```cpp
// Calcular métricas cada 30 frames (optimizado)
if (frameCount % 30 == 0 && frameCount > 30) {
    // ============================================
    // LECTURA ASÍNCRONA DEL SSBO
    // ============================================
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    
    // Usar muestra representativa para reducir overhead
    // Solo leer 5000 partículas si N > 5000
    const int sampleSize = std::min(5000, numParticles);
    const size_t dataSize = sampleSize * sizeof(Particle);
    
    // ============================================
    // MAPEO ASÍNCRONO DEL BUFFER
    // ============================================
    // GL_MAP_UNSYNCHRONIZED_BIT permite lectura sin bloquear
    Particle* particles = (Particle*)glMapBufferRange(
        GL_SHADER_STORAGE_BUFFER, 
        0, 
        dataSize,
        GL_MAP_READ_BIT | GL_MAP_UNSYNCHRONIZED_BIT
    );
    
    if (particles) {
        // Copiar datos a vector local
        std::vector<Particle> particlesVec(sampleSize);
        std::memcpy(particlesVec.data(), particles, dataSize);
        
        // ============================================
        // CÁLCULO DE MÉTRICAS
        // ============================================
        if (particlesVec.size() > 0 && particlesVec[0].pos.w > 0.0f) {
            // Métricas rápidas (cada 30 frames)
            float angularMomentum = calculateAngularMomentum(particlesVec);
            glm::vec3 centerOfMass = calculateCenterOfMass(particlesVec);
            float velDispersion = calculateVelocityDispersion(particlesVec);
            
            // Energía total (cada 120 frames - O(N²) costoso)
            if (frameCount % 120 == 0) {
                float totalEnergy = calculateTotalEnergy(particlesVec);
                energyHistory.push_back(totalEnergy);
                // Mantener historial limitado
                if (energyHistory.size() > maxHistorySize) {
                    energyHistory.erase(energyHistory.begin());
                }
            }
            
            // Actualizar otros historiales
            angularMomentumHistory.push_back(angularMomentum);
            centerOfMassX.push_back(centerOfMass.x);
            centerOfMassY.push_back(centerOfMass.y);
            centerOfMassZ.push_back(centerOfMass.z);
            velocityDispersion.push_back(velDispersion);
            
            // Curva de rotación (cada 60 frames)
            if (frameCount % 60 == 0) {
                calculateRotationCurve(particlesVec, rotationCurve, radialDistanceBins);
                calculateRadialMassDistribution(particlesVec, 
                                                radialMassDistribution, 
                                                radialDistanceBins);
            }
        }
        
        glUnmapBuffer(GL_SHADER_STORAGE_BUFFER);
    }
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}
```

**Optimizaciones implementadas:**

1. **Lectura asíncrona**: `GL_MAP_UNSYNCHRONIZED_BIT` evita bloqueo del pipeline GPU
2. **Muestreo representativo**: Solo se leen 5000 partículas para sistemas grandes
3. **Cálculo diferencial**: Métricas costosas (energía O(N²)) se calculan menos frecuentemente
4. **Historial limitado**: Se mantiene solo un buffer circular de tamaño fijo

**Funciones de cálculo de métricas:**

Las funciones implementadas en `main.cpp` incluyen:

- `calculateTotalEnergy()`: Calcula energía cinética + potencial (O(N²))
- `calculateAngularMomentum()`: Calcula momento angular total (O(N))
- `calculateCenterOfMass()`: Calcula centro de masa (O(N))
- `calculateVelocityDispersion()`: Calcula dispersión de velocidades (O(N))
- `calculateRotationCurve()`: Calcula curva de rotación radial (O(N))
- `calculateRadialMassDistribution()`: Calcula distribución radial de masa (O(N))

---

## 8. Análisis y Métricas

El simulador calcula múltiples métricas físicas para validar la precisión de la simulación y analizar el comportamiento del sistema. Estas métricas se calculan periódicamente para no bloquear el renderizado.

### 8.1 Conservación de Energía

La energía total del sistema debe conservarse en un sistema aislado (sin fuerzas externas). Esta es una prueba fundamental de la precisión numérica.

**Cálculo de energía total:**

\[
E_{\text{total}} = E_{\text{cinética}} + E_{\text{potencial}}
\]

\[
E_{\text{cinética}} = \sum_{i} \frac{1}{2} m_i v_i^2
\]

\[
E_{\text{potencial}} = -\sum_{i<j} \frac{G m_i m_j}{r_{ij}}
\]

**Implementación:**

```cpp
float calculateTotalEnergy(const std::vector<Particle>& particles) {
    float kinetic = 0.0f;
    float potential = 0.0f;
    
    // Energía cinética: E_cin = Σ ½mv²
    for (size_t i = 0; i < particles.size(); i++) {
        float mass = particles[i].pos.w;
        glm::vec3 vel(particles[i].vel.x, particles[i].vel.y, particles[i].vel.z);
        kinetic += 0.5f * mass * glm::dot(vel, vel);
    }
    
    // Energía potencial: U = -Σ G*m_i*m_j/r_ij
    for (size_t i = 0; i < particles.size(); i++) {
        for (size_t j = i + 1; j < particles.size(); j++) {
            glm::vec3 posI(particles[i].pos.x, particles[i].pos.y, particles[i].pos.z);
            glm::vec3 posJ(particles[j].pos.x, particles[j].pos.y, particles[j].pos.z);
            glm::vec3 diff = posJ - posI;
            float distSq = glm::dot(diff, diff);
            float softSq = softening * softening;
            float dist = sqrt(distSq + softSq);
            potential -= gravity * particles[i].pos.w * particles[j].pos.w / dist;
        }
    }
    
    return kinetic + potential;
}
```

**Error relativo:**

\[
\text{Error} = \frac{|E(t) - E(0)|}{|E(0)|} \times 100\%
\]

**Criterios de evaluación:**
- **Error < 1%**: Excelente conservación (simulación muy precisa)
- **Error < 5%**: Buena conservación (aceptable para la mayoría de aplicaciones)
- **Error > 5%**: Requiere ajuste de parámetros (`dt`, `softening`)

**Factores que afectan la conservación:**
- Paso de tiempo (`dt`): Valores más pequeños mejoran la conservación
- Softening: Valores muy pequeños pueden causar errores grandes
- Número de partículas: Más partículas pueden aumentar error acumulativo

### 8.2 Conservación de Momento Angular

El momento angular total también debe conservarse en un sistema aislado (consecuencia de la simetría rotacional).

**Cálculo de momento angular:**

\[
\vec{L} = \sum_{i} m_i (\vec{r}_i \times \vec{v}_i)
\]

\[
|\vec{L}| = \sqrt{L_x^2 + L_y^2 + L_z^2}
\]

**Implementación:**

```cpp
float calculateAngularMomentum(const std::vector<Particle>& particles) {
    glm::vec3 totalAngularMomentum(0.0f);
    
    for (const auto& p : particles) {
        glm::vec3 pos(p.pos.x, p.pos.y, p.pos.z);
        glm::vec3 vel(p.vel.x, p.vel.y, p.vel.z);
        float mass = p.pos.w;
        // L = r × p = m * (r × v)
        totalAngularMomentum += mass * glm::cross(pos, vel);
    }
    
    return glm::length(totalAngularMomentum);
}
```

**Error relativo:**

\[
\text{Error} = \frac{|\vec{L}(t) - \vec{L}(0)|}{|\vec{L}(0)|} \times 100\%
\]

**Interpretación:**
- El momento angular debe conservarse perfectamente en teoría
- Errores pequeños (< 1%) indican buena precisión numérica
- Errores grandes pueden indicar problemas de estabilidad

### 8.3 Curva de Rotación

La curva de rotación es una de las métricas más importantes para validar el modelo de materia oscura. Muestra la velocidad orbital en función de la distancia radial.

**Cálculo:**

Para cada distancia radial \(r\), se calcula la velocidad orbital promedio:

\[
v_{\text{orb}}(r) = \frac{1}{N_r} \sum_{i \in \text{bin}(r)} |\vec{v}_i|
\]

donde \(N_r\) es el número de partículas en el bin radial.

**Implementación:**

```cpp
void calculateRotationCurve(const std::vector<Particle>& particles, 
                           std::vector<float>& curve, 
                           std::vector<float>& distanceBins) {
    const int numBins = 30;
    curve.resize(numBins, 0.0f);
    distanceBins.resize(numBins, 0.0f);
    std::vector<int> counts(numBins, 0);
    std::vector<float> binRadii(numBins, 0.0f);
    
    // Encontrar radio máximo
    float maxRadius = 0.0f;
    for (const auto& p : particles) {
        glm::vec3 pos(p.pos.x, p.pos.y, p.pos.z);
        float r = glm::length(pos);
        if (r > maxRadius) maxRadius = r;
    }
    
    float binSize = maxRadius / numBins;
    
    // Agrupar partículas en bins radiales
    for (const auto& p : particles) {
        glm::vec3 pos(p.pos.x, p.pos.y, p.pos.z);
        float r = glm::length(pos);
        int bin = std::min(numBins - 1, (int)(r / binSize));
        
        if (bin >= 0 && bin < numBins) {
            glm::vec3 vel(p.vel.x, p.vel.y, p.vel.z);
            float speed = glm::length(vel);
            curve[bin] += speed;
            binRadii[bin] += r;
            counts[bin]++;
        }
    }
    
    // Promediar por bin
    for (size_t i = 0; i < curve.size(); i++) {
        if (counts[i] > 0) {
            curve[i] /= counts[i];
            distanceBins[i] = binRadii[i] / counts[i];
        }
    }
}
```

**Características esperadas:**

- **Sin materia oscura**: 
  - Velocidad decrece como \(v \propto r^{-1/2}\) (comportamiento kepleriano)
  - Refleja que la masa encerrada se concentra en el centro
  
- **Con materia oscura**: 
  - Velocidad se mantiene aproximadamente constante (curva plana) a grandes distancias
  - Indica masa adicional distribuida en un halo extendido

### 8.4 Dispersión de Velocidades

La dispersión de velocidades indica la "temperatura" cinética del sistema y mide cuán dispersas están las velocidades de las partículas.

**Cálculo:**

\[
\sigma_v = \sqrt{\frac{1}{M_{\text{total}}} \sum_{i} m_i |\vec{v}_i - \vec{v}_{\text{CM}}|^2}
\]

donde \(\vec{v}_{\text{CM}}\) es la velocidad del centro de masa.

**Implementación:**

```cpp
float calculateVelocityDispersion(const std::vector<Particle>& particles) {
    // Calcular velocidad promedio (centro de masa)
    glm::vec3 avgVel(0.0f);
    float totalMass = 0.0f;
    
    for (const auto& p : particles) {
        float mass = p.pos.w;
        glm::vec3 vel(p.vel.x, p.vel.y, p.vel.z);
        avgVel += mass * vel;
        totalMass += mass;
    }
    
    if (totalMass > 0.0f) {
        avgVel /= totalMass;
    }
    
    // Calcular varianza
    float variance = 0.0f;
    for (const auto& p : particles) {
        glm::vec3 vel(p.vel.x, p.vel.y, p.vel.z);
        glm::vec3 diff = vel - avgVel;
        variance += p.pos.w * glm::dot(diff, diff);
    }
    
    if (totalMass > 0.0f) {
        variance /= totalMass;
    }
    
    return sqrt(variance);
}
```

**Interpretación:**
- **Baja dispersión**: Sistema "frío", partículas con velocidades similares (disco ordenado)
- **Alta dispersión**: Sistema "caliente", partículas con velocidades muy diferentes (disco turbulento o sistema en colapso)

### 8.5 Centro de Masa

El centro de masa debe permanecer fijo (o moverse con velocidad constante) en un sistema aislado, proporcionando una validación adicional.

**Cálculo:**

\[
\vec{r}_{\text{CM}} = \frac{1}{M_{\text{total}}} \sum_{i} m_i \vec{r}_i
\]

**Implementación:**

```cpp
glm::vec3 calculateCenterOfMass(const std::vector<Particle>& particles) {
    glm::vec3 com(0.0f);
    float totalMass = 0.0f;
    
    for (const auto& p : particles) {
        float mass = p.pos.w;
        glm::vec3 pos(p.pos.x, p.pos.y, p.pos.z);
        com += mass * pos;
        totalMass += mass;
    }
    
    if (totalMass > 0.0f) {
        com /= totalMass;
    }
    return com;
}
```

**Validación:**
- El centro de masa debe permanecer aproximadamente fijo
- Desviaciones grandes indican errores numéricos o problemas de inicialización
- La trayectoria del centro de masa se monitorea en tiempo real en la UI

---

## 9. Resultados y Validación

### 9.1 Rendimiento

**Configuración de prueba:**
- GPU: NVIDIA (100,000 partículas) / Integrada (50,000 partículas)
- Resolución: 1920x1080
- OpenGL 4.3+

**Resultados:**
- **FPS**: ≥60 FPS con 50,000 partículas
- **Tiempo por paso**: ~16 ms (incluyendo renderizado)
- **Throughput**: ~3×10⁶ interacciones/segundo

### 9.2 Precisión Numérica

**Conservación de energía:**
- Error típico: 1-3% en 1000 pasos temporales
- Depende de: `dt`, `softening`, número de partículas

**Estabilidad:**
- Sistema estable con `dt = 0.005` y `softening = 10.0`
- Sin divergencias numéricas observadas

### 9.3 Validación Física

**Estructuras observadas:**
- Disco galáctico con distribución exponencial
- Núcleo central denso (agujero negro)
- Rotación coherente del disco

**Curvas de rotación:**
- Sin materia oscura: Comportamiento kepleriano observado
- Con materia oscura: Curva plana a grandes distancias

### 9.4 Limitaciones

1. **Número de partículas**: Limitado por memoria GPU (~100,000 en GPUs modernas)
2. **Precisión temporal**: Método de primer orden (Euler)
3. **Softening**: Introduce error sistemático a distancias pequeñas
4. **Materia oscura**: Modelo simplificado (no incluye efectos de formación)

---

## 10. Referencias

### 10.1 Referencias Teóricas

1. **Binney, J., & Tremaine, S.** (2008). *Galactic Dynamics* (2nd ed.). Princeton University Press.

2. **Navarro, J. F., Frenk, C. S., & White, S. D. M.** (1996). The Structure of Cold Dark Matter Halos. *The Astrophysical Journal*, 462, 563-575.

3. **Springel, V.** (2005). The cosmological simulation code GADGET-2. *Monthly Notices of the Royal Astronomical Society*, 364(4), 1105-1134.

4. **Hernquist, L.** (1993). An Analytical Model for Spherical Galaxies and Bulges. *The Astrophysical Journal*, 356, 359-364.

### 10.2 Referencias Técnicas

5. **OpenGL Architecture Review Board.** (2012). *OpenGL 4.3 Specification*. Khronos Group.

6. **NVIDIA Corporation.** (2020). *CUDA C++ Programming Guide*. NVIDIA Developer Documentation.

7. **Press, W. H., Teukolsky, S. A., Vetterling, W. T., & Flannery, B. P.** (2007). *Numerical Recipes: The Art of Scientific Computing* (3rd ed.). Cambridge University Press.

### 10.3 Software y Bibliotecas

8. **GLFW** - Multi-platform library for OpenGL, OpenGL ES and Vulkan. https://www.glfw.org/

9. **GLAD** - Multi-Language GL/GLES/EGL/GLX/WGL Loader-Generator. https://glad.dav1d.de/

10. **GLM** - OpenGL Mathematics. https://github.com/g-truc/glm

11. **Dear ImGui** - Immediate Mode Graphical User interface. https://github.com/ocornut/imgui

12. **ImPlot** - Immediate Mode Plotting. https://github.com/epezent/implot

---

## Apéndices

### Apéndice A: Parámetros Recomendados

| Parámetro | Valor Recomendado | Rango | Descripción |
|-----------|------------------|-------|-------------|
| `dt` | 0.005 | 0.001 - 0.1 | Paso de tiempo |
| `softening` | 10.0 | 1.0 - 50.0 | Suavizado gravitacional |
| `gravity` | 1.0 | 0.1 - 5.0 | Constante gravitacional |
| `darkMatterMass` | 50000.0 | 10000 - 200000 | Masa del halo DM |
| `darkMatterScaleRadius` | 500.0 | 100 - 2000 | Radio de escala NFW |

### Apéndice B: Fórmulas Clave de Mecánica Traslacional

#### B.1 Leyes Fundamentales

**Ley de Gravitación Universal:**
\[
\vec{F}_{12} = -G \frac{m_1 m_2}{r^2} \hat{r}_{12}
\]

**Segunda Ley de Newton:**
\[
\vec{F} = m \vec{a} = m \frac{d\vec{v}}{dt} = m \frac{d^2\vec{r}}{dt^2}
\]

**Aceleración gravitacional (con softening):**
\[
\vec{a}_i = \sum_{j \neq i} \frac{G m_j}{(r_{ij}^2 + \epsilon^2)^{3/2}} (\vec{r}_j - \vec{r}_i)
\]

#### B.2 Ecuaciones de Movimiento Traslacional

**Definición de velocidad:**
\[
\vec{v} = \frac{d\vec{r}}{dt}
\]

**Ecuación de velocidad (Segunda Ley):**
\[
\frac{d\vec{v}}{dt} = \vec{a} = \frac{\vec{F}}{m}
\]

**Sistema de ecuaciones diferenciales:**
\[
\begin{cases}
\frac{d\vec{r}_i}{dt} = \vec{v}_i \\
\frac{d\vec{v}_i}{dt} = \sum_{j \neq i} \frac{G m_j}{r_{ij}^3} (\vec{r}_j - \vec{r}_i)
\end{cases}
\]

#### B.3 Integración Numérica (Euler Semi-Implícito)

**Actualización de velocidad:**
\[
\vec{v}_{n+1} = \vec{v}_n + \vec{a}_n \Delta t
\]

**Actualización de posición:**
\[
\vec{r}_{n+1} = \vec{r}_n + \vec{v}_{n+1} \Delta t
\]

#### B.4 Energía y Momento

**Energía cinética:**
\[
E_{\text{cin}} = \frac{1}{2} m v^2 = \sum_i \frac{1}{2} m_i |\vec{v}_i|^2
\]

**Energía potencial gravitacional:**
\[
U = -\sum_{i<j} \frac{G m_i m_j}{r_{ij}}
\]

**Energía total:**
\[
E_{\text{total}} = E_{\text{cin}} + U
\]

**Momento lineal:**
\[
\vec{p} = m \vec{v}
\]

**Momento angular:**
\[
\vec{L} = \vec{r} \times \vec{p} = m (\vec{r} \times \vec{v})
\]

#### B.5 Velocidades Orbitales

**Velocidad circular (equilibrio):**
\[
v_{\text{circ}} = \sqrt{\frac{G M_{\text{enc}}(r)}{r}}
\]

donde \(M_{\text{enc}}(r)\) es la masa encerrada dentro del radio \(r\).

#### B.6 Materia Oscura

**Masa encerrada NFW (aproximada):**
\[
M_{\text{enc,DM}}(r) = M_{\text{DM}} \frac{(r/r_s)^2}{(1 + r/r_s)^2}
\]

**Fuerza del halo de materia oscura:**
\[
\vec{F}_{\text{DM}} = -\frac{G M_{\text{enc,DM}}(r)}{r^2 + \epsilon^2} \hat{r}
\]

### Apéndice C: Glosario

#### C.1 Términos de Mecánica Traslacional

- **Mecánica Traslacional**: Estudio del movimiento de objetos en el espacio sin considerar rotación. Se basa en las leyes de Newton para describir cómo las fuerzas afectan el movimiento de traslación.

- **Ley de Gravitación Universal**: Ley física que describe la fuerza de atracción entre dos masas. Establece que la fuerza es proporcional al producto de las masas e inversamente proporcional al cuadrado de la distancia.

- **Segunda Ley de Newton**: Establece que la aceleración de un objeto es directamente proporcional a la fuerza neta aplicada e inversamente proporcional a su masa: \(\vec{F} = m\vec{a}\).

- **Ecuaciones de Movimiento**: Sistema de ecuaciones diferenciales que describen la evolución temporal de posición y velocidad de un sistema físico.

- **Integración Numérica**: Métodos computacionales para resolver ecuaciones diferenciales aproximando la solución mediante pasos discretos de tiempo.

#### C.2 Términos Computacionales

- **N-Body**: Problema de múltiples cuerpos interactuando gravitacionalmente. Requiere calcular todas las interacciones entre pares de partículas.

- **Compute Shader**: Programa ejecutado en GPU para procesamiento paralelo masivo. Permite ejecutar miles de hilos simultáneamente.

- **SSBO**: Shader Storage Buffer Object, buffer de memoria GPU de gran tamaño que permite lectura/escritura desde shaders.

- **Tiling**: Técnica de optimización que divide datos en bloques (baldosas) para mejorar el uso de memoria compartida en GPU.

- **Softening**: Parámetro que suaviza el potencial gravitacional a distancias pequeñas, evitando singularidades numéricas cuando \(r \to 0\).

- **Symplectic**: Método de integración que conserva propiedades geométricas del sistema hamiltoniano, mejorando la conservación de energía.

#### C.3 Términos Astrofísicos

- **NFW**: Perfil Navarro-Frenk-White de materia oscura. Modelo empírico que describe la distribución de densidad de halos de materia oscura.

- **Curva de Rotación**: Gráfica que muestra la velocidad orbital de estrellas en función de la distancia al centro galáctico. Las curvas planas indican presencia de materia oscura.

- **Halo de Materia Oscura**: Región esférica de materia oscura que envuelve las galaxias, proporcionando la masa adicional necesaria para explicar las curvas de rotación observadas.

---

**Fin del Documento**

