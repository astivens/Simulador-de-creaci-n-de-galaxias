#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <implot.h>

#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <cstring>

#include "GalaxyGenerator.hpp"

// Estructura para el shader
struct Shader {
    GLuint ID;
    
    Shader(const char* computePath) {
        std::string computeCode = loadShaderFile(computePath);
        GLuint compute = compileShader(computeCode.c_str(), GL_COMPUTE_SHADER);
        
        ID = glCreateProgram();
        glAttachShader(ID, compute);
        glLinkProgram(ID);
        
        checkCompileErrors(ID, "PROGRAM");
        
        glDeleteShader(compute);
    }
    
    Shader(const char* vertexPath, const char* fragmentPath) {
        std::string vertexCode = loadShaderFile(vertexPath);
        std::string fragmentCode = loadShaderFile(fragmentPath);
        
        GLuint vertex = compileShader(vertexCode.c_str(), GL_VERTEX_SHADER);
        GLuint fragment = compileShader(fragmentCode.c_str(), GL_FRAGMENT_SHADER);
        
        ID = glCreateProgram();
        glAttachShader(ID, vertex);
        glAttachShader(ID, fragment);
        glLinkProgram(ID);
        
        checkCompileErrors(ID, "PROGRAM");
        
        glDeleteShader(vertex);
        glDeleteShader(fragment);
    }
    
    void use() {
        glUseProgram(ID);
    }
    
    void setFloat(const std::string &name, float value) {
        glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
    }
    
    void setInt(const std::string &name, int value) {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
    }
    
    void setBool(const std::string &name, bool value) {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), value ? 1 : 0);
    }
    
    void setMat4(const std::string &name, const glm::mat4 &mat) {
        glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(mat));
    }

private:
    std::string loadShaderFile(const char* path) {
        std::ifstream file;
        
        // Intentar múltiples rutas posibles
        std::vector<std::string> pathsToTry = {
            path,  // Ruta original (desde directorio actual)
            std::string("bin/") + path,  // Desde build/
            std::string("../") + path,  // Desde build/bin/ -> build/
            std::string("../../") + path,  // Desde build/bin/ -> raíz/
            std::string("./") + path  // Con ./ explícito
        };
        
        for (const auto& tryPath : pathsToTry) {
            file.open(tryPath, std::ios::in);
            if (file.is_open()) {
                std::stringstream stream;
                stream << file.rdbuf();
                file.close();
                return stream.str();
            }
            file.close();
        }
        
        // Si ninguna ruta funcionó, reportar error
        std::cerr << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: " << path << std::endl;
        std::cerr << "Intentó las siguientes rutas:" << std::endl;
        for (const auto& tryPath : pathsToTry) {
            std::cerr << "  - " << tryPath << std::endl;
        }
        return "";
    }
    
    GLuint compileShader(const char* source, GLenum type) {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, NULL);
        glCompileShader(shader);
        checkCompileErrors(shader, type == GL_COMPUTE_SHADER ? "COMPUTE" : 
                          (type == GL_VERTEX_SHADER ? "VERTEX" : "FRAGMENT"));
        return shader;
    }
    
    void checkCompileErrors(GLuint shader, std::string type) {
        GLint success;
        GLchar infoLog[1024];
        if (type != "PROGRAM") {
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (!success) {
                glGetShaderInfoLog(shader, 1024, NULL, infoLog);
                std::cerr << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n" 
                          << infoLog << std::endl;
            }
        } else {
            glGetProgramiv(shader, GL_LINK_STATUS, &success);
            if (!success) {
                glGetProgramInfoLog(shader, 1024, NULL, infoLog);
                std::cerr << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n" 
                          << infoLog << std::endl;
            }
        }
    }
};

// Variables globales
GLFWwindow* window = nullptr;
int windowWidth = 1920;
int windowHeight = 1080;
int numParticles = 100000; // Número inicial de partículas (se ajusta según GPU)
GLuint ssbo = 0;
Shader* computeShader = nullptr;
Shader* renderShader = nullptr;

    // Parámetros de simulación
float dt = 0.005f;  // Reducir dt para mejor estabilidad
float baseDt = 0.005f; // Delta time base (sin escalado)
float timeScale = 1.0f; // Escala de tiempo (1.0 = normal, >1.0 = más rápido, <1.0 = más lento)
bool isPaused = false; // Pausa la simulación
float softening = 10.0f;
float gravity = 1.0f;
bool darkMatterEnabled = false; // Activar/desactivar materia oscura
float darkMatterMass = 50000.0f; // Masa total del halo de materia oscura
float darkMatterScaleRadius = 500.0f; // Radio de escala del halo (NFW)

// Control de corrección del centro de masa
bool enableCenterOfMassCorrection = true; // Activar/desactivar corrección periódica
int correctionInterval = 60; // Frames entre correcciones (cada 60 frames = ~1 segundo a 60 FPS)

// Cámara
glm::vec3 cameraPos = glm::vec3(0.0f, 500.0f, 2000.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
float cameraSpeed = 50.0f;
float yaw = -90.0f;
float pitch = -20.0f;
bool cameraModeActive = false; // Control del modo de cámara
bool showUI = true; // Mostrar/ocultar interfaz

// Métricas
std::vector<float> energyHistory;
std::vector<float> rotationCurve;
std::vector<float> rotationDistanceBins;
std::vector<float> angularMomentumHistory;
std::vector<float> centerOfMassX;
std::vector<float> centerOfMassY;
std::vector<float> centerOfMassZ;
std::vector<float> velocityDispersion;
std::vector<float> radialMassDistribution;
std::vector<float> radialDistanceBins;
std::vector<float> centerOfMassDrift; // Distancia del centro de masa al origen
std::vector<float> totalMomentumHistory; // Historial del momento lineal total
const int maxHistorySize = 500;
const int numRadialBins = 30;

// Callbacks
void framebuffer_size_callback(GLFWwindow* /*window*/, int width, int height) {
    windowWidth = width;
    windowHeight = height;
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    
    // Toggle UI con tecla H
    static bool hKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS && !hKeyPressed) {
        showUI = !showUI;
        hKeyPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_RELEASE) {
        hKeyPressed = false;
    }
    
    // Control de tiempo: Pausa con tecla SPACE
    static bool spaceKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !spaceKeyPressed) {
        isPaused = !isPaused;
        spaceKeyPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE) {
        spaceKeyPressed = false;
    }
    
    // Acelerar tiempo con tecla R (Rápido)
    static bool rKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !rKeyPressed) {
        timeScale = std::min(timeScale * 2.0f, 10.0f); // Máximo 10x
        rKeyPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE) {
        rKeyPressed = false;
    }
    
    // Ralentizar tiempo con tecla T (Tiempo lento)
    static bool tKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS && !tKeyPressed) {
        timeScale = std::max(timeScale * 0.5f, 0.1f); // Mínimo 0.1x
        tKeyPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_RELEASE) {
        tKeyPressed = false;
    }
    
    // Resetear escala de tiempo con tecla Y
    static bool yKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS && !yKeyPressed) {
        timeScale = 1.0f;
        yKeyPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_RELEASE) {
        yKeyPressed = false;
    }
    
    // Movimiento de cámara (usa baseDt para que funcione incluso cuando está pausado)
    // Nota: baseDt se actualiza en el loop principal, pero aquí usamos un valor fijo razonable
    // para que la cámara responda de forma consistente
    float cameraDt = 0.016f; // ~60 FPS para movimiento suave de cámara
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraFront * cameraDt;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraFront * cameraDt;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed * cameraDt;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed * cameraDt;
}

