#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <functional>

class Renderer;
class DialogSystem;

// ─── Tipos de entidad ─────────────────────────────────────────
enum class TipoEntidad {
    NPC,
    ENEMIGO,
    ITEM,
};

// ─── Definición de un NPC / entidad ──────────────────────────
struct Entidad {
    TipoEntidad tipo;
    std::string id;
    std::string nombre;

    // Posición en píxeles (espacio del FBO 320×240)
    glm::vec2 pos;

    // Diálogo (lista de líneas)
    std::vector<std::string> dialogo;

    // Estado
    bool activo    = true;
    bool hablando  = false;

    // Para enemigos
    int  hp        = 1;
    int  hpMax     = 1;
    std::string cmdMatar; // comando para eliminarlo

    // Para items
    std::string cmdRecompensa; // comando que enseña

    // Textura (opcional — si es 0 se dibuja un rect de color)
    GLuint textura = 0;

    // Animación simple de flotación para NPCs
    float timerAnim = 0.0f;
};

// ─────────────────────────────────────────────────────────────
class EntityManager {
public:
    EntityManager() = default;

    // Carga las entidades del sector dado
    void cargarSector(int sector);

    void update(float dt, const glm::vec2& posJugador, DialogSystem& dialogo);
    void render(Renderer& renderer) const;

    // Intenta interactuar con el NPC más cercano al jugador
    // Devuelve true si inició un diálogo
    bool interactuar(const glm::vec2& posJugador, DialogSystem& dialogo);

    // Mata un enemigo por id (llamado desde Terminal cuando el comando es correcto)
    bool matarEntidad(const std::string& id);

    // Recoge un item por id
    bool recogerItem(const std::string& id);

    // Comprueba si hay un enemigo en la posición del jugador (para daño)
    bool hayEnemigo(const glm::vec2& posJugador) const;

    const std::vector<Entidad>& getEntidades() const { return m_entidades; }

private:
    void dibujarNPC(Renderer& renderer, const Entidad& e) const;
    void dibujarEnemigo(Renderer& renderer, const Entidad& e) const;
    void dibujarItem(Renderer& renderer, const Entidad& e) const;

    std::vector<Entidad> m_entidades;
    float m_tiempoGlobal = 0.0f;

    // Distancia en píxeles para interactuar
    static constexpr float DIST_INTERACCION = 28.0f;
    static constexpr float DIST_COLISION    = 14.0f;
};
