#include "Game.h"
#include "Renderer.h"
#include "TileMap.h"
#include "Player.h"
#include "Terminal.h"
#include "DialogSystem.h"
#include "EntityManager.h"
#include <iostream>
#include "../external/stb/stb_image.h"

GLuint Game::loadTexture(const char* path) {
    GLuint textureID;
    glGenTextures(1, &textureID);
    int width, height, nrChannels;
    
    // Invertir el eje Y para OpenGL
    stbi_set_flip_vertically_on_load(false); 
    unsigned char *data = stbi_load(path, &width, &height, &nrChannels, 0);
    
    if (data) {
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        stbi_image_free(data);
    }
    return textureID;
}

// ─────────────────────────────────────────────────────────────
Game::Game(GLFWwindow* ventana, int anchoVentana, int altoVentana)
    : m_ventana(ventana)
    , m_anchoVentana(anchoVentana)
    , m_altoVentana(altoVentana)
{}

Game::~Game() = default;

// ─────────────────────────────────────────────────────────────
bool Game::init() {
    std::cout << "[Game] Inicializando subsistemas...\n";

    playerTexture = loadTexture("assets/penguin-gray.png");
    if (playerTexture == 0) {
        std::cerr << "[Game] ERROR: No se pudo cargar la textura del jugador\n";
        return false;
    }

    // Renderer (FBO + shaders + postproceso CRT)
    m_renderer = std::make_unique<Renderer>(m_anchoVentana, m_altoVentana);
    if (!m_renderer->init()) {
        std::cerr << "[Game] ERROR: Renderer falló al inicializar\n";
        return false;
    }

    // Mapa del sector 0 (/boot)
    m_tilemap = std::make_unique<TileMap>();
    if (!m_tilemap->cargarSector(0)) {
        std::cerr << "[Game] ERROR: TileMap no pudo cargar sector 0\n";
        return false;
    }

    // Jugador (empieza en tile 2,2)
    m_player = std::make_unique<Player>(2.0f, 2.0f, playerTexture);

    // EntityManager (NPCs, enemigos, items)
    m_entityManager = std::make_unique<EntityManager>();
    m_entityManager->cargarSector(0);

    // Terminal (panel inferior)
    m_terminal = std::make_unique<Terminal>();
    m_terminal->init();
    m_terminal->print("Servidor FRANKENSTEIN — sector /boot iniciado.", Terminal::Color::SISTEMA);
    m_terminal->print("Usa WASD para moverte. TAB abre/cierra la terminal.", Terminal::Color::PISTA);
    m_terminal->print("Escribe 'help' para ver los comandos disponibles.", Terminal::Color::PISTA);

    // Sistema de diálogos
    m_dialogSystem = std::make_unique<DialogSystem>();

    // Estado inicial
    m_estado = EstadoJuego::EXPLORACION;

    std::cout << "[Game] Todo listo.\n";
    return true;
}

// ─────────────────────────────────────────────────────────────
void Game::update(float dt) {
    switch (m_estado) {
        case EstadoJuego::EXPLORACION:
            procesarInputMovimiento(dt);
            m_player->update(dt, *m_tilemap);
            m_entityManager->update(dt, m_player->getPosicion(), *m_dialogSystem);
            // Daño por contacto con enemigos
            if (m_entityManager->hayEnemigo(m_player->getPosicion())) {
                // TODO: sistema de daño con cooldown
            }
            break;

        case EstadoJuego::TERMINAL:
            // La terminal procesa su propia cola de texto
            m_terminal->update(dt);
            break;

        case EstadoJuego::DIALOGO:
            m_dialogSystem->update(dt);
            break;

        case EstadoJuego::RITMO:
            // TODO: RhythmSystem::update(dt)
            break;

        default:
            break;
    }
}

// ─────────────────────────────────────────────────────────────
void Game::render(float alpha) {
    // 1. Dibujar escena al FBO de baja resolución (320×240)
    m_renderer->iniciarEscena();

    m_tilemap->render(*m_renderer);
    m_entityManager->render(*m_renderer);
    m_player->render(*m_renderer, alpha);

    // 2. Postproceso CRT y presentar en pantalla real
    m_renderer->presentar();

    // 3. Elementos de UI (sobre el postproceso)
    if (m_terminalVisible || m_estado == EstadoJuego::TERMINAL) {
        m_terminal->render(*m_renderer);
    }
    if (m_estado == EstadoJuego::DIALOGO) {
        m_dialogSystem->render(*m_renderer);
    }
    renderHUD();
}

// ─────────────────────────────────────────────────────────────
void Game::renderHUD() {
    // HP, XP, sector actual — implementado con el TextRenderer del Renderer
    std::string hud = "HP:" + std::to_string(m_hp)
                    + "  XP:" + std::to_string(m_xp)
                    + "  SECTOR:/boot";
    m_renderer->dibujarTexto(hud, 8, 8, 0.8f, {0.0f, 1.0f, 0.53f});
}

