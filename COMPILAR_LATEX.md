# Instrucciones para Compilar el Artículo LaTeX

## Requisitos

Para compilar el documento LaTeX necesitas tener instalado:

1. **Distribución LaTeX:**
   - **Linux:** TeX Live (recomendado)
   ```bash
   sudo pacman -S texlive-most texlive-lang  # Arch Linux
   sudo apt-get install texlive-full        # Debian/Ubuntu
   ```
   
   - **Windows:** MiKTeX o TeX Live
   - **macOS:** MacTeX

2. **Paquetes necesarios:**
   El documento requiere los siguientes paquetes (normalmente incluidos en distribuciones completas):
   - `amsmath`, `amsfonts`, `amssymb`
   - `graphicx`
   - `hyperref`
   - `listings`
   - `xcolor`
   - `booktabs`
   - `float`
   - `geometry`
   - `siunitx`
   - `babel` (con opción spanish,english)

## Compilación

### Método 1: Compilación Simple (PDFLaTeX)

```bash
pdflatex ARTICULO_CIENTIFICO.tex
pdflatex ARTICULO_CIENTIFICO.tex  # Ejecutar dos veces para referencias
```

**Nota:** Ejecutar dos veces es necesario para resolver referencias cruzadas correctamente.

### Método 2: Compilación con BibTeX (si agregas bibliografía externa)

```bash
pdflatex ARTICULO_CIENTIFICO.tex
bibtex ARTICULO_CIENTIFICO
pdflatex ARTICULO_CIENTIFICO.tex
pdflatex ARTICULO_CIENTIFICO.tex
```

### Método 3: Script de Compilación Automática

Crear un script `compile.sh`:

```bash
#!/bin/bash
pdflatex ARTICULO_CIENTIFICO.tex
pdflatex ARTICULO_CIENTIFICO.tex
rm -f *.aux *.log *.out *.toc
echo "Compilación completa. PDF generado: ARTICULO_CIENTIFICO.pdf"
```

Hacer ejecutable:
```bash
chmod +x compile.sh
./compile.sh
```

### Método 4: Usando Makefile

Crear un `Makefile`:

```makefile
LATEX=pdflatex
TEXFILE=ARTICULO_CIENTIFICO.tex
PDFFILE=$(TEXFILE:.tex=.pdf)

all: $(PDFFILE)

$(PDFFILE): $(TEXFILE)
	$(LATEX) $(TEXFILE)
	$(LATEX) $(TEXFILE)

clean:
	rm -f *.aux *.log *.out *.toc *.bbl *.blg *.nav *.snm

.PHONY: all clean
```

Compilar:
```bash
make
```

Limpiar archivos auxiliares:
```bash
make clean
```

## Personalización

### Agregar tu Información

Antes de compilar, edita las siguientes líneas en `ARTICULO_CIENTIFICO.tex`:

1. **Autor:**
```latex
\author{[Tu Nombre]\\
\small [Tu Afiliación]\\
\small \texttt{[tu.email@ejemplo.com]}}
```

2. **Título del PDF:**
```latex
pdfauthor={[Tu Nombre]},
```

### Agregar Figuras

Para agregar figuras, usa:

```latex
\begin{figure}[H]
\centering
\includegraphics[width=0.8\textwidth]{nombre_figura.png}
\caption{Descripción de la figura}
\label{fig:nombre}
\end{figure}
```

Y referencia con:
```latex
Como se muestra en la Figura~\ref{fig:nombre}
```

### Agregar Tablas

Las tablas ya están incluidas usando el formato `booktabs`. Para agregar más:

```latex
\begin{table}[H]
\centering
\caption{Título de la tabla}
\label{tab:nombre}
\begin{tabular}{@{}lcc@{}}
\toprule
Columna 1 & Columna 2 & Columna 3 \\
\midrule
Dato 1 & Dato 2 & Dato 3 \\
\bottomrule
\end{tabular}
\end{table}
```

## Solución de Problemas

### Error: "Package X not found"

Instala el paquete faltante:

**Linux (TeX Live):**
```bash
sudo tlmgr install nombre_paquete
```

**Windows (MiKTeX):**
- MiKTeX Package Manager instalará automáticamente los paquetes faltantes

### Error: "Undefined control sequence"

Verifica que todos los comandos estén definidos. El documento usa:
- `\vecr`, `\vecv`, `\veca`, `\vecF` (definidos en el preámbulo)
- Comandos estándar de AMS

### Error de Compilación con Babel

Si hay problemas con babel, intenta:

```bash
sudo apt-get install texlive-lang-spanish  # Debian/Ubuntu
```

O comenta temporalmente la opción spanish:
```latex
\usepackage[english]{babel}  % En lugar de [spanish,english]
```

## Salida

Después de compilar exitosamente, obtendrás:
- `ARTICULO_CIENTIFICO.pdf` - El documento final
- `ARTICULO_CIENTIFICO.aux` - Archivo auxiliar (se puede eliminar)
- `ARTICULO_CIENTIFICO.log` - Log de compilación

## Recomendaciones

1. **Usa un editor LaTeX especializado:**
   - **Linux:** TeXstudio, Kile
   - **Windows:** TeXstudio, TeXworks
   - **macOS:** TeXShop, TeXstudio
   - **Editor online:** Overleaf.com

2. **Compilación incremental:**
   - Los editores modernos compilan automáticamente al guardar
   - Muestra errores en tiempo real

3. **Gestión de bibliografía:**
   - Considera usar BibTeX o BibLaTeX para referencias más avanzadas
   - Herramientas recomendadas: JabRef, Zotero con plugin BibTeX

## Formato para Revistas Científicas

Si vas a enviar a una revista específica:

1. **Revisa el template de la revista:**
   - Muchas revistas proporcionan templates LaTeX
   - Reemplaza el documento class según corresponda

2. **Formatos comunes:**
   - `article` - Artículos generales (actual)
   - `IEEEtran` - IEEE Transactions
   - `revtex4-1` - Physical Review
   - Templates personalizados de revistas

3. **Ejemplo para IEEE:**
```latex
\documentclass[conference]{IEEEtran}
% ... resto del documento
```

## Archivos Generados

Después de compilar, se generan estos archivos:

- `ARTICULO_CIENTIFICO.pdf` - ✅ **Este es el archivo que necesitas**
- `ARTICULO_CIENTIFICO.aux` - Archivo auxiliar (referencias cruzadas)
- `ARTICULO_CIENTIFICO.log` - Log de compilación
- `ARTICULO_CIENTIFICO.out` - Información para hyperref
- `ARTICULO_CIENTIFICO.toc` - Tabla de contenidos (si se usa)

**Puedes eliminar todos los archivos excepto `.tex` y `.pdf` sin problemas.**

## Compilación en Línea (Sin Instalación)

Si no quieres instalar LaTeX localmente, puedes usar:

1. **Overleaf (Recomendado):**
   - Visita: https://www.overleaf.com
   - Sube `ARTICULO_CIENTIFICO.tex`
   - Compila en línea
   - Colaboración en tiempo real

2. **ShareLaTeX:**
   - Similar a Overleaf (ahora parte de Overleaf)

## Próximos Pasos

1. Compila el documento para verificar que funciona
2. Personaliza con tu información
3. Agrega figuras reales de tus simulaciones
4. Completa tablas con datos experimentales
5. Revisa formato según revista objetivo

---

**¡Listo para compilar!**

