#include "TileMap.h"
#include "Renderer.h"
#include <cmath>
#include <iostream>

// ─── Mapa del sector 0 (/boot) ────────────────────────────────
// Codificado como enteros para legibilidad en código
// 0=vacío 1=piso 2=pared 3=cable 4=disco 5=puerta 6=datos 7=terminal
static const int SECTOR0[TileMap::MAPA_FILAS][TileMap::MAPA_COLS] = {
    {2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
    {2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
    {2,1,4,4,4,4,1,1,1,1,1,1,1,2,1,1,3,3,3,3,1,1,1,1,1,1,1,4,4,4,4,4,4,1,1,1,1,1,1,1,1,2},
    {2,1,4,1,1,4,1,1,1,7,1,1,1,2,1,1,3,1,1,3,1,1,1,1,1,1,1,4,1,1,1,1,4,1,1,1,1,1,1,1,1,2},
    {2,1,4,1,1,4,1,1,1,1,1,1,1,2,1,1,3,1,1,3,1,1,1,1,1,1,1,4,1,1,1,1,4,1,1,1,1,1,1,1,1,2},
    {2,1,4,4,4,4,1,1,1,1,1,1,1,5,1,1,3,3,3,3,1,1,1,1,1,1,1,4,4,4,4,4,4,1,1,1,1,1,1,1,1,2},
    {2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
    {2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
    {2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {2,2,2,2,2,2,2,2,5,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
    {0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,6,6,6,6,6,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,4,1,1,1,1,1,4,0,0,0,0,0,0,0,0,0,0,0,6,1,1,1,1,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,4,1,1,1,1,1,4,0,0,0,0,0,0,0,0,0,0,0,6,1,1,1,1,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,6,6,6,6,6,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
};

// ─────────────────────────────────────────────────────────────
TileMap::TileMap() {
    m_grid = {};
}

// ─────────────────────────────────────────────────────────────
bool TileMap::cargarSector(int sector) {
    const int (*src)[MAPA_COLS] = nullptr;
    if (sector == 0) src = SECTOR0;
    if (!src) return false;

    for (int f = 0; f < MAPA_FILAS; f++)
        for (int c = 0; c < MAPA_COLS; c++)
            m_grid[f][c] = static_cast<TipoTile>(src[f][c]);

    return true;
}

// ─────────────────────────────────────────────────────────────
void TileMap::abrirPuerta(int col, int fila) {
    if (col < 0 || col >= MAPA_COLS || fila < 0 || fila >= MAPA_FILAS) return;
    if (m_grid[fila][col] == TipoTile::PUERTA) {
        m_grid[fila][col] = TipoTile::PISO;
        std::cout << "[TileMap] Puerta abierta en (" << col << "," << fila << ")\n";
    }
}

bool TileMap::esPuerta(int col, int fila) const {
    if (col < 0 || col >= MAPA_COLS || fila < 0 || fila >= MAPA_FILAS) return false;
    return m_grid[fila][col] == TipoTile::PUERTA;
}

// ─────────────────────────────────────────────────────────────
void TileMap::update(float dt) {
    m_tiempoAnim += dt;
}

// ─────────────────────────────────────────────────────────────
bool TileMap::esSolido(float px, float py) const {
    int col  = static_cast<int>(px / TILE_W);
    int fila = static_cast<int>(py / TILE_H);
    if (col < 0 || col >= MAPA_COLS || fila < 0 || fila >= MAPA_FILAS)
        return true; // fuera de mapa = sólido
    auto t = m_grid[fila][col];
    return (t == TipoTile::PARED || t == TipoTile::VACIO || t == TipoTile::PUERTA);
}

// ─────────────────────────────────────────────────────────────
TipoTile TileMap::getTileEn(int col, int fila) const {
    if (col < 0 || col >= MAPA_COLS || fila < 0 || fila >= MAPA_FILAS)
        return TipoTile::VACIO;
    return m_grid[fila][col];
}

TipoTile TileMap::getTileEnPixeles(float px, float py) const {
    return getTileEn(static_cast<int>(px / TILE_W),
                     static_cast<int>(py / TILE_H));
}

// ─────────────────────────────────────────────────────────────
glm::vec4 TileMap::colorTile(TipoTile tipo, float t, int col, int fila) {
    switch(tipo) {
        case TipoTile::PISO:
            return ((col + fila) % 2 == 0)
                ? glm::vec4(0.051f, 0.082f, 0.063f, 1.0f)  // #0d1510
                : glm::vec4(0.055f, 0.102f, 0.071f, 1.0f); // #0e1a12

        case TipoTile::PARED:
            return glm::vec4(0.039f, 0.133f, 0.094f, 1.0f); // #0a2218

        case TipoTile::CABLE: {
            // Cable pulsante
            float pulse = std::sin(t * 3.0f + col * 0.5f) * 0.5f + 0.5f;
            return glm::vec4(0.1f * pulse, 0.05f, 0.188f * pulse, 1.0f);
        }

        case TipoTile::DISCO: {
            bool led = (static_cast<int>(t * 2.0f + col + fila) % 2 == 0);
            return led
                ? glm::vec4(0.063f, 0.165f, 0.094f, 1.0f) // encendido
                : glm::vec4(0.039f, 0.094f, 0.059f, 1.0f); // apagado
        }

        case TipoTile::PUERTA: {
            float blink = std::sin(t * 4.0f) * 0.5f + 0.5f;
            return glm::vec4(1.0f * blink, 0.4f * blink, 0.0f, 1.0f);
        }

        case TipoTile::DATOS: {
            // Flujo animado azul
            float flow = std::fmod(t * 2.0f + col * 0.3f, 1.0f);
            return glm::vec4(0.0f, flow * 0.4f, 1.0f * flow, 1.0f);
        }

        case TipoTile::TERMINAL:
            return glm::vec4(0.0f, 0.102f, 0.039f, 1.0f);

        case TipoTile::VACIO:
        default:
            return glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    }
}

// ─────────────────────────────────────────────────────────────
void TileMap::render(Renderer& renderer) const {
    for (int fila = 0; fila < MAPA_FILAS; fila++) {
        for (int col = 0; col < MAPA_COLS; col++) {
            TipoTile tipo = m_grid[fila][col];
            if (tipo == TipoTile::VACIO) continue;

            float px = col  * TILE_W;
            float py = fila * TILE_H;

            glm::vec4 color = colorTile(tipo, m_tiempoAnim, col, fila);
            renderer.dibujarRect(px, py, TILE_W, TILE_H, color);

            // Detalles adicionales por tipo
            if (tipo == TipoTile::PARED) {
                // Borde superior más claro
                renderer.dibujarRect(px, py, TILE_W, 1,
                    {0.051f, 0.188f, 0.133f, 1.0f});
            }
            if (tipo == TipoTile::DISCO) {
                // LED de actividad (esquina superior derecha)
                bool led = (static_cast<int>(m_tiempoAnim * 2.0f + col) % 2 == 0);
                glm::vec4 ledColor = led
                    ? glm::vec4(0.0f, 1.0f, 0.533f, 1.0f)
                    : glm::vec4(0.0f, 0.2f, 0.1f,  1.0f);
                renderer.dibujarRect(px + TILE_W - 4, py + 2, 2, 2, ledColor);
            }
            if (tipo == TipoTile::CABLE) {
                // Líneas del cable
                renderer.dibujarRect(px, py + 5, TILE_W, 2,
                    {0.267f, 0.0f, 0.667f, 0.6f});
                renderer.dibujarRect(px, py + 9, TILE_W, 2,
                    {0.133f, 0.0f, 0.533f, 0.6f});
            }
        }
    }
}
