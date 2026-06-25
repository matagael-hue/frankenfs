#include "Game.h"
#include "Renderer.h"
#include "TileMap.h"
#include "Player.h"
#include "Terminal.h"
#include "DialogSystem.h"
#include "EntityManager.h"
#include <iostream>
#include <cmath>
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
    m_estado = EstadoJuego::INTRO;
    m_timerIntro = 0.0f;
    m_faseIntro  = 0;
    m_alphaIntro = 0.0f;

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
            // Camara sigue al jugador
            {
                auto pos = m_player->getPosicion();
                m_renderer->setCamara(pos.x + 8, pos.y + 8);
            }
            // Dialogo de item activo -> cambiar estado
            if (m_dialogSystem->estaActivo())
                setEstado(EstadoJuego::DIALOGO);
            // Dano por contacto con enemigos (con cooldown)
            if (!m_invulnerable && m_entityManager->hayEnemigo(m_player->getPosicion())) {
                recibirDano(1);
            }
            // Cooldown de invulnerabilidad
            if (m_invulnerable) {
                m_cooldownDano  -= dt;
                m_timerParpadeo -= dt;
                if (m_timerParpadeo <= 0.0f) {
                    m_timerParpadeo  = 0.1f;
                    m_parpadeoVisible = !m_parpadeoVisible;
                }
                if (m_cooldownDano <= 0.0f) {
                    m_invulnerable   = false;
                    m_parpadeoVisible= true;
                }
            }
            break;

        case EstadoJuego::INTRO:
            m_timerIntro += dt;
            // Secuencia: logo 1s -> titulo 1s -> subtitulo 1s -> instruccion 1.5s -> juego
            if (m_timerIntro > 4.5f) {
                setEstado(EstadoJuego::EXPLORACION);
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
    // ── Pantalla de intro (no usa FBO) ───────────────────────
    if (m_estado == EstadoJuego::INTRO) {
        renderIntro();
        return;
    }

    // 1. Dibujar escena al FBO de baja resolucion (320x240)
    m_renderer->iniciarEscena();

    m_tilemap->render(*m_renderer);
    m_entityManager->render(*m_renderer);
    // Parpadeo al recibir dano
    if (m_parpadeoVisible)
        m_player->render(*m_renderer, alpha);

    // 2. Postproceso CRT y presentar en pantalla real
    m_renderer->presentar();

    // 3. Elementos de UI (sobre el postproceso)
    // Game Over overlay
    if (m_estado == EstadoJuego::GAME_OVER) {
        float W = (float)m_anchoVentana;
        float H = (float)m_altoVentana;
        m_renderer->dibujarRect(0, 0, W, H, {0.0f, 0.0f, 0.0f, 0.7f});
        m_renderer->dibujarTexto("KERNEL PANIC",
            W*0.5f - 180.0f, H*0.42f, 4.0f, {1.0f, 0.1f, 0.1f});
        m_renderer->dibujarTexto("El sistema colapso.",
            W*0.5f - 130.0f, H*0.56f, 1.5f, {0.8f, 0.3f, 0.3f});
        m_renderer->dibujarTexto("Presiona R para reiniciar",
            W*0.5f - 175.0f, H*0.65f, 1.3f, {0.5f, 0.5f, 0.5f});
    }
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

void Game::recibirDano(int cantidad) {
    if (m_invulnerable) return;
    m_hp -= cantidad;
    if (m_hp < 0) m_hp = 0;
    m_invulnerable  = true;
    m_cooldownDano  = 1.5f; // 1.5 segundos de invulnerabilidad
    m_timerParpadeo = 0.1f;
    if (m_hp <= 0) setEstado(EstadoJuego::GAME_OVER);
}

bool Game::abrirPuerta(const std::string& cmd) {
    // chmod 777 abre la puerta del sector actual
    if (cmd == "chmod 777" || cmd == "chmod 777 /sector/door") {
        m_puerta0Abierta = true;
        return true;
    }
    return false;
}

void Game::ganarXP(int cantidad) {
    m_xp += cantidad;
}

void Game::renderIntro() {
    // Fondo negro
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    float t = m_timerIntro;
    float W = (float)m_anchoVentana;
    float H = (float)m_altoVentana;

    // Fase 0 (0-1s): FRANKEN aparece
    if (t > 0.3f) {
        float a = std::min(1.0f, (t - 0.3f) / 0.5f);
        m_renderer->dibujarTexto("FRANKEN/FS",
            W * 0.5f - 200.0f, H * 0.38f, 5.0f * a,
            {0.0f, 1.0f * a, 0.53f * a});
    }
    // Fase 1 (1-2s): subtitulo
    if (t > 1.2f) {
        float a = std::min(1.0f, (t - 1.2f) / 0.5f);
        m_renderer->dibujarTexto("Linux RPG - Aprende la terminal jugando",
            W * 0.5f - 290.0f, H * 0.52f, 1.4f,
            {0.0f * a, 0.7f * a, 0.4f * a});
    }
    // Fase 2 (2-3s): version
    if (t > 2.0f) {
        float a = std::min(1.0f, (t - 2.0f) / 0.4f);
        m_renderer->dibujarTexto("v0.1 - Sector /boot",
            W * 0.5f - 130.0f, H * 0.61f, 1.1f,
            {0.4f * a, 0.4f * a, 0.4f * a});
    }
    // Fase 3 (3s+): presiona enter
    if (t > 3.0f) {
        float pulso = std::sin(t * 4.0f) * 0.4f + 0.6f;
        m_renderer->dibujarTexto("Presiona ENTER para comenzar",
            W * 0.5f - 200.0f, H * 0.73f, 1.3f,
            {0.0f, pulso, pulso * 0.5f});
    }

    // Lineas decorativas verdes
    for (int i = 0; i < 3; i++) {
        float y = H * 0.44f + i * 3.0f;
        float a = std::min(1.0f, t * 1.5f);
        m_renderer->dibujarRect(W * 0.5f - 220.0f, y, 440.0f * a, 1.0f,
            {0.0f, 1.0f * a, 0.53f * a, 0.6f});
    }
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

    // ENTER en intro: saltar al juego
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS &&
        m_estado == EstadoJuego::INTRO) {
        setEstado(EstadoJuego::EXPLORACION);
        return;
    }

    // E: interactuar con NPC cercano
    if (key == GLFW_KEY_E && action == GLFW_PRESS &&
        m_estado == EstadoJuego::EXPLORACION) {
        bool inicio = m_entityManager->interactuar(m_player->getPosicion(), *m_dialogSystem);
        if (inicio) setEstado(EstadoJuego::DIALOGO);
        return;
    }

    // R: reiniciar en game over
    if (key == GLFW_KEY_R && action == GLFW_PRESS &&
        m_estado == EstadoJuego::GAME_OVER) {
        m_hp    = m_hpMax;
        m_xp    = 0;
        m_invulnerable = false;
        m_player = std::make_unique<Player>(2.0f, 2.0f, playerTexture);
        m_entityManager->cargarSector(0);
        setEstado(EstadoJuego::EXPLORACION);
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
