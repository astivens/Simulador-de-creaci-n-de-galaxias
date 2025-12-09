#!/bin/bash
# Script para ejecutar el simulador usando la GPU NVIDIA

# Cambiar al directorio del proyecto
cd "$(dirname "$0")"

# Método 1: Usar __GLX_VENDOR_LIBRARY_NAME (recomendado)
export __GLX_VENDOR_LIBRARY_NAME=nvidia

# Método 2: Si tienes prime-run instalado, descomenta la siguiente línea:
# prime-run ./build/bin/GalaxySim

# Ejecutar el programa desde build/bin
cd build/bin
./GalaxySim