// ─────────────────────────────────────────────────────────────
void Game::shutdown() {
    std::cout << "[Game] Cerrando...\n";
    m_renderer->shutdown();
}

// ─────────────────────────────────────────────────────────────
void Game::setEstado(EstadoJuego e) {
    m_estado = e;
    if (e == EstadoJuego::TERMINAL) m_terminalVisible = true;
    if (e == EstadoJuego::EXPLORACION) m_terminalVisible = false;
}

// ─────────────────────────────────────────────────────────────
void Game::matarEntidad(const std::string& id) {
    if (m_entityManager) m_entityManager->matarEntidad(id);
}

void Game::cambiarSector(int nuevoSector) {
    m_sectorActual = nuevoSector;
    m_tilemap->cargarSector(nuevoSector);
    m_entityManager->cargarSector(nuevoSector);
}

// ─────────────────────────────────────────────────────────────
void Game::procesarInputMovimiento(float dt) {
    glm::vec2 dir(0.0f);
    if (glfwGetKey(m_ventana, GLFW_KEY_W) == GLFW_PRESS ||
        glfwGetKey(m_ventana, GLFW_KEY_UP) == GLFW_PRESS)      dir.y -= 1.0f;
    if (glfwGetKey(m_ventana, GLFW_KEY_S) == GLFW_PRESS ||
        glfwGetKey(m_ventana, GLFW_KEY_DOWN) == GLFW_PRESS)    dir.y += 1.0f;
    if (glfwGetKey(m_ventana, GLFW_KEY_A) == GLFW_PRESS ||
        glfwGetKey(m_ventana, GLFW_KEY_LEFT) == GLFW_PRESS)    dir.x -= 1.0f;
    if (glfwGetKey(m_ventana, GLFW_KEY_D) == GLFW_PRESS ||
        glfwGetKey(m_ventana, GLFW_KEY_RIGHT) == GLFW_PRESS)   dir.x += 1.0f;

    m_player->mover(dir, dt);
}

// ─────────────────────────────────────────────────────────────
void Game::onResize(int ancho, int alto) {
    m_anchoVentana = ancho;
    m_altoVentana  = alto;
    m_renderer->redimensionar(ancho, alto);
}

// ─────────────────────────────────────────────────────────────
void Game::onKey(int key, int scancode, int action, int mods) {
    (void)scancode; (void)mods;

    // E: interactuar con NPC cercano
    if (key == GLFW_KEY_E && action == GLFW_PRESS &&
        m_estado == EstadoJuego::EXPLORACION) {
        bool inicio = m_entityManager->interactuar(m_player->getPosicion(), *m_dialogSystem);
        if (inicio) setEstado(EstadoJuego::DIALOGO);
        return;
    }

    // TAB: alternar terminal
    if (key == GLFW_KEY_TAB && action == GLFW_PRESS) {
        m_terminalVisible = !m_terminalVisible;
        setEstado(m_terminalVisible ? EstadoJuego::TERMINAL : EstadoJuego::EXPLORACION);
        return;
    }
    // ESC: cerrar diálogos / pausa
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        if (m_estado == EstadoJuego::DIALOGO)   setEstado(EstadoJuego::EXPLORACION);
        else if (m_estado == EstadoJuego::TERMINAL) setEstado(EstadoJuego::EXPLORACION);
        return;
    }
    // ENTER en terminal: ejecutar comando
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS &&
        m_estado == EstadoJuego::TERMINAL) {
        m_terminal->ejecutarComando(*this);
        return;
    }
    // Backspace en terminal
    if (key == GLFW_KEY_BACKSPACE && action != GLFW_RELEASE &&
        m_estado == EstadoJuego::TERMINAL) {
        m_terminal->borrarCaracter();
        return;
    }
    // ENTER en diálogo: avanzar
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS &&
        m_estado == EstadoJuego::DIALOGO) {
        m_dialogSystem->avanzar();
        if (m_dialogSystem->terminado()) setEstado(EstadoJuego::EXPLORACION);
        return;
    }
    if (m_estado == EstadoJuego::EXPLORACION) {
        if (action == GLFW_PRESS || action == GLFW_RELEASE) {
            glm::vec2 dir(0.0f);
            
            // Verificamos el estado actual de las teclas
            if (glfwGetKey(m_ventana, GLFW_KEY_W) == GLFW_PRESS) dir.y -= 1.0f;
            if (glfwGetKey(m_ventana, GLFW_KEY_S) == GLFW_PRESS) dir.y += 1.0f;
            if (glfwGetKey(m_ventana, GLFW_KEY_A) == GLFW_PRESS) dir.x -= 1.0f;
            if (glfwGetKey(m_ventana, GLFW_KEY_D) == GLFW_PRESS) dir.x += 1.0f;
            
            m_player->mover(dir, 0.0f);
        }
    }
}

// ─────────────────────────────────────────────────────────────
void Game::onChar(unsigned int codepoint) {
    if (m_estado == EstadoJuego::TERMINAL) {
        m_terminal->agregarCaracter(static_cast<char>(codepoint));
    }
}
