#include "EntityManager.h"
#include "Renderer.h"
#include "DialogSystem.h"
#include <cmath>
#include <algorithm>
#include <iostream>

// ════════════════════════════════════════════════════════════
//  DATOS DE ENTIDADES POR SECTOR
// ════════════════════════════════════════════════════════════

static std::vector<Entidad> crearEntidadesSector0() {
    std::vector<Entidad> ents;

    // ── NPC: GRUB ─────────────────────────────────────────────
    // Esta en el tile (9,3) del mapa → pixeles (144, 48)
    {
        Entidad e;
        e.tipo   = TipoEntidad::NPC;
        e.id     = "grub";
        e.nombre = "GRUB";
        e.pos    = {9 * 16.0f, 3 * 16.0f};
        e.dialogo = {
            "Bienvenido a /boot, operador!",
            "Soy GRUB, el gestor de arranque.",
            "Este sector contiene los archivos que inician el sistema.",
            "Escribe 'ls' en la terminal para ver que hay aqui.",
            "Y prueba 'ls -la' para ver los permisos tambien.",
        };
        ents.push_back(e);
    }

    // ── NPC: DAEMON-0 ─────────────────────────────────────────
    // Tile (28,3) → pixeles (448, 48) — zona de cables
    {
        Entidad e;
        e.tipo   = TipoEntidad::NPC;
        e.id     = "daemon0";
        e.nombre = "DAEMON-0";
        e.pos    = {28 * 16.0f, 3 * 16.0f};
        e.dialogo = {
            "..proceso en espera..",
            "Soy un demonio del kernel. Vivo en segundo plano.",
            "Usa 'ps' para verme junto a los demas procesos.",
            "Hay un proceso intruso en este sector... PID 666.",
            "Escribe 'kill -9 666' para eliminarlo.",
            "Los demonios legitimos no tememos al kill.",
        };
        ents.push_back(e);
    }

    // ── NPC: KERNEL ───────────────────────────────────────────
    // Tile (38, 3) → zona derecha del mapa superior
    {
        Entidad e;
        e.tipo   = TipoEntidad::NPC;
        e.id     = "kernel";
        e.nombre = "KERNEL";
        e.pos    = {38 * 16.0f, 3 * 16.0f};
        e.dialogo = {
            "SOY EL NUCLEO. CONTROLO TODO.",
            "Sin mi, nada funciona en este servidor.",
            "Puedes conocer mi version con 'uname -a'.",
            "Tambien puedes ver mi configuracion con:",
            "cat config-5.15.0",
            "Memoriza esos comandos. Los necesitaras.",
        };
        ents.push_back(e);
    }

    // ── ENEMIGO: VIRUS.EXE ────────────────────────────────────
    // Tile (35, 5) → zona derecha
    {
        Entidad e;
        e.tipo     = TipoEntidad::ENEMIGO;
        e.id       = "virus1";
        e.nombre   = "VIRUS.EXE";
        e.pos      = {35 * 16.0f, 5 * 16.0f};
        e.hp       = 3;
        e.hpMax    = 3;
        e.cmdMatar = "kill";
        e.dialogo  = {
            "ERROR_ERROR_ERROR",
            "No puedes detenerme con comandos normales.",
            "Necesitas la senal correcta... -9",
        };
        ents.push_back(e);
    }

    // ── ITEM: MAN PAGE de ls ──────────────────────────────────
    // Tile (22, 13)
    {
        Entidad e;
        e.tipo          = TipoEntidad::ITEM;
        e.id            = "item_ls";
        e.nombre        = "MAN PAGE: ls";
        e.pos           = {22 * 16.0f, 13 * 16.0f};
        e.cmdRecompensa = "ls";
        e.dialogo       = {
            "Encontraste la pagina del manual de 'ls'.",
            "ls -- lista el contenido de un directorio.",
            "Opciones utiles: -l (detalle), -a (ocultos), -la (ambos).",
        };
        ents.push_back(e);
    }

    // ── ITEM: MAN PAGE de pwd ─────────────────────────────────
    // Tile (24, 14)
    {
        Entidad e;
        e.tipo          = TipoEntidad::ITEM;
        e.id            = "item_pwd";
        e.nombre        = "MAN PAGE: pwd";
        e.pos           = {24 * 16.0f, 14 * 16.0f};
        e.cmdRecompensa = "pwd";
        e.dialogo       = {
            "Encontraste la pagina del manual de 'pwd'.",
            "pwd -- print working directory.",
            "Siempre te dice en que directorio estas.",
        };
        ents.push_back(e);
    }

    return ents;
}

// ════════════════════════════════════════════════════════════
//  CARGA DE SECTOR
// ════════════════════════════════════════════════════════════
void EntityManager::cargarSector(int sector) {
    m_entidades.clear();
    if (sector == 0) {
        m_entidades = crearEntidadesSector0();
        std::cout << "[EntityManager] Sector 0 cargado: "
                  << m_entidades.size() << " entidades\n";
    }
}