void mouse_callback(GLFWwindow* /*window*/, double xpos, double ypos) {
    // Solo procesar movimiento del mouse si el modo de cámara está activo
    if (!cameraModeActive) return;
    
    static float lastX = windowWidth / 2.0f;
    static float lastY = windowHeight / 2.0f;
    static bool firstMouse = true;
    
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
        return;
    }
    
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;
    
    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;
    
    yaw += xoffset;
    pitch += yoffset;
    
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    
    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(direction);
}

// Callback para clic del mouse - activa/desactiva modo de cámara
void mouse_button_callback(GLFWwindow* window, int button, int action, int /*mods*/) {
    // Ignorar si ImGui está usando el mouse
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;
    
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        cameraModeActive = !cameraModeActive;
        
        if (cameraModeActive) {
            // Activar modo de cámara - ocultar y centrar cursor
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            // Centrar el cursor
            glfwSetCursorPos(window, windowWidth / 2.0, windowHeight / 2.0);
        } else {
            // Desactivar modo de cámara - mostrar cursor
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
    }
}

// Calcular energía total del sistema
float calculateTotalEnergy(const std::vector<Particle>& particles) {
    float kinetic = 0.0f;
    float potential = 0.0f;
    
    for (size_t i = 0; i < particles.size(); i++) {
        float mass = particles[i].pos.w;
        glm::vec3 vel(particles[i].vel.x, particles[i].vel.y, particles[i].vel.z);
        kinetic += 0.5f * mass * glm::dot(vel, vel);
        
        for (size_t j = i + 1; j < particles.size(); j++) {
            glm::vec3 posI(particles[i].pos.x, particles[i].pos.y, particles[i].pos.z);
            glm::vec3 posJ(particles[j].pos.x, particles[j].pos.y, particles[j].pos.z);
            glm::vec3 diff = posJ - posI;
            float distSq = glm::dot(diff, diff);
            // Aplicar softening de forma consistente con el compute shader
            float softSq = softening * softening;
            float dist = sqrt(distSq + softSq);
            potential -= gravity * mass * particles[j].pos.w / dist;
        }
    }
    
    return kinetic + potential;
}

// Calcular curva de rotación
void calculateRotationCurve(const std::vector<Particle>& particles, std::vector<float>& curve, std::vector<float>& distanceBins) {
    curve.clear();
    distanceBins.clear();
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
    
    for (size_t i = 0; i < curve.size(); i++) {
        if (counts[i] > 0) {
            curve[i] /= counts[i];
            distanceBins[i] = binRadii[i] / counts[i];
        } else {
            distanceBins[i] = (i + 0.5f) * binSize;
        }
    }
}

// Calcular momento angular total
float calculateAngularMomentum(const std::vector<Particle>& particles) {
    glm::vec3 totalAngularMomentum(0.0f);
    
    for (const auto& p : particles) {
        glm::vec3 pos(p.pos.x, p.pos.y, p.pos.z);
        glm::vec3 vel(p.vel.x, p.vel.y, p.vel.z);
        float mass = p.pos.w;
        totalAngularMomentum += mass * glm::cross(pos, vel);
    }
    
    return glm::length(totalAngularMomentum);
}

// Calcular centro de masa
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

// Calcular velocidad del centro de masa (momento lineal promedio)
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

