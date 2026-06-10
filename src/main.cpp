#include "Game.h"
#include <iostream>

// ─── Constantes de ventana ────────────────────────────────────
constexpr int WINDOW_W = 1280;
constexpr int WINDOW_H = 960;
constexpr const char* TITULO = "FRANKEN/FS v0.1";

// ─── Callback de errores GLFW ─────────────────────────────────
static void glfwErrorCallback(int codigo, const char* descripcion) {
    std::cerr << "[GLFW ERROR " << codigo << "] " << descripcion << "\n";
}

// ─── Callback de redimensión ──────────────────────────────────
static void framebufferSizeCallback(GLFWwindow* ventana, int ancho, int alto) {
    auto* juego = static_cast<Game*>(glfwGetWindowUserPointer(ventana));
    if (juego) juego->onResize(ancho, alto);
}

// ─── Callback de teclado ──────────────────────────────────────
static void keyCallback(GLFWwindow* ventana, int key, int scancode, int action, int mods) {
    auto* juego = static_cast<Game*>(glfwGetWindowUserPointer(ventana));
    if (juego) juego->onKey(key, scancode, action, mods);
}

// ─── Callback de texto (para la terminal) ────────────────────
static void charCallback(GLFWwindow* ventana, unsigned int codepoint) {
    auto* juego = static_cast<Game*>(glfwGetWindowUserPointer(ventana));
    if (juego) juego->onChar(codepoint);
}

int main() {
    // ── Inicializar GLFW ──────────────────────────────────────
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        std::cerr << "[FATAL] No se pudo inicializar GLFW\n";
        return -1;
    }

    // ── Configurar contexto OpenGL 3.3 Core ───────────────────
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 0); // sin MSAA (píxeles nítidos)
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* ventana = glfwCreateWindow(WINDOW_W, WINDOW_H, TITULO, nullptr, nullptr);
    if (!ventana) {
        std::cerr << "[FATAL] No se pudo crear la ventana\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(ventana);
    glfwSwapInterval(1); // VSync activado

    // ── Cargar GLAD ───────────────────────────────────────────
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "[FATAL] No se pudo cargar GLAD\n";
        glfwDestroyWindow(ventana);
        glfwTerminate();
        return -1;
    }
    std::cout << "[INFO] OpenGL " << glGetString(GL_VERSION) << "\n";
    std::cout << "[INFO] GPU: "   << glGetString(GL_RENDERER) << "\n";

    // ── Crear el juego y registrar callbacks ──────────────────
    Game juego(ventana, WINDOW_W, WINDOW_H);
    glfwSetWindowUserPointer(ventana, &juego);
    glfwSetFramebufferSizeCallback(ventana, framebufferSizeCallback);
    glfwSetKeyCallback(ventana, keyCallback);
    glfwSetCharCallback(ventana, charCallback);

    if (!juego.init()) {
        std::cerr << "[FATAL] Error al inicializar el juego\n";
        glfwDestroyWindow(ventana);
        glfwTerminate();
        return -1;
    }

    // ── Game loop principal ───────────────────────────────────
    double tiempoAnterior = glfwGetTime();
    constexpr double PASO_FIJO = 1.0 / 60.0; // física a 60 Hz fijo
    double acumulador = 0.0;

    while (!glfwWindowShouldClose(ventana)) {
        double tiempoActual = glfwGetTime();
        double delta = tiempoActual - tiempoAnterior;
        tiempoAnterior = tiempoActual;

        // Limitar delta para evitar "death spiral"
        if (delta > 0.05) delta = 0.05;
        acumulador += delta;

        // Eventos de entrada
        glfwPollEvents();

        // Actualización con paso fijo
        while (acumulador >= PASO_FIJO) {
            juego.update(static_cast<float>(PASO_FIJO));
            acumulador -= PASO_FIJO;
        }

        // Interpolación para el render (alpha)
        float alpha = static_cast<float>(acumulador / PASO_FIJO);
        juego.render(alpha);

        glfwSwapBuffers(ventana);
    }

    // ── Limpieza ──────────────────────────────────────────────
    juego.shutdown();
    glfwDestroyWindow(ventana);
    glfwTerminate();
    return 0;
}