// ════════════════════════════════════════════════════════════
//  UPDATE
// ════════════════════════════════════════════════════════════
void EntityManager::update(float dt, const glm::vec2& posJugador,
                           DialogSystem& dialogo) {
    m_tiempoGlobal += dt;

    for (auto& e : m_entidades) {
        if (!e.activo) continue;
        e.timerAnim += dt;

        // Auto-recoger items al pisarlos
        if (e.tipo == TipoEntidad::ITEM) {
            float dx = posJugador.x - e.pos.x;
            float dy = posJugador.y - e.pos.y;
            float dist = std::sqrt(dx*dx + dy*dy);
            if (dist < DIST_COLISION) {
                // Iniciar dialogo del item y desactivarlo
                if (!dialogo.estaActivo()) {
                    dialogo.iniciarDialogo(e.nombre, e.dialogo);
                    e.activo = false;
                    std::cout << "[EntityManager] Item recogido: " << e.id << "\n";
                }
            }
        }
    }
}

// ════════════════════════════════════════════════════════════
//  INTERACTUAR (tecla E o ENTER cerca de NPC)
// ════════════════════════════════════════════════════════════
bool EntityManager::interactuar(const glm::vec2& posJugador,
                                DialogSystem& dialogo) {
    if (dialogo.estaActivo()) return false;

    // Buscar la entidad mas cercana dentro del rango
    Entidad* masC = nullptr;
    float    menorDist = DIST_INTERACCION;

    for (auto& e : m_entidades) {
        if (!e.activo) continue;
        if (e.tipo != TipoEntidad::NPC && e.tipo != TipoEntidad::ENEMIGO) continue;

        float dx   = posJugador.x - e.pos.x;
        float dy   = posJugador.y - e.pos.y;
        float dist = std::sqrt(dx*dx + dy*dy);

        if (dist < menorDist) {
            menorDist = dist;
            masC      = &e;
        }
    }

    if (masC) {
        dialogo.iniciarDialogo(masC->nombre, masC->dialogo);
        std::cout << "[EntityManager] Hablando con: " << masC->nombre << "\n";
        return true;
    }
    return false;
}

// ════════════════════════════════════════════════════════════
//  MATAR ENTIDAD (desde Terminal)
// ════════════════════════════════════════════════════════════
bool EntityManager::matarEntidad(const std::string& id) {
    for (auto& e : m_entidades) {
        if (e.id == id && e.activo) {
            e.activo = false;
            std::cout << "[EntityManager] Entidad eliminada: " << id << "\n";
            return true;
        }
    }
    return false;
}

bool EntityManager::recogerItem(const std::string& id) {
    for (auto& e : m_entidades) {
        if (e.id == id && e.activo && e.tipo == TipoEntidad::ITEM) {
            e.activo = false;
            return true;
        }
    }
    return false;
}

bool EntityManager::hayEnemigo(const glm::vec2& posJugador) const {
    for (const auto& e : m_entidades) {
        if (!e.activo || e.tipo != TipoEntidad::ENEMIGO) continue;
        float dx = posJugador.x - e.pos.x;
        float dy = posJugador.y - e.pos.y;
        if (std::sqrt(dx*dx + dy*dy) < DIST_COLISION) return true;
    }
    return false;
}

// ════════════════════════════════════════════════════════════
//  RENDER
// ════════════════════════════════════════════════════════════
void EntityManager::render(Renderer& renderer) const {
    for (const auto& e : m_entidades) {
        if (!e.activo) continue;
        switch (e.tipo) {
            case TipoEntidad::NPC:     dibujarNPC(renderer, e);     break;
            case TipoEntidad::ENEMIGO: dibujarEnemigo(renderer, e); break;
            case TipoEntidad::ITEM:    dibujarItem(renderer, e);    break;
        }
    }
}

// ── Dibujar NPC ───────────────────────────────────────────────
void EntityManager::dibujarNPC(Renderer& renderer, const Entidad& e) const {
    // Flotacion suave
    float flot = std::sin(e.timerAnim * 2.5f) * 2.0f;
    float px = e.pos.x;
    float py = e.pos.y + flot;

    // Sombra
    renderer.dibujarRect(px + 2, py + 13, 12, 3,
        {0.0f, 0.0f, 0.0f, 0.4f});

    // Cuerpo del NPC (cuadrado verde terminal con borde)
    renderer.dibujarRect(px,     py,     16, 16, {0.067f, 0.267f, 0.153f, 1.0f});
    renderer.dibujarRect(px + 1, py + 1, 14, 14, {0.0f,   1.0f,   0.533f, 1.0f});
    renderer.dibujarRect(px + 2, py + 2, 12, 12, {0.020f, 0.102f, 0.055f, 1.0f});

    // Cara: dos ojos parpadeantes
    bool parpadeo = (static_cast<int>(e.timerAnim * 3.0f) % 8 != 0);
    if (parpadeo) {
        renderer.dibujarRect(px + 3, py + 5, 3, 3, {0.0f, 1.0f, 0.533f, 1.0f});
        renderer.dibujarRect(px + 9, py + 5, 3, 3, {0.0f, 1.0f, 0.533f, 1.0f});
    }
    // Boca (linea)
    renderer.dibujarRect(px + 4, py + 10, 7, 1, {0.0f, 1.0f, 0.533f, 0.8f});

    // Nombre centrado sobre el NPC con fondo negro
    float charW  = 5.0f;
    float labelW = e.nombre.size() * charW;
    float labelX = px + 8.0f - labelW * 0.5f;
    renderer.dibujarRect(labelX - 2, py - 12, labelW + 4, 9,
        {0.0f, 0.0f, 0.0f, 0.85f});
    renderer.dibujarTexto(e.nombre, labelX, py - 11, 0.6f,
        {0.0f, 1.0f, 0.533f});

    // Indicador "!" pulsante
    float pulso = std::sin(e.timerAnim * 4.0f) * 0.5f + 0.5f;
    renderer.dibujarRect(px + 6, py - 22, 3, 7,  {1.0f, 0.667f, 0.0f, pulso});
    renderer.dibujarRect(px + 6, py - 13, 3, 3,  {1.0f, 0.667f, 0.0f, pulso});
}

