#include "DialogSystem.h"
#include "Renderer.h"
#include <algorithm>

void DialogSystem::iniciarDialogo(const std::string& personaje,
                                   const std::vector<std::string>& lineas) {
    m_lineas.clear();
    for (auto& t : lineas)
        m_lineas.push_back({personaje, t});
    m_indice        = 0;
    m_terminado     = lineas.empty();
    m_letrasVisibles= 0;
    m_timerLetra    = 0.0f;
}

void DialogSystem::avanzar() {
    if (m_terminado) return;
    // Si el typewriter no ha terminado, mostrarlo completo
    if (m_letrasVisibles < (int)m_lineas[m_indice].texto.size()) {
        m_letrasVisibles = (int)m_lineas[m_indice].texto.size();
        return;
    }
    m_indice++;
    if (m_indice >= (int)m_lineas.size()) {
        m_terminado = true;
    } else {
        m_letrasVisibles = 0;
        m_timerLetra     = 0.0f;
    }
}

void DialogSystem::update(float dt) {
    if (m_terminado) return;
    m_timerLetra += dt;
    constexpr float VELOCIDAD_LETRA = 0.03f; // segundos por letra
    while (m_timerLetra >= VELOCIDAD_LETRA &&
           m_letrasVisibles < (int)m_lineas[m_indice].texto.size()) {
        m_timerLetra -= VELOCIDAD_LETRA;
        m_letrasVisibles++;
    }
}

void DialogSystem::render(Renderer& renderer) const {
    if (m_terminado) return;

    // Caja de diálogo en la parte superior del viewport
    constexpr float BOX_X = 20.0f;
    constexpr float BOX_Y = 20.0f;
    constexpr float BOX_W = 600.0f;
    constexpr float BOX_H = 80.0f;

    // Fondo
    renderer.dibujarRect(BOX_X, BOX_Y, BOX_W, BOX_H,
        {0.051f, 0.102f, 0.071f, 0.95f});
    // Borde
    renderer.dibujarRect(BOX_X,           BOX_Y,            BOX_W, 1, {0.0f, 1.0f, 0.533f, 1.0f});
    renderer.dibujarRect(BOX_X,           BOX_Y + BOX_H -1, BOX_W, 1, {0.0f, 1.0f, 0.533f, 1.0f});
    renderer.dibujarRect(BOX_X,           BOX_Y,            1, BOX_H, {0.0f, 1.0f, 0.533f, 1.0f});
    renderer.dibujarRect(BOX_X + BOX_W-1, BOX_Y,            1, BOX_H, {0.0f, 1.0f, 0.533f, 1.0f});

    const auto& linea = m_lineas[m_indice];

    // Nombre del personaje
    renderer.dibujarTexto(linea.personaje + ":",
        BOX_X + 8, BOX_Y + 8, 1.5f, {1.0f, 0.667f, 0.0f});

    // Texto (typewriter)
    std::string mostrar = linea.texto.substr(0, m_letrasVisibles);
    renderer.dibujarTexto(mostrar,
        BOX_X + 8, BOX_Y + 30, 1.5f, {0.8f, 1.0f, 0.867f});

    // Indicador de continuar
    if (m_letrasVisibles >= (int)linea.texto.size()) {
        renderer.dibujarTexto("[ ENTER ]",
            BOX_X + BOX_W - 80, BOX_Y + BOX_H - 18, 1.2f, {0.0f, 1.0f, 0.533f});
    }
}
