#pragma once
#include <string>
#include <vector>
#include <functional>
#include <unordered_map>

class Renderer;
class Game;

// ─────────────────────────────────────────────────────────────
class Terminal {
public:
    enum class Color { NORMAL, EXITO, ERROR, SISTEMA, PISTA, LORE, COMANDO };

    struct Linea {
        std::string texto;
        Color       color;
    };

    Terminal();
    void init();
    void update(float dt);
    void render(Renderer& renderer) const;

    // Input
    void agregarCaracter(char c);
    void borrarCaracter();
    void ejecutarComando(Game& juego);

    // Output
    void print(const std::string& texto, Color color = Color::NORMAL);
    void limpiar() { m_lineas.clear(); }

    const std::string& getLineaActual() const { return m_lineaActual; }

private:
    void registrarComandos();
    void procesarComando(const std::string& linea, Game& juego);

    // Historial de salida (máximo 200 líneas)
    std::vector<Linea> m_lineas;
    std::string        m_lineaActual;

    // Historial de comandos (flecha arriba)
    std::vector<std::string> m_historial;
    int                      m_idxHistorial = -1;

    // Comandos registrados
    using FnComando = std::function<void(const std::vector<std::string>&, Game&)>;
    std::unordered_map<std::string, FnComando> m_comandos;

    // Animación del cursor
    float m_timerCursor = 0.0f;
    bool  m_cursorVisible = true;
};
