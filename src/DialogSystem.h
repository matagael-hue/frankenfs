#pragma once
#include <string>
#include <vector>
#include <glm/glm.hpp>

class Renderer;

// ─── Una entrada de diálogo ───────────────────────────────────
struct LineaDialogo {
    std::string personaje;
    std::string texto;
};

// ─────────────────────────────────────────────────────────────
class DialogSystem {
public:
    DialogSystem() = default;

    void iniciarDialogo(const std::string& personaje,
                        const std::vector<std::string>& lineas);
    void avanzar();
    void update(float dt);
    void render(Renderer& renderer) const;

    bool terminado()  const { return m_terminado; }
    bool estaActivo() const { return !m_terminado; }

private:
    std::vector<LineaDialogo> m_lineas;
    int   m_indice     = 0;
    bool  m_terminado  = true;

    // Efecto typewriter
    float m_timerLetra = 0.0f;
    int   m_letrasVisibles = 0;
};
