# 🔧 Solución al Desplazamiento de la Galaxia

**Problema:** La galaxia se desplaza cuando se adelanta el tiempo (`timeScale > 1.0`)

**Causa:** Falta de conservación del centro de masa y momento lineal debido a:
1. Condiciones iniciales no garantizan centro de masa en reposo
2. No hay corrección del centro de masa durante la simulación
3. Errores numéricos acumulativos cuando `timeScale` es grande

---

## ✅ SOLUCIÓN INMEDIATA

### Paso 1: Corregir Generación de Galaxias

Modificar `src/GalaxyGenerator.hpp` para centrar y anular momento lineal:

```cpp
std::vector<Particle> generateGalaxy(int numParticles, float galaxyRadius = 1000.0f) {
    std::vector<Particle> particles;
    particles.reserve(numParticles);
    
    // ... código existente de generación ...
    // (mantener todo el código actual hasta antes del return)
    
    // DESPUÉS de agregar el agujero negro, ANTES del return:
    
    // ============================================
    // CORRECCIÓN: Centro de Masa y Momento Lineal
    // ============================================
    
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
```

### Paso 2: Agregar Función de Corrección Periódica

En `src/main.cpp`, agregar estas funciones después de `calculateCenterOfMass`:

```cpp
// Calcular velocidad del centro de masa
glm::vec3 calculateCenterOfMassVelocity(const std::vector<Particle>& particles) {
    glm::vec3 totalMomentum(0.0f);
    float totalMass = 0.0f;
    
    for (const auto& p : particles) {
        float mass = p.pos.w;
        glm::vec3 vel(p.vel.x, p.vel.y, p.vel.z);
        totalMomentum += mass * vel;
        totalMass += mass;
    }
    
    if (totalMass > 0.0f) {
        return totalMomentum / totalMass;
    }
    return glm::vec3(0.0f);
}

// Corregir centro de masa y momento lineal
void correctCenterOfMass(std::vector<Particle>& particles) {
    glm::vec3 com = calculateCenterOfMass(particles);
    glm::vec3 comVel = calculateCenterOfMassVelocity(particles);
    
    for (auto& p : particles) {
        p.pos.x -= com.x;
        p.pos.y -= com.y;
        p.pos.z -= com.z;
        p.vel.x -= comVel.x;
        p.vel.y -= comVel.y;
        p.vel.z -= comVel.z;
    }
}
```

### Paso 3: Aplicar Corrección Periódica en el Loop Principal

En `main.cpp`, dentro del loop principal, después del compute shader y antes de calcular métricas:

```cpp
// Después de la barrera de memoria del compute shader, agregar:

// CORRECCIÓN PERIÓDICA DEL CENTRO DE MASA (cada 60 frames)
if (frameCount % 60 == 0 && frameCount > 30) {
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    std::vector<Particle> allParticles(numParticles);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, 
                      numParticles * sizeof(Particle), 
                      allParticles.data());
    
    // Aplicar corrección
    correctCenterOfMass(allParticles);
    
    // Escribir de vuelta al buffer
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                   numParticles * sizeof(Particle),
                   allParticles.data());
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}
```

### Paso 4: Agregar Variable para Controlar Corrección

Agregar en las variables globales (junto con `darkMatterEnabled`, etc.):

```cpp
bool enableCenterOfMassCorrection = true; // Control de corrección
int correctionInterval = 60; // Frames entre correcciones
```

Y en la UI de ImGui, agregar un checkbox para activar/desactivar:

```cpp
// En la sección de "Parámetros Físicos"
ImGui::Checkbox("Corrección Centro de Masa", &enableCenterOfMassCorrection);
if (enableCenterOfMassCorrection) {
    ImGui::SliderInt("Intervalo Corrección (frames)", &correctionInterval, 10, 300);
}
```

---

## 📊 AGREGAR GRÁFICA DE DESPLAZAMIENTO

Para monitorear el desplazamiento, agregar en la pestaña "Métricas":

```cpp
// Agregar variables globales
std::vector<float> centerOfMassDrift; // Distancia del CM al origen

// En el cálculo de métricas, agregar:
if (!centerOfMassX.empty()) {
    glm::vec3 currentCM(centerOfMassX.back(), centerOfMassY.back(), centerOfMassZ.back());
    float drift = glm::length(currentCM);
    centerOfMassDrift.push_back(drift);
    if (centerOfMassDrift.size() > maxHistorySize) {
        centerOfMassDrift.erase(centerOfMassDrift.begin());
    }
}

// En ImGui, agregar gráfica:
if (!centerOfMassDrift.empty()) {
    if (ImPlot::BeginPlot("Desplazamiento Centro de Masa", ImVec2(-1, 180))) {
        ImPlot::SetupAxes("Tiempo (frames)", "||R_CM||", 
                         ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
        ImPlot::PlotLine("Desplazamiento", centerOfMassDrift.data(), centerOfMassDrift.size());
        
        // Línea de referencia en 0
        float zeroLine[2] = {0.0f, 0.0f};
        float xRange[2] = {0.0f, (float)centerOfMassDrift.size()};
        ImPlot::PlotLine("Referencia", xRange, zeroLine, 2);
        
        ImPlot::EndPlot();
    }
    ImGui::Text("Desplazamiento actual: %.3f", centerOfMassDrift.back());
    if (centerOfMassDrift.back() > 10.0f) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), 
                          "⚠ ADVERTENCIA: Desplazamiento grande");
    }
}
```

