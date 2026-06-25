#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <memory>
#include <string>
#include <iostream>
// Forward declarations
class Renderer;
class TileMap;
class Player;
class EntityManager;
class Terminal;
class DialogSystem;

// ─── Estados del juego ────────────────────────────────────────
enum class EstadoJuego {
    EXPLORACION,   // el jugador se mueve libremente
    TERMINAL,      // el jugador está escribiendo en la terminal
    DIALOGO,       // se muestra un diálogo de NPC
    RITMO,         // puzzle de ritmo/pánico activo
    PAUSA,
    GAME_OVER
};

// ─────────────────────────────────────────────────────────────
class Game {
public:
    Game(GLFWwindow* ventana, int anchoVentana, int altoVentana);
    ~Game();

    // Sin copia
    Game(const Game&)            = delete;
    Game& operator=(const Game&) = delete;

    bool init();
    void update(float dt);
    void render(float alpha);
    void shutdown();

    // Callbacks desde main
    void onResize(int ancho, int alto);
    void onKey(int key, int scancode, int action, int mods);
    void onChar(unsigned int codepoint);

    // Accesores para otros sistemas
    EstadoJuego getEstado() const { return m_estado; }
    void        setEstado(EstadoJuego e);
    int         getSectorActual() const { return m_sectorActual; }
    void        cambiarSector(int nuevoSector);
    void        matarEntidad(const std::string& id);

private:
    void procesarInputMovimiento(float dt);
    void renderHUD();
    // En la sección private de la clase Game:
GLuint playerTexture;
    GLuint loadTexture(const char* path); 

    GLFWwindow* m_ventana = nullptr;
    int m_anchoVentana = 0;
    int m_altoVentana = 0;

    EstadoJuego m_estado = EstadoJuego::EXPLORACION;
    int  m_sectorActual    = 0;
    int  m_xp              = 0;
    int  m_hp              = 10;
    int  m_hpMax           = 10;
    bool m_terminalVisible = false;

    // ── Subsistemas (ownership con unique_ptr) ────────────────
    std::unique_ptr<Renderer>      m_renderer;
    std::unique_ptr<TileMap>       m_tilemap;
    std::unique_ptr<Player>        m_player;
    std::unique_ptr<EntityManager> m_entityManager;
    std::unique_ptr<Terminal>      m_terminal;
    std::unique_ptr<DialogSystem>  m_dialogSystem;
};
