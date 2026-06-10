#pragma once
#include <glad/glad.h> // <--- ESTO ES LO QUE FALTA
#include <glm/glm.hpp>
#include "Renderer.h"
#include "TileMap.h"

class Renderer;
class TileMap;

// ─────────────────────────────────────────────────────────────
class Player {
public:
    static constexpr float VELOCIDAD     = 60.0f; // píxeles/segundo
    static constexpr float TAMANIO_TILE  = 16.0f;

    // Posición en unidades de tile
    Player(float tileX, float tileY, GLuint textureID);

    void mover(glm::vec2 direccion, float dt);
    void update(float dt, const TileMap& mapa);
    void render(Renderer& renderer, float alpha) const;

    glm::vec2 getPosicion()     const { return m_pos; }
    glm::vec2 getPosAnterior()  const { return m_posAnterior; }
    glm::ivec2 getTile()        const;

private:
    glm::vec2 m_pos;          // posición actual en píxeles
    glm::vec2 m_posAnterior;  // posición del frame anterior (interpolación)
    glm::vec2 m_velocidad;

    GLuint m_textureID;

    // Animación
    int   m_frameAnim    = 0;
    float m_timerAnim    = 0.0f;
    int   m_direccionFace= 0; // 0=abajo 1=arriba 2=izq 3=der
};
