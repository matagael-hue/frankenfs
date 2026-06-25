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

    // Caja de dialogo — coordenadas de ventana 1280x960
    // Con FreeType 16px: nombre=22px, texto=22px, padding generoso
    constexpr float BOX_X = 60.0f;
    constexpr float BOX_Y = 60.0f;
    constexpr float BOX_W = 1100.0f;
    constexpr float BOX_H = 140.0f;

    // Fondo oscuro semitransparente
    renderer.dibujarRect(BOX_X, BOX_Y, BOX_W, BOX_H,
        {0.020f, 0.055f, 0.035f, 0.97f});

    // Bordes verdes
    renderer.dibujarRect(BOX_X,           BOX_Y,            BOX_W, 2, {0.0f, 1.0f, 0.533f, 1.0f});
    renderer.dibujarRect(BOX_X,           BOX_Y + BOX_H - 2,BOX_W, 2, {0.0f, 1.0f, 0.533f, 1.0f});
    renderer.dibujarRect(BOX_X,           BOX_Y,            2, BOX_H, {0.0f, 1.0f, 0.533f, 1.0f});
    renderer.dibujarRect(BOX_X + BOX_W-2, BOX_Y,            2, BOX_H, {0.0f, 1.0f, 0.533f, 1.0f});

    // Linea separadora bajo el nombre
    renderer.dibujarRect(BOX_X + 8, BOX_Y + 38, BOX_W - 16, 1,
        {0.0f, 1.0f, 0.533f, 0.3f});

    const auto& linea = m_lineas[m_indice];

    // Nombre del personaje (FreeType 16px, escala 1.2 = ~19px)
    renderer.dibujarTexto(linea.personaje + ":",
        BOX_X + 16, BOX_Y + 22, 1.2f, {1.0f, 0.667f, 0.0f});

    // Texto principal con typewriter (escala 1.0 = 16px)
    std::string mostrar = linea.texto.substr(0, m_letrasVisibles);
    renderer.dibujarTexto(mostrar,
        BOX_X + 16, BOX_Y + 60, 1.0f, {0.85f, 1.0f, 0.88f});

    // Indicador [ ENTER ] cuando el texto esta completo
    if (m_letrasVisibles >= (int)linea.texto.size()) {
        renderer.dibujarTexto("[ ENTER ]",
            BOX_X + BOX_W - 120, BOX_Y + BOX_H - 24, 1.0f,
            {0.0f, 1.0f, 0.533f});
    }
}
