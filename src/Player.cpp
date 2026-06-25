#include "Player.h"
#include "Renderer.h"
#include "TileMap.h"
#include <glm/glm.hpp>
#include <cmath>
#include <iostream>
Player::Player(float tileX, float tileY, GLuint textureID)
    : m_pos(tileX * TAMANIO_TILE, tileY * TAMANIO_TILE)
    , m_posAnterior(m_pos)
    , m_velocidad(0.0f)
    , m_textureID(textureID)
{}

// ─────────────────────────────────────────────────────────────
void Player::mover(glm::vec2 direccion, float dt) {
    // 1. Si NO hay movimiento, no cambiamos la dirección visual (mantenemos la última)
    if (glm::length(direccion) < 0.1f) {
        m_velocidad = glm::vec2(0.0f);
        return; // Salimos sin cambiar m_direccionFace
    }

    // 2. Si HAY movimiento, normalizamos y calculamos la dirección
    direccion = glm::normalize(direccion);
    m_velocidad = direccion * VELOCIDAD;

    // 3. Mapeo estricto a las 4 filas de tu PNG
    // Asumimos: 0=Frente(S), 1=Atras(W), 2=Izquierda(A), 3=Derecha(D)
if (std::abs(direccion.x) > std::abs(direccion.y)) {
    m_direccionFace = (direccion.x > 0) ? 1 : 3; // der=fila0, izq=fila1
} else {
    m_direccionFace = (direccion.y > 0) ? 2 : 0; // abajo=fila3, arriba=fila2
}
    
    std::cout << "DEBUG: Direccion=(" << direccion.x << "," << direccion.y 
              << ") -> Fila Spritesheet: " << m_direccionFace << std::endl;
}
// ─────────────────────────────────────────────────────────────
void Player::update(float dt, const TileMap& mapa) {
    m_posAnterior = m_pos;

    // Mover en X y comprobar colisión
    glm::vec2 nuevaPos = m_pos + m_velocidad * dt;

    // AABB muy simple contra tiles sólidos
    // El jugador ocupa 12×12 píxeles centrado en su tile
    constexpr float MARGEN = 2.0f;
    float izq  = nuevaPos.x + MARGEN;
    float der  = nuevaPos.x + TAMANIO_TILE - MARGEN;
    float arr  = nuevaPos.y + MARGEN;
    float abj  = nuevaPos.y + TAMANIO_TILE - MARGEN;

    // Comprobar X
    if (m_velocidad.x != 0) {
        float checkX = (m_velocidad.x > 0) ? der : izq;
        if (!mapa.esSolido(checkX, m_pos.y + MARGEN) &&
            !mapa.esSolido(checkX, m_pos.y + TAMANIO_TILE - MARGEN)) {
            m_pos.x = nuevaPos.x;
        }
    }
    // Comprobar Y
    if (m_velocidad.y != 0) {
        float checkY = (m_velocidad.y > 0) ? abj : arr;
        if (!mapa.esSolido(m_pos.x + MARGEN,             checkY) &&
            !mapa.esSolido(m_pos.x + TAMANIO_TILE - MARGEN, checkY)) {
            m_pos.y = nuevaPos.y;
        }
    }

    // Animación de caminata
    if (glm::length(m_velocidad) > 0.1f) {
        m_timerAnim += dt;
        if (m_timerAnim > 0.15f) {
            m_timerAnim = 0.0f;
            m_frameAnim = (m_frameAnim + 1) % 3;
        }
    } else {
        m_frameAnim = 0;
    }
}

// ─────────────────────────────────────────────────────────────
void Player::render(Renderer& renderer, float alpha) const {
    glm::vec2 posRender = m_posAnterior + (m_pos - m_posAnterior) * alpha;

 float anchoFrame = 1.0f / 3.0f;
float altoFrame  = 1.0f / 4.0f;
float p = 0.005f;

float u0 = (m_frameAnim * anchoFrame) + p;
float u1 = u0 + anchoFrame - (p * 2.0f);

// Filas de arriba hacia abajo (sin flip)
float v0 = (m_direccionFace * altoFrame) + p;
float v1 = v0 + altoFrame - (p * 2.0f);

    // El sprite ocupa 2x2 tiles en el FBO (32x32 px) — ajusta segun tu PNG
    renderer.dibujarSprite(m_textureID,
                           posRender.x - TAMANIO_TILE * 0.5f,  // centrar en tile
                           posRender.y - TAMANIO_TILE * 0.5f,
                           TAMANIO_TILE * 2.0f,                 // 32px ancho
                           TAMANIO_TILE * 2.0f,                 // 32px alto
                           u0, v0, u1, v1, 0.0f, {1,1,1,1});
}
// ─────────────────────────────────────────────────────────────
glm::ivec2 Player::getTile() const {
    return glm::ivec2(
        static_cast<int>(m_pos.x / TAMANIO_TILE),
        static_cast<int>(m_pos.y / TAMANIO_TILE)
    );
}