---

## 🎯 MEJORAS ADICIONALES PARA MAYOR ESTABILIDAD

### 1. Limitar Escala de Tiempo

Cuando `timeScale` es muy grande, los errores se amplifican. Agregar límite dinámico:

```cpp
// Al ajustar timeScale, limitar según dt base
float maxTimeScale = 0.01f / baseDt; // Evitar dt efectivo > 0.01
timeScale = std::min(timeScale, maxTimeScale);

// O mejor: ajustar dt base cuando timeScale es grande
if (timeScale > 5.0f) {
    // Reducir dt base para mantener estabilidad
    baseDt = std::max(baseDt * 0.8f, 0.001f);
}
```

### 2. Corrección Suave (Opcional)

En lugar de corrección abrupta, hacer corrección gradual:

```cpp
void smoothCorrectCenterOfMass(std::vector<Particle>& particles, float factor = 0.1f) {
    glm::vec3 com = calculateCenterOfMass(particles);
    glm::vec3 comVel = calculateCenterOfMassVelocity(particles);
    
    // Aplicar corrección gradual (factor pequeño = corrección suave)
    for (auto& p : particles) {
        p.pos.x -= com.x * factor;
        p.pos.y -= com.y * factor;
        p.pos.z -= com.z * factor;
        p.vel.x -= comVel.x * factor;
        p.vel.y -= comVel.y * factor;
        p.vel.z -= comVel.z * factor;
    }
}
```

### 3. Verificar Momento Lineal

Agregar función para verificar conservación:

```cpp
float calculateTotalMomentum(const std::vector<Particle>& particles) {
    glm::vec3 totalMomentum(0.0f);
    for (const auto& p : particles) {
        totalMomentum += glm::vec3(p.vel.x, p.vel.y, p.vel.z) * p.pos.w;
    }
    return glm::length(totalMomentum);
}

// En métricas, mostrar:
float totalMomentum = calculateTotalMomentum(particlesVec);
ImGui::Text("Momento lineal total: %.6f (debe ser ~0)", totalMomentum);
```

---

## 📋 CHECKLIST DE IMPLEMENTACIÓN

- [ ] **Modificar `GalaxyGenerator.hpp`**
  - [ ] Agregar corrección de centro de masa al final de `generateGalaxy()`
  - [ ] Incluir `#include <glm/glm.hpp>` si no está

- [ ] **Agregar funciones en `main.cpp`**
  - [ ] `calculateCenterOfMassVelocity()`
  - [ ] `correctCenterOfMass()`
  - [ ] `calculateTotalMomentum()` (opcional)

- [ ] **Modificar loop principal**
  - [ ] Agregar corrección periódica después del compute shader
  - [ ] Agregar variables de control (`enableCenterOfMassCorrection`)

- [ ] **Agregar en UI**
  - [ ] Checkbox para activar/desactivar corrección
  - [ ] Slider para intervalo de corrección
  - [ ] Gráfica de desplazamiento del centro de masa
  - [ ] Indicador de momento lineal total

- [ ] **Pruebas**
  - [ ] Verificar que galaxia no se desplaza con `timeScale = 1.0`
  - [ ] Verificar que galaxia no se desplaza con `timeScale = 10.0`
  - [ ] Monitorear gráfica de desplazamiento
  - [ ] Verificar que corrección periódica funciona

---

## ⚠️ NOTAS IMPORTANTES

1. **Corrección muy frecuente puede afectar la física**
   - Usar intervalo de 60-120 frames
   - O usar corrección suave con factor pequeño

2. **La corrección es necesaria por errores numéricos**
   - Es normal que el centro de masa se desplace ligeramente
   - La corrección periódica es una práctica común en simulaciones N-Body

3. **Con escala de tiempo grande, puede necesitarse más corrección**
   - Considerar reducir intervalo cuando `timeScale > 5.0`

4. **El costo computacional es bajo**
   - Solo se lee/escribe el buffer cada N frames
   - No afecta significativamente el rendimiento

---

## 🚀 RESULTADO ESPERADO

Después de implementar estas correcciones:

✅ La galaxia permanece centrada en el origen  
✅ No hay desplazamiento cuando `timeScale > 1.0`  
✅ El momento lineal total permanece cerca de cero  
✅ Mejor estabilidad numérica a largo plazo  
✅ Gráfica de desplazamiento muestra valores pequeños (< 1.0)

---

**Prioridad:** 🔴 **ALTA** - Soluciona problema crítico de desplazamiento