// ── Dibujar Enemigo ───────────────────────────────────────────
void EntityManager::dibujarEnemigo(Renderer& renderer, const Entidad& e) const {
    float pulso = std::sin(e.timerAnim * 6.0f) * 0.5f + 0.5f;
    float px = e.pos.x;
    float py = e.pos.y;

    // Cuerpo rojo pulsante
    renderer.dibujarRect(px,     py,     16, 16,
        {0.5f + 0.5f * pulso, 0.0f, 0.0f, 1.0f});
    renderer.dibujarRect(px + 2, py + 2, 12, 12,
        {0.1f, 0.0f, 0.0f, 1.0f});

    // X en el centro
    renderer.dibujarRect(px + 3, py + 3,  2, 10, {1.0f, 0.2f, 0.2f, 1.0f});
    renderer.dibujarRect(px + 11,py + 3,  2, 10, {1.0f, 0.2f, 0.2f, 1.0f});
    renderer.dibujarRect(px + 3, py + 3, 10,  2, {1.0f, 0.2f, 0.2f, 1.0f});
    renderer.dibujarRect(px + 3, py + 11,10,  2, {1.0f, 0.2f, 0.2f, 1.0f});

    // Barra de HP encima
    float hpRatio = (float)e.hp / (float)e.hpMax;
    renderer.dibujarRect(px,     py - 5, 16,           3, {0.2f, 0.0f, 0.0f, 1.0f});
    renderer.dibujarRect(px + 1, py - 4, 14 * hpRatio, 1, {1.0f, 0.1f, 0.1f, 1.0f});

    // Nombre del enemigo centrado
    float echarW  = 5.0f;
    float elabelW = e.nombre.size() * echarW;
    float elabelX = px + 8 - elabelW * 0.5f;
    renderer.dibujarRect(elabelX - 2, py - 14, elabelW + 4, 9, {0.0f, 0.0f, 0.0f, 0.85f});
    renderer.dibujarTexto(e.nombre, elabelX, py - 13, 0.6f, {1.0f, 0.2f, 0.2f});
}

// ── Dibujar Item ──────────────────────────────────────────────
void EntityManager::dibujarItem(Renderer& renderer, const Entidad& e) const {
    float pulso = std::sin(e.timerAnim * 3.0f) * 0.5f + 0.5f;
    float px = e.pos.x + 4;
    float py = e.pos.y + 4;
    float sz = 6.0f + 2.0f * pulso; // tamano pulsante

    // Rombo dorado
    renderer.dibujarRect(px + 3, py,     2, 2, {1.0f, 0.867f, 0.0f, 1.0f});
    renderer.dibujarRect(px + 1, py + 2, 6, 2, {1.0f, 0.867f, 0.0f, 1.0f});
    renderer.dibujarRect(px,     py + 4, 8, 2, {1.0f, 1.0f,   0.2f, 1.0f});
    renderer.dibujarRect(px + 1, py + 6, 6, 2, {1.0f, 0.867f, 0.0f, 1.0f});
    renderer.dibujarRect(px + 3, py + 8, 2, 2, {1.0f, 0.867f, 0.0f, 1.0f});

    // Brillo
    renderer.dibujarRect(px + 2, py + 2, 2, 2,
        {1.0f, 1.0f, 1.0f, 0.6f * pulso});

    // Nombre del item centrado
    float icharW  = 4.5f;
    float ilabelW = e.nombre.size() * icharW;
    float ilabelX = px + 4 - ilabelW * 0.5f;
    renderer.dibujarRect(ilabelX - 2, py - 11, ilabelW + 4, 8, {0.0f, 0.0f, 0.0f, 0.85f});
    renderer.dibujarTexto(e.nombre, ilabelX, py - 11, 0.55f, {1.0f, 0.867f, 0.0f});
}
