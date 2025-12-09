# Simulador de Dinámica Galáctica N-Body

Simulador de física N-Body para galaxias con renderizado GPU usando Compute Shaders.

## Características

- **Mecánica Traslacional**: Implementación de la Ley de Gravitación Universal y Segunda Ley de Newton
- **Renderizado Visual Complejo**: Partículas con mezcla aditiva (glow) y mapas de calor por velocidad
- **Optimización GPU**: 100% Compute Shaders para simular 10,000-50,000 partículas a 60 FPS
- **Visualización de Datos**: Gráficas de energía del sistema y curva de rotación galáctica

## Requisitos

- CMake 3.15 o superior
- Compilador C++17 (GCC, Clang, MSVC)
- OpenGL 4.3 o superior
- GLFW, GLAD, GLM, ImGui (se incluyen como subdirectorios)

## Compilación

1. Clonar las dependencias en `lib/`:
```bash
cd lib
git clone https://github.com/glfw/glfw.git
git clone https://github.com/Dav1dde/glad.git
git clone https://github.com/g-truc/glm.git
git clone https://github.com/ocornut/imgui.git
cd ..
```

2. Compilar el proyecto:
```bash
mkdir build
cd build
cmake ..
make
```

3. Ejecutar:
```bash
cd bin
./GalaxySim
```

**Para usar GPU NVIDIA (si tienes GPU dual):**
```bash
# Opción 1: Usar el script incluido
../run_nvidia.sh

# Opción 2: Manualmente
__GLX_VENDOR_LIBRARY_NAME=nvidia ./GalaxySim

# Opción 3: Si tienes prime-run
prime-run ./GalaxySim
```

El programa verificará automáticamente si está usando NVIDIA al iniciar.

## Controles

- **WASD**: Mover cámara
- **Mouse**: Rotar vista
- **ESC**: Salir

## Parámetros Ajustables

- **Constante G**: Fuerza gravitacional (0.1 - 5.0)
- **Softening**: Parámetro para evitar singularidades (1.0 - 50.0)
- **Delta Time**: Paso de tiempo de la simulación (0.001 - 0.1)

## Estructura del Proyecto

```
Galaxia/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   └── GalaxyGenerator.hpp
├── shaders/
│   ├── nbody.comp      (Compute shader - Física)
│   ├── render.vert     (Vertex shader)
│   └── render.frag     (Fragment shader)
└── lib/                (Dependencias)
```

