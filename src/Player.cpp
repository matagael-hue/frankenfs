#include "Player.h"
#include "Renderer.h"
#include "TileMap.h"
#include <glm/glm.hpp>
#include <cmath>

Player::Player(float tileX, float tileY)
    : m_pos(tileX * TAMANIO_TILE, tileY * TAMANIO_TILE)
    , m_posAnterior(m_pos)
    , m_velocidad(0.0f)
{}

// ─────────────────────────────────────────────────────────────
void Player::mover(glm::vec2 direccion, float dt) {
    // Normalizar para que la diagonal no sea más rápida
    float len = glm::length(direccion);
    if (len > 0.001f) {
        direccion /= len;
        m_velocidad = direccion * VELOCIDAD;

        // Determinar dirección visual
        if (std::abs(direccion.x) > std::abs(direccion.y))
            m_direccionFace = (direccion.x > 0) ? 3 : 2;
        else
            m_direccionFace = (direccion.y > 0) ? 0 : 1;
    } else {
        m_velocidad = glm::vec2(0.0f);
    }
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
            m_frameAnim = (m_frameAnim + 1) % 4;
        }
    } else {
        m_frameAnim = 0;
    }
}

// ─────────────────────────────────────────────────────────────
void Player::render(Renderer& renderer, float alpha) const {
    // Interpolación de posición para movimiento suave
    glm::vec2 posRender = m_posAnterior + (m_pos - m_posAnterior) * alpha;

    // Dibujar cuadrado de color cian como placeholder
    // (reemplazar con dibujarSprite() cuando haya spritesheet)
    renderer.dibujarRect(posRender.x + 1, posRender.y + 1,
                         TAMANIO_TILE - 2, TAMANIO_TILE - 2,
                         {0.0f, 1.0f, 0.8f, 1.0f}); // #00FFCC

    // Indicador de dirección (pequeño píxel)
    glm::vec2 offsets[] = {{4, 0}, {4, 10}, {0, 4}, {10, 4}};
    glm::vec2 off = offsets[m_direccionFace];
    renderer.dibujarRect(posRender.x + off.x, posRender.y + off.y,
                         4, 4, {1.0f, 1.0f, 1.0f, 0.8f});
}

// ─────────────────────────────────────────────────────────────
glm::ivec2 Player::getTile() const {
    return glm::ivec2(
        static_cast<int>(m_pos.x / TAMANIO_TILE),
        static_cast<int>(m_pos.y / TAMANIO_TILE)
    );
}