// Calcular momento lineal total (magnitud)
float calculateTotalMomentum(const std::vector<Particle>& particles) {
    glm::vec3 totalMomentum(0.0f);
    for (const auto& p : particles) {
        totalMomentum += glm::vec3(p.vel.x, p.vel.y, p.vel.z) * p.pos.w;
    }
    return glm::length(totalMomentum);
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

// Calcular dispersión de velocidades
float calculateVelocityDispersion(const std::vector<Particle>& particles) {
    if (particles.empty()) return 0.0f;
    
    // Calcular velocidad promedio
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

// Calcular distribución radial de masa
void calculateRadialMassDistribution(const std::vector<Particle>& particles, 
                                     std::vector<float>& massDist, 
                                     std::vector<float>& radii) {
    massDist.clear();
    radii.clear();
    massDist.resize(numRadialBins, 0.0f);
    radii.resize(numRadialBins, 0.0f);
    
    // Encontrar radio máximo
    float maxRadius = 0.0f;
    for (const auto& p : particles) {
        glm::vec3 pos(p.pos.x, p.pos.y, p.pos.z);
        float r = glm::length(pos);
        if (r > maxRadius) maxRadius = r;
    }
    
    float binSize = maxRadius / numRadialBins;
    
    for (const auto& p : particles) {
        glm::vec3 pos(p.pos.x, p.pos.y, p.pos.z);
        float r = glm::length(pos);
        int bin = std::min(numRadialBins - 1, (int)(r / binSize));
        if (bin >= 0 && bin < numRadialBins) {
            massDist[bin] += p.pos.w;
            radii[bin] = (bin + 0.5f) * binSize;
        }
    }
}

int main() {
    // Inicializar GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    window = glfwCreateWindow(windowWidth, windowHeight, "Simulador de Dinámica Galáctica N-Body", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    // Cursor normal por defecto - se activa con clic izquierdo
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    
    // Inicializar GLAD
    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    
    // Inicializar ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImPlot::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 430");
    
    // Generar partículas
    // Detectar GPU para ajustar el número de partículas (se detecta después de inicializar OpenGL)
    const char* vendorCheck = (const char*)glGetString(GL_VENDOR);
    const char* rendererCheck = (const char*)glGetString(GL_RENDERER);
    std::string vendorStrCheck(vendorCheck ? vendorCheck : "");
    std::string rendererStrCheck(rendererCheck ? rendererCheck : "");
    bool isNVIDIACheck = (vendorStrCheck.find("NVIDIA") != std::string::npos) || 
                         (rendererStrCheck.find("NVIDIA") != std::string::npos) ||
                         (rendererStrCheck.find("GeForce") != std::string::npos) ||
                         (rendererStrCheck.find("Quadro") != std::string::npos) ||
                         (rendererStrCheck.find("Tesla") != std::string::npos);
    
    if (isNVIDIACheck) {
        numParticles = 100000; // NVIDIA puede manejar más partículas
        std::cout << "✓ GPU NVIDIA detectada - usando 100,000 partículas" << std::endl;
    } else {
        numParticles = 50000; // GPU integrada - menos partículas
        std::cout << "⚠ GPU integrada detectada - usando 50,000 partículas" << std::endl;
    }
    std::cout << "Generando galaxia con " << numParticles << " partículas..." << std::endl;
    std::vector<Particle> particles = generateGalaxy(numParticles, 1000.0f);
    numParticles = particles.size();
    std::cout << "Partículas generadas: " << numParticles << std::endl;
    
    // Crear SSBO
    glGenBuffers(1, &ssbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, particles.size() * sizeof(Particle), 
                 particles.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo);
    
    // Cargar shaders
    try {
        computeShader = new Shader("shaders/nbody.comp");
        renderShader = new Shader("shaders/render.vert", "shaders/render.frag");
    } catch (...) {
        std::cerr << "Error al cargar shaders. Asegúrate de que los archivos estén en la ruta correcta." << std::endl;
        return -1;
    }
    
    // Configurar OpenGL
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.1f, 1.0f);
    // Nota: El blending se activa en el loop de renderizado según la especificación
    
    // Verificar que OpenGL esté funcionando y usar NVIDIA
    const char* vendor = (const char*)glGetString(GL_VENDOR);
    const char* renderer = (const char*)glGetString(GL_RENDERER);
    
    std::cout << "OpenGL Vendor: " << vendor << std::endl;
    std::cout << "OpenGL Renderer: " << renderer << std::endl;
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    
    // Verificar que esté usando NVIDIA
    std::string vendorStr(vendor ? vendor : "");
    std::string rendererStr(renderer ? renderer : "");
    
    bool isNVIDIA = (vendorStr.find("NVIDIA") != std::string::npos) || 
                    (rendererStr.find("NVIDIA") != std::string::npos) ||
                    (rendererStr.find("GeForce") != std::string::npos) ||
                    (rendererStr.find("Quadro") != std::string::npos) ||
                    (rendererStr.find("Tesla") != std::string::npos);
    
    if (!isNVIDIA) {
        std::cerr << "ADVERTENCIA: No se detectó GPU NVIDIA. El programa puede estar usando la GPU integrada." << std::endl;
        std::cerr << "Para forzar el uso de NVIDIA, ejecuta con:" << std::endl;
        std::cerr << "  __GLX_VENDOR_LIBRARY_NAME=nvidia ./GalaxySim" << std::endl;
        std::cerr << "O si usas prime-run:" << std::endl;
        std::cerr << "  prime-run ./GalaxySim" << std::endl;
    } else {
        std::cout << "✓ GPU NVIDIA detectada correctamente" << std::endl;
    }
    
    // Verificar soporte de compute shaders
    GLint maxComputeWorkGroupInvocations;
    glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &maxComputeWorkGroupInvocations);
    std::cout << "Max Compute Work Group Invocations: " << maxComputeWorkGroupInvocations << std::endl;
    
    std::cout << "Inicialización completa. Entrando al loop principal..." << std::endl;
    std::cout << "Ventana creada: " << windowWidth << "x" << windowHeight << std::endl;
    
    // Información adicional de NVIDIA
    if (isNVIDIA) {
        GLint maxComputeWorkGroupSize[3];
        glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0, &maxComputeWorkGroupSize[0]);
        glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1, &maxComputeWorkGroupSize[1]);
        glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2, &maxComputeWorkGroupSize[2]);
        std::cout << "Max Compute Work Group Size: [" << maxComputeWorkGroupSize[0] 
                  << ", " << maxComputeWorkGroupSize[1] 
                  << ", " << maxComputeWorkGroupSize[2] << "]" << std::endl;
    }
    
    // VAO dummy (necesario para glDrawArrays)
    GLuint VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    
    // Variables para métricas
    int frameCount = 0;
    float lastTime = glfwGetTime();
    
    std::cout << "Iniciando loop de renderizado..." << std::endl;
    
    // Loop principal
    while (!glfwWindowShouldClose(window)) {
        // Verificar que la ventana esté visible
        if (glfwGetWindowAttrib(window, GLFW_VISIBLE) == GLFW_FALSE) {
            glfwShowWindow(window);
        }
        float currentTime = glfwGetTime();
        baseDt = currentTime - lastTime;
        lastTime = currentTime;
        baseDt = std::min(baseDt, 0.1f); // Limitar dt máximo
        
        // Aplicar escala de tiempo y pausa
        dt = isPaused ? 0.0f : (baseDt * timeScale);
        
        processInput(window);
        
        // 1. FÍSICA (Compute Shader) - Solo si no está pausado
        if (!isPaused) {
            computeShader->use();
            computeShader->setFloat("dt", dt);
            computeShader->setFloat("softening", softening);
            computeShader->setFloat("gravity", gravity);
            computeShader->setInt("numParticles", numParticles);
            computeShader->setBool("darkMatterEnabled", darkMatterEnabled);
            computeShader->setFloat("darkMatterMass", darkMatterMass);
            computeShader->setFloat("darkMatterScaleRadius", darkMatterScaleRadius);
            
            // Ejecutar grupos de trabajo
            GLuint numGroups = (numParticles + 255) / 256;
            glDispatchCompute(numGroups, 1, 1);
            
            // Barrera de memoria - asegura que el compute shader termine antes de renderizar
            glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);
            
            // Verificar errores de OpenGL
            GLenum err = glGetError();
            if (err != GL_NO_ERROR && frameCount % 60 == 0) {
                std::cerr << "OpenGL Error después de compute shader: " << err << std::endl;
            }
            
            // CORRECCIÓN PERIÓDICA DEL CENTRO DE MASA
            // Evita que la galaxia se desplace debido a errores numéricos acumulativos
            if (enableCenterOfMassCorrection && frameCount > 30 && frameCount % correctionInterval == 0) {
                glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
                std::vector<Particle> allParticles(numParticles);
                glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, 
                                  numParticles * sizeof(Particle), 
                                  allParticles.data());
                
                // Aplicar corrección del centro de masa y momento lineal
                correctCenterOfMass(allParticles);
                
                // Escribir de vuelta al buffer
                glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                               numParticles * sizeof(Particle),
                               allParticles.data());
                glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
            }
        }
        
        // 2. RENDERIZADO
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // Activar Blending Aditivo (Glow Effect)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        
        // Matrices de vista y proyección
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), 
                                                (float)windowWidth / (float)windowHeight, 
                                                0.1f, 10000.0f);
        
        renderShader->use();
        renderShader->setMat4("view", view);
        renderShader->setMat4("projection", projection);
        
        // Asegurar que el SSBO esté vinculado para el render shader
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo);
        
        // Dibujar puntos (sin enviar VBOs, el shader lee el SSBO)
        glDrawArrays(GL_POINTS, 0, numParticles);
        
        // Verificar errores después del renderizado
        GLenum err = glGetError();
        if (err != GL_NO_ERROR) {
            std::cerr << "OpenGL Error después de renderizado: " << err << std::endl;
        }
        
        // 3. CALCULAR MÉTRICAS (optimizado para evitar delays)
        // Usar lectura asíncrona y muestra pequeña para no bloquear el renderizado
        if (frameCount % 30 == 0 && frameCount > 30) {  // Calcular cada 30 frames (más frecuente pero más ligero)
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
            const int sampleSize = std::min(5000, numParticles);
            const size_t dataSize = sampleSize * sizeof(Particle);
            std::vector<Particle> particlesVec(sampleSize);
            glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, dataSize, particlesVec.data());
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
            GLenum metricsErr = glGetError();
            if (metricsErr != GL_NO_ERROR && frameCount % 120 == 0) {
                std::cerr << "OpenGL Error al leer métricas: " << metricsErr << std::endl;
            }

            if (!particlesVec.empty() && particlesVec[0].pos.w > 0.0f) {
                float angularMomentum = calculateAngularMomentum(particlesVec);
                glm::vec3 centerOfMass = calculateCenterOfMass(particlesVec);
                float velDispersion = calculateVelocityDispersion(particlesVec);

                if (frameCount % 120 == 0) {
                    float totalEnergy = calculateTotalEnergy(particlesVec);
                    energyHistory.push_back(totalEnergy);
                    if (energyHistory.size() > maxHistorySize) {
                        energyHistory.erase(energyHistory.begin());
                    }
                }

                angularMomentumHistory.push_back(angularMomentum);
                if (angularMomentumHistory.size() > maxHistorySize) {
                    angularMomentumHistory.erase(angularMomentumHistory.begin());
                }

                centerOfMassX.push_back(centerOfMass.x);
                centerOfMassY.push_back(centerOfMass.y);
                centerOfMassZ.push_back(centerOfMass.z);
                if (centerOfMassX.size() > maxHistorySize) {
                    centerOfMassX.erase(centerOfMassX.begin());
                    centerOfMassY.erase(centerOfMassY.begin());
                    centerOfMassZ.erase(centerOfMassZ.begin());
                }
                
                // Calcular desplazamiento del centro de masa (distancia al origen)
                float cmDrift = glm::length(centerOfMass);
                centerOfMassDrift.push_back(cmDrift);
                if (centerOfMassDrift.size() > maxHistorySize) {
                    centerOfMassDrift.erase(centerOfMassDrift.begin());
                }
                
                // Calcular momento lineal total
                float totalMomentum = calculateTotalMomentum(particlesVec);
                totalMomentumHistory.push_back(totalMomentum);
                if (totalMomentumHistory.size() > maxHistorySize) {
                    totalMomentumHistory.erase(totalMomentumHistory.begin());
                }

                velocityDispersion.push_back(velDispersion);
                if (velocityDispersion.size() > maxHistorySize) {
                    velocityDispersion.erase(velocityDispersion.begin());
                }

                if (frameCount % 60 == 0) {
                    calculateRotationCurve(particlesVec, rotationCurve, rotationDistanceBins);
                    calculateRadialMassDistribution(particlesVec, radialMassDistribution, radialDistanceBins);
                }
            }
        }
        
        // 4. IMGUI - Visualización de Datos
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        
        // Solo mostrar UI si está activada
        if (showUI) {
            // Configurar ventana flotante del panel (separada de la simulación)
            // Ventana flotante, redimensionable y movible
            ImGui::SetNextWindowPos(ImVec2(windowWidth - 450, 10), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(430, std::min(700.0f, (float)windowHeight - 20.0f)), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSizeConstraints(ImVec2(350, 300), ImVec2((float)windowWidth - 20.0f, (float)windowHeight - 20.0f));
            
            // Ventana principal con tabs - flotante y no bloquea la simulación
            ImGui::Begin("🌌 Simulador de Dinámica Galáctica", nullptr, 
                        ImGuiWindowFlags_None);
            
            // Header con información básica en estilo compacto
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.9f, 1.0f));
            ImGui::Text("⚡ %d partículas | 🎯 %.0f FPS | ⏱ dt: %.4f", numParticles, io.Framerate, dt);
            ImGui::PopStyleColor();
            
            // Estado de simulación - Tarjeta destacada
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.15f, 0.15f, 0.2f, 0.8f));
            ImGui::BeginChild("StatusCard", ImVec2(0, isPaused ? 90 : 70), true);
            
            if (isPaused) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
                ImGui::Text("❄ SIMULACIÓN CONGELADA");
                ImGui::PopStyleColor();
                ImGui::SameLine();
                ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 180);
                if (ImGui::Button("▶ DESCONGELAR", ImVec2(170, 30))) {
                    isPaused = false;
                }
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 1.0f, 0.4f, 1.0f));
                ImGui::Text("▶ SIMULACIÓN ACTIVA");
                ImGui::PopStyleColor();
                ImGui::SameLine();
                ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 180);
                if (ImGui::Button("❄ CONGELAR", ImVec2(170, 30))) {
                    isPaused = true;
                }
            }
            
            if (timeScale != 1.0f) {
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.3f, 1.0f), "⏩ Escala de Tiempo: %.2fx", timeScale);
            }
            
            ImGui::EndChild();
            ImGui::PopStyleColor();
            
            ImGui::Spacing();
        
        // Tabs para organizar las secciones
        if (ImGui::BeginTabBar("MainTabs", ImGuiTabBarFlags_None)) {
            // Tab 1: Controles
            if (ImGui::BeginTabItem("⚙️ Controles")) {
                // Control de Tiempo
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.2f, 0.3f, 0.5f, 0.5f));
                if (ImGui::CollapsingHeader("⏱️ Control de Tiempo", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Spacing();
                    
                    // Botones de control rápido
                    ImGui::BeginGroup();
                    if (ImGui::Button("⏸ Pausa", ImVec2(80, 30))) isPaused = true;
                    ImGui::SameLine();
                    if (ImGui::Button("▶ Play", ImVec2(80, 30))) isPaused = false;
                    ImGui::SameLine();
                    if (ImGui::Button("⏹ Reset", ImVec2(80, 30))) timeScale = 1.0f;
                    ImGui::EndGroup();
                    
                    ImGui::Spacing();
                    ImGui::SliderFloat("Escala de Tiempo", &timeScale, 0.1f, 10.0f, "%.2fx");
                    
                    ImGui::TextDisabled("R: x2 | T: /2 | Y: Reset | SPACE: Pausa");
                    ImGui::Text("dt efectivo: %.4f (base: %.4f)", dt, baseDt);
                    
                    if (isPaused) {
                        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "⚠ Física pausada");
                    }
                    ImGui::Spacing();
                }
                ImGui::PopStyleColor();
                
                // Parámetros Físicos
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.3f, 0.2f, 0.5f, 0.5f));
                if (ImGui::CollapsingHeader("🔬 Parámetros Físicos", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Spacing();
                    ImGui::SliderFloat("Constante Gravitacional (G)", &gravity, 0.1f, 5.0f, "%.2f");
                    ImGui::SliderFloat("Softening (ε)", &softening, 1.0f, 50.0f, "%.1f");
                    ImGui::SliderFloat("Delta Time Base", &baseDt, 0.001f, 0.1f, "%.4f");
                    ImGui::Spacing();
                }
                ImGui::PopStyleColor();
                
                // Corrección del Centro de Masa
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.5f, 0.3f, 0.2f, 0.5f));
                if (ImGui::CollapsingHeader("🎯 Corrección Centro de Masa", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Spacing();
                    ImGui::Checkbox("Activar Corrección Periódica", &enableCenterOfMassCorrection);
                    if (enableCenterOfMassCorrection) {
                        ImGui::SliderInt("Intervalo de Corrección (frames)", &correctionInterval, 10, 300);
                        ImGui::TextDisabled("Corrige el desplazamiento cada %d frames", correctionInterval);
                        if (!centerOfMassDrift.empty()) {
                            float currentDrift = centerOfMassDrift.back();
                            if (currentDrift > 10.0f) {
                                ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), 
                                                  "⚠ Desplazamiento grande: %.2f", currentDrift);
                                ImGui::TextDisabled("Considera reducir el intervalo de corrección");
                            } else if (currentDrift > 1.0f) {
                                ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), 
                                                  "⚡ Desplazamiento moderado: %.2f", currentDrift);
                            } else {
                                ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), 
                                                  "✓ Desplazamiento bajo: %.3f", currentDrift);
                            }
                        }
                    } else {
                        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), 
                                          "⚠ Corrección desactivada - la galaxia puede desplazarse");
                    }
                    ImGui::Spacing();
                }
                ImGui::PopStyleColor();
                
                // Materia Oscura
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.5f, 0.2f, 0.5f, 0.5f));
                if (ImGui::CollapsingHeader("🌑 Materia Oscura", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Spacing();
                    bool dmChanged = ImGui::Checkbox("Activar Halo de Materia Oscura", &darkMatterEnabled);
                    if (dmChanged) {
                        // Efecto visual al cambiar
                    }
                    
                    if (darkMatterEnabled) {
                        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.3f, 0.2f, 0.4f, 0.3f));
                        ImGui::SliderFloat("Masa Total del Halo", &darkMatterMass, 10000.0f, 200000.0f, "%.0f");
                        ImGui::SliderFloat("Radio de Escala (rs)", &darkMatterScaleRadius, 100.0f, 2000.0f, "%.0f");
                        ImGui::PopStyleColor();
                        
                        ImGui::Spacing();
                        ImGui::TextWrapped("💡 El halo de materia oscura produce una curva de rotación plana, manteniendo velocidades orbitales altas en la periferia.");
                    } else {
                        ImGui::TextDisabled("Modelo Newtoniano estándar activo");
                    }
                    ImGui::Spacing();
                }
                ImGui::PopStyleColor();
                
                // Cámara
                ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.2f, 0.4f, 0.3f, 0.5f));
                if (ImGui::CollapsingHeader("📷 Cámara")) {
                    ImGui::Spacing();
                    ImGui::Text("Posición: (%.1f, %.1f, %.1f)", cameraPos.x, cameraPos.y, cameraPos.z);
                    if (cameraModeActive) {
                        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "🎮 Modo Cámara: ACTIVO");
                        ImGui::TextDisabled("Clic izquierdo para desactivar");
                    } else {
                        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "🎮 Modo Cámara: INACTIVO");
                        ImGui::TextDisabled("Clic izquierdo para activar | WASD para mover");
                    }
                    ImGui::Spacing();
                }
                ImGui::PopStyleColor();
                
                // Atajos de teclado
                if (ImGui::CollapsingHeader("⌨️ Atajos de Teclado")) {
                    ImGui::Spacing();
                    ImGui::Columns(2, "shortcuts", false);
                    ImGui::Text("H"); ImGui::NextColumn();
                    ImGui::Text("Ocultar/Mostrar UI"); ImGui::NextColumn();
                    
                    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.5f, 1.0f), "SPACE"); ImGui::NextColumn();
                    ImGui::Text("Congelar/Descongelar"); ImGui::NextColumn();
                    
                    ImGui::Text("R"); ImGui::NextColumn();
                    ImGui::Text("Acelerar tiempo (x2)"); ImGui::NextColumn();
                    
                    ImGui::Text("T"); ImGui::NextColumn();
                    ImGui::Text("Ralentizar tiempo (/2)"); ImGui::NextColumn();
                    
                    ImGui::Text("Y"); ImGui::NextColumn();
                    ImGui::Text("Reset escala"); ImGui::NextColumn();
                    
                    ImGui::Text("WASD"); ImGui::NextColumn();
                    ImGui::Text("Mover cámara"); ImGui::NextColumn();
                    
                    ImGui::Text("ESC"); ImGui::NextColumn();
                    ImGui::Text("Salir"); ImGui::NextColumn();
                    
                    ImGui::Columns(1);
                    ImGui::Spacing();
                }
                
                ImGui::EndTabItem();
            }
            
            // Tab 2: Métricas Temporales
            if (ImGui::BeginTabItem("📊 Métricas")) {
                // Estado del Sistema - Tarjeta informativa
                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.15f, 0.15f, 0.2f, 0.8f));
                ImGui::BeginChild("SystemStatus", ImVec2(0, darkMatterEnabled ? 80 : 50), true);
                ImGui::Text("Estado del Sistema:");
                if (darkMatterEnabled) {
                    ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "  🌑 Materia Oscura: ACTIVADA");
                    ImGui::Text("  Masa Halo: %.0f | Radio: %.0f", darkMatterMass, darkMatterScaleRadius);
                } else {
                    ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.7f, 1.0f), "  ⚛️ Modelo Newtoniano: ACTIVO");
                }
                ImGui::EndChild();
                ImGui::PopStyleColor();
                ImGui::Spacing();
                
                // Gráfica de energía con ImPlot
                if (!energyHistory.empty()) {
                    if (ImPlot::BeginPlot("Energía Total", ImVec2(-1, 180))) {
                        ImPlot::SetupAxes("Tiempo (frames)", "Energía", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                        ImPlot::SetupLegend(ImPlotLocation_NorthEast);
                        ImPlot::PlotLine("Energía Total", energyHistory.data(), energyHistory.size());
                        ImPlot::EndPlot();
                    }
                    if (energyHistory.size() > 1) {
                        float energyChange = (energyHistory.back() - energyHistory[0]) / std::abs(energyHistory[0]) * 100.0f;
                        ImGui::Text("Cambio Energía: %.4f%% | Energía: %.2e", energyChange, energyHistory.back());
                        if (std::abs(energyChange) < 1.0f) {
                            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "✓ Energía bien conservada");
                        } else if (std::abs(energyChange) < 5.0f) {
                            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "⚠ Energía moderadamente conservada");
                        } else {
                            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "✗ Energía no bien conservada");
                        }
                    }
                } else {
                    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Calculando energía... (se actualiza cada 50 frames)");
                }
                
                ImGui::Spacing();
                
                // Gráfica de momento angular
                if (!angularMomentumHistory.empty()) {
                    if (ImPlot::BeginPlot("Momento Angular", ImVec2(-1, 180))) {
                        ImPlot::SetupAxes("Tiempo (frames)", "|L|", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                        ImPlot::SetupLegend(ImPlotLocation_NorthEast);
                        ImPlot::PlotLine("Momento Angular", angularMomentumHistory.data(), angularMomentumHistory.size());
                        ImPlot::EndPlot();
                    }
                    if (angularMomentumHistory.size() > 1) {
                        float angMomChange = (angularMomentumHistory.back() - angularMomentumHistory[0]) / angularMomentumHistory[0] * 100.0f;
                        ImGui::Text("Cambio L: %.4f%% | L: %.2e", angMomChange, angularMomentumHistory.back());
                    }
                } else {
                    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Esperando datos de momento angular...");
                }
                
                ImGui::Spacing();
                
                // Gráfica de dispersión de velocidades
                if (!velocityDispersion.empty()) {
                    if (ImPlot::BeginPlot("Dispersión de Velocidades", ImVec2(-1, 180))) {
                        ImPlot::SetupAxes("Tiempo (frames)", "σ_v", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                        ImPlot::SetupLegend(ImPlotLocation_NorthEast);
                        ImPlot::PlotLine("Dispersión", velocityDispersion.data(), velocityDispersion.size());
                        ImPlot::EndPlot();
                    }
                    ImGui::Text("Dispersión Actual: %.2f", velocityDispersion.empty() ? 0.0f : velocityDispersion.back());
                } else {
                    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Esperando datos de dispersión...");
                }
                
                ImGui::Spacing();
                
                // Gráfica de desplazamiento del centro de masa
                if (!centerOfMassDrift.empty()) {
                    if (ImPlot::BeginPlot("Desplazamiento Centro de Masa", ImVec2(-1, 180))) {
                        ImPlot::SetupAxes("Tiempo (frames)", "||R_CM||", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                        ImPlot::SetupLegend(ImPlotLocation_NorthEast);
                        ImPlot::PlotLine("Desplazamiento", centerOfMassDrift.data(), centerOfMassDrift.size());
                        
                        // Línea de referencia en valores pequeños
                        if (centerOfMassDrift.size() > 1) {
                            std::vector<float> zeroLine(centerOfMassDrift.size(), 0.0f);
                            ImPlot::SetNextLineStyle(ImVec4(0.5f, 0.5f, 0.5f, 0.5f), 1.0f);
                            ImPlot::PlotLine("Referencia", zeroLine.data(), centerOfMassDrift.size());
                        }
                        
                        ImPlot::EndPlot();
                    }
                    float currentDrift = centerOfMassDrift.back();
                    ImGui::Text("Desplazamiento actual: %.4f", currentDrift);
                    if (currentDrift > 10.0f) {
                        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), 
                                          "⚠ ADVERTENCIA: Desplazamiento grande");
                    } else if (currentDrift > 1.0f) {
                        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.0f, 1.0f), 
                                          "⚡ Desplazamiento moderado");
                    } else {
                        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), 
                                          "✓ Desplazamiento bajo (bien controlado)");
                    }
                } else {
                    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Esperando datos de desplazamiento...");
                }
                
                ImGui::Spacing();
                
                // Gráfica de momento lineal total
                if (!totalMomentumHistory.empty()) {
                    if (ImPlot::BeginPlot("Momento Lineal Total", ImVec2(-1, 180))) {
                        ImPlot::SetupAxes("Tiempo (frames)", "|P_total|", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                        ImPlot::SetupLegend(ImPlotLocation_NorthEast);
                        ImPlot::PlotLine("Momento Lineal", totalMomentumHistory.data(), totalMomentumHistory.size());
                        
                        // Línea de referencia en 0
                        if (totalMomentumHistory.size() > 1) {
                            std::vector<float> zeroLine(totalMomentumHistory.size(), 0.0f);
                            ImPlot::SetNextLineStyle(ImVec4(0.5f, 0.5f, 0.5f, 0.5f), 1.0f);
                            ImPlot::PlotLine("Referencia", zeroLine.data(), totalMomentumHistory.size());
                        }
                        
                        ImPlot::EndPlot();
                    }
                    float currentMomentum = totalMomentumHistory.back();
                    ImGui::Text("Momento lineal total: %.6f (idealmente ~0)", currentMomentum);
                    if (currentMomentum > 1.0f) {
                        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), 
                                          "⚠ Momento lineal no conservado");
                    } else if (currentMomentum > 0.1f) {
                        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.0f, 1.0f), 
                                          "⚡ Momento lineal moderado");
                    } else {
                        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), 
                                          "✓ Momento lineal bien conservado");
                    }
                } else {
                    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Esperando datos de momento lineal...");
                }
                
                ImGui::EndTabItem();
            }
            
            // Tab 3: Curvas de Rotación
            if (ImGui::BeginTabItem("🌀 Rotación")) {
                if (!rotationCurve.empty() && !rotationDistanceBins.empty()) {
                    const ImVec4 observedColor(0.2f, 0.8f, 1.0f, 1.0f);
                    const ImVec4 theoreticalColor(0.95f, 0.65f, 0.25f, 1.0f);
                    if (ImPlot::BeginPlot("Curva Rotación", ImVec2(-1, 250))) {
                        ImPlot::SetupAxes("Distancia del Centro", "Velocidad Orbital", 
                                        ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                        ImPlot::SetupLegend(ImPlotLocation_NorthEast);
                        ImPlot::SetNextLineStyle(observedColor, 2.0f);
                        ImPlot::PlotLine("Velocidad Observada", rotationDistanceBins.data(), rotationCurve.data(), rotationCurve.size());
                        
                        if (darkMatterEnabled && !radialDistanceBins.empty()) {
                            std::vector<float> theoreticalCurve(radialDistanceBins.size());
                            for (size_t i = 0; i < radialDistanceBins.size(); i++) {
                                float r = radialDistanceBins[i];
                                if (r > 0.001f) {
                                    float x = r / darkMatterScaleRadius;
                                    float enclosedMassDM = darkMatterMass * (x * x) / ((1.0f + x) * (1.0f + x));
                                    float totalMass = enclosedMassDM + 1000.0f;
                                    theoreticalCurve[i] = sqrt(gravity * totalMass / (r + 1.0f));
                                }
                            }
                            ImPlot::SetNextLineStyle(theoreticalColor, 2.0f);
                            ImPlot::PlotLine("Teórica (con DM)", radialDistanceBins.data(), theoreticalCurve.data(), theoreticalCurve.size());
                        }
                        ImPlot::EndPlot();
                    }
                    auto maxVelIt = std::max_element(rotationCurve.begin(), rotationCurve.end());
                    if (maxVelIt != rotationCurve.end()) {
                        size_t maxIdx = std::distance(rotationCurve.begin(), maxVelIt);
                        float radiusAtMax = rotationDistanceBins[std::min(maxIdx, rotationDistanceBins.size() - 1)];
                        ImGui::Text("Velocidad máxima: %.2f u | r = %.1f", *maxVelIt, radiusAtMax);
                    }
                    ImGui::Text("Último dato: r = %.1f | v = %.2f", rotationDistanceBins.back(), rotationCurve.back());
                    ImGui::Text("Muestreo: %zu puntos", rotationCurve.size());
                    ImGui::ColorButton("##rot_obs", observedColor, ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14));
                    ImGui::SameLine();
                    ImGui::Text("Observada");
                    if (darkMatterEnabled) {
                        ImGui::SameLine();
                        ImGui::ColorButton("##rot_dm", theoreticalColor, ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14));
                        ImGui::SameLine();
                        ImGui::Text("Teórica halo DM");
                    }
                    if (darkMatterEnabled) {
                        ImGui::TextColored(ImVec4(0.8f, 0.8f, 1.0f, 1.0f), "Materia Oscura: ACTIVADA");
                        ImGui::TextWrapped("Curva plana/constante = Efecto de Materia Oscura");
                    } else {
                        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.8f, 1.0f), "Materia Oscura: DESACTIVADA");
                        ImGui::TextWrapped("Curva descendente = Comportamiento Newtoniano");
                    }
                } else {
                    ImGui::Text("Esperando datos...");
                }
                ImGui::EndTabItem();
            }
            
            // Tab 4: Distribución de Masa
            if (ImGui::BeginTabItem("⚖️ Masa")) {
                if (!radialMassDistribution.empty() && !radialDistanceBins.empty()) {
                    const ImVec4 baryonicColor(0.35f, 0.6f, 1.0f, 0.8f);
                    const ImVec4 darkMatterColor(0.8f, 0.4f, 1.0f, 0.6f);
                    if (ImPlot::BeginPlot("Distribución Radial de Masa", ImVec2(-1, 250))) {
                        ImPlot::SetupAxes("Distancia del Centro", "Masa", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                        ImPlot::SetupLegend(ImPlotLocation_NorthEast);
                        ImPlot::SetNextFillStyle(baryonicColor, 1.0f);
                        ImPlot::PlotBars("Masa Bariónica", radialDistanceBins.data(), radialMassDistribution.data(), radialMassDistribution.size(), 0.0);
                        
                        // Mostrar distribución de materia oscura si está activada
                        if (darkMatterEnabled) {
                            std::vector<float> dmDistribution(radialDistanceBins.size());
                            for (size_t i = 0; i < radialDistanceBins.size(); i++) {
                                float r = radialDistanceBins[i];
                                float x = r / darkMatterScaleRadius;
                                // Densidad de masa del halo DM en este radio
                                float density = darkMatterMass * (x * x) / ((1.0f + x) * (1.0f + x) * (1.0f + x));
                                // Volumen del shell (aproximación)
                                float binWidth = (radialDistanceBins.size() > 1) ? 
                                    (radialDistanceBins[1] - radialDistanceBins[0]) : 1.0f;
                                dmDistribution[i] = density * 4.0f * 3.14159f * r * r * binWidth;
                            }
                            ImPlot::SetNextFillStyle(darkMatterColor, 1.0f);
                            ImPlot::PlotBars("Materia Oscura", radialDistanceBins.data(), dmDistribution.data(), dmDistribution.size(), 0.0);
                        }
                        ImPlot::EndPlot();
                    }
                    float totalBaryonicMass = std::accumulate(radialMassDistribution.begin(), radialMassDistribution.end(), 0.0f);
                    ImGui::Text("Masa bariónica muestreada: %.0f", totalBaryonicMass);
                    if (darkMatterEnabled) {
                        ImGui::Text("Masa halo configurada: %.0f", darkMatterMass);
                    }
                    auto maxMassIt = std::max_element(radialMassDistribution.begin(), radialMassDistribution.end());
                    if (maxMassIt != radialMassDistribution.end()) {
                        size_t massPeakIdx = std::distance(radialMassDistribution.begin(), maxMassIt);
                        float peakRadius = radialDistanceBins[std::min(massPeakIdx, radialDistanceBins.size() - 1)];
                        ImGui::Text("Pico de masa: %.0f en r = %.1f", *maxMassIt, peakRadius);
                    }
                    ImGui::ColorButton("##mass_barion", baryonicColor, ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14));
                    ImGui::SameLine();
                    ImGui::Text("Masa bariónica (barras azules)");
                    if (darkMatterEnabled) {
                        ImGui::SameLine();
                        ImGui::ColorButton("##mass_dm", darkMatterColor, ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14));
                        ImGui::SameLine();
                        ImGui::Text("Distribución aproximada halo DM");
                    }
                    if (darkMatterEnabled) {
                        ImGui::TextWrapped("Comparación: Masa bariónica (visible) vs Materia Oscura (halo)");
                    }
                } else {
                    ImGui::Text("Esperando datos...");
                }
                ImGui::EndTabItem();
            }
            
            // Tab 5: Centro de Masa
            if (ImGui::BeginTabItem("🎯 Centro Masa")) {
                if (!centerOfMassX.empty()) {
                    const ImVec4 cmColorX(0.95f, 0.4f, 0.4f, 1.0f);
                    const ImVec4 cmColorY(0.4f, 0.85f, 0.4f, 1.0f);
                    const ImVec4 cmColorZ(0.35f, 0.7f, 1.0f, 1.0f);
                    if (ImPlot::BeginPlot("Trayectoria CM", ImVec2(-1, 200))) {
                        ImPlot::SetupAxes("Tiempo", "Posición", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                        ImPlot::SetupLegend(ImPlotLocation_NorthEast, ImPlotLegendFlags_None);
                        ImPlot::SetNextLineStyle(cmColorX, 2.0f);
                        ImPlot::PlotLine("X", centerOfMassX.data(), centerOfMassX.size());
                        ImPlot::SetNextLineStyle(cmColorY, 2.0f);
                        ImPlot::PlotLine("Y", centerOfMassY.data(), centerOfMassY.size());
                        ImPlot::SetNextLineStyle(cmColorZ, 2.0f);
                        ImPlot::PlotLine("Z", centerOfMassZ.data(), centerOfMassZ.size());
                        ImPlot::EndPlot();
                    }
                    if (!centerOfMassX.empty()) {
                        ImGui::Text("CM: (%.1f, %.1f, %.1f)", 
                                   centerOfMassX.back(), centerOfMassY.back(), centerOfMassZ.back());
                        float cmRadius = glm::length(glm::vec3(centerOfMassX.back(), centerOfMassY.back(), centerOfMassZ.back()));
                        ImGui::Text("Distancia al origen: %.2f", cmRadius);
                        struct CMLegendEntry {
                            const char* label;
                            ImVec4 color;
                        };
                        const CMLegendEntry cmLegend[] = {
                            {"X (Rojo)", cmColorX},
                            {"Y (Verde)", cmColorY},
                            {"Z (Azul)", cmColorZ}
                        };
                        for (const auto& entry : cmLegend) {
                            ImGui::ColorButton(entry.label, entry.color, ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14));
                            ImGui::SameLine();
                            ImGui::Text("%s", entry.label);
                            ImGui::SameLine();
                        }
                        ImGui::NewLine();
                        ImGui::Text("Muestras: %zu", centerOfMassX.size());
                    }
                } else {
                    ImGui::Text("Esperando datos...");
                }
                ImGui::EndTabItem();
            }
            
            ImGui::EndTabBar();
        }
        
        ImGui::End();
        } // Fin del if (showUI)
        
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        
        glfwSwapBuffers(window);
        glfwPollEvents();
        
        frameCount++;
        
        // Mensaje de debug cada 120 frames (aproximadamente 1 segundo a 120 FPS o 2 segundos a 60 FPS)
        if (frameCount % 120 == 0) {
            std::cout << "Frame: " << frameCount << " | FPS: " << io.Framerate << std::endl;
        }
    }
    
    std::cout << "Saliendo del loop principal. Limpiando recursos..." << std::endl;
    
    // Limpieza
    delete computeShader;
    delete renderShader;
    glDeleteBuffers(1, &ssbo);
    glDeleteVertexArrays(1, &VAO);
    
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    
    glfwTerminate();
    return 0;
}

