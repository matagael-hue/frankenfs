#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <array>

class Renderer;

// ─── Tipos de tile ────────────────────────────────────────────
enum class TipoTile : uint8_t {
    VACIO       = 0,
    PISO        = 1,
    PARED       = 2,
    CABLE       = 3,
    DISCO       = 4,  // disco duro
    PUERTA      = 5,
    DATOS       = 6,  // flujo de datos (animado)
    TERMINAL    = 7,  // nodo de terminal interactivo
};

// ─────────────────────────────────────────────────────────────
class TileMap {
public:
    static constexpr int TILE_W    = 16;
    static constexpr int TILE_H    = 16;
    static constexpr int MAPA_COLS = 42;
    static constexpr int MAPA_FILAS= 21;

    TileMap();

    bool cargarSector(int sector);

    // Puertas: abrirPuerta(col,fila) convierte PUERTA en PISO
    void abrirPuerta(int col, int fila);
    bool esPuerta(int col, int fila) const;
    void update(float dt);
    void render(Renderer& renderer) const;

    // Colisión: devuelve true si el punto (px,py) en píxeles choca con algo sólido
    bool esSolido(float px, float py) const;

    TipoTile getTileEn(int col, int fila) const;
    TipoTile getTileEnPixeles(float px, float py) const;

    int getCols()  const { return MAPA_COLS; }
    int getFilas() const { return MAPA_FILAS; }

private:
    using Grid = std::array<std::array<TipoTile, MAPA_COLS>, MAPA_FILAS>;

    void dibujarTile(Renderer& renderer, TipoTile tipo,
                     int col, int fila, float tiempoAnim) const;

    Grid  m_grid{};
    float m_tiempoAnim = 0.0f;

    // Colores por tipo de tile
    static glm::vec4 colorTile(TipoTile tipo, float t, int col, int fila);
};
