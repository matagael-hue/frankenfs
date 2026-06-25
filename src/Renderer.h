#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>
#include <map>
#include <ft2build.h>
#include FT_FREETYPE_H

struct Glifo {
    GLuint     textura;
    glm::ivec2 tamano;
    glm::ivec2 origen;
    int        avance;
};

// ─────────────────────────────────────────────────────────────
// Renderer
// Responsable de:
//   1. Compilar y gestionar shaders
//   2. Mantener un FBO de resolución retro (320×240)
//   3. Aplicar postproceso CRT (scanlines, vignette, aberración)
//   4. Renderizar sprites, tiles y texto
// ─────────────────────────────────────────────────────────────
class Renderer {
public:
    // Resolución interna retro
    static constexpr int RES_W = 320;
    static constexpr int RES_H = 240;

    Renderer(int anchoVentana, int altoVentana);
    ~Renderer();

    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool init();
    void shutdown();
    void redimensionar(int ancho, int alto);

    // ── Ciclo de frame ────────────────────────────────────────
    void iniciarEscena();   // bind FBO de baja resolución
    void presentar();       // postproceso CRT → framebuffer real

    // ── Dibujo ────────────────────────────────────────────────
    // Tile: sprite en atlas de tiles, posición en píxeles de la escena
    void dibujarTile(int tileId, float px, float py, float escala = 1.0f);

    // Sprite: textura completa, posición + tamaño en píxeles
    void dibujarSprite(GLuint textura, float px, float py,
                       float ancho, float alto,
                       float u0=0,float v0=0,float u1=1,float v1=1,
                       float rotacion=0.0f,
                       glm::vec4 tinte={1,1,1,1});

    // Rectángulo sólido (para UI, barras de vida, etc.)
    void dibujarRect(float px, float py, float ancho, float alto,
                     glm::vec4 color);

    // Texto bitmap (monoespaciado, fuente de 8×8)
    void dibujarTexto(const std::string& texto, float px, float py,
                      float escala, glm::vec3 color);

    // ── Texturas ──────────────────────────────────────────────
    GLuint cargarTextura(const std::string& ruta);

// ── Accesores ─────────────────────────────────────────────
    float getTiempo() const { return m_tiempo; }
    void  avanzarTiempo(float dt) { m_tiempo += dt; }

    // ── Camara ────────────────────────────────────────────────
    void      setCamara(float cx, float cy);
    glm::vec2 getCamara() const;
    glm::vec2 mundoAPantalla(float wx, float wy) const;

private:
    // Compilación y linkado de shaders
    GLuint compilarShader(const char* vertSrc, const char* fragSrc);

    // Inicialización interna
    bool initFBO();
    bool initShaders();
    bool initQuadVAO();        // quad pantalla completa para CRT
    bool initSpriteVAO();      // quad para sprites/tiles
    bool initFontTexture();    // fuente bitmap 8×8 ASCII

    // ── Ventana ───────────────────────────────────────────────
    int m_anchoVentana, m_altoVentana;

    // ── FBO postproceso ───────────────────────────────────────
    GLuint m_fbo            = 0;
    GLuint m_fboTextura     = 0;
    GLuint m_fboRenderbuffer= 0;

    // ── Shaders ───────────────────────────────────────────────
    GLuint m_shaderSprite   = 0;  // para tiles y sprites
    GLuint m_shaderCRT      = 0;  // postproceso pantalla completa
    GLuint m_shaderTexto    = 0;  // texto bitmap

    // ── VAOs / VBOs ───────────────────────────────────────────
    GLuint m_vaoQuad        = 0;  // quad pantalla completa (CRT)
    GLuint m_vboQuad        = 0;
    GLuint m_vaoSprite      = 0;  // quad de sprite (dinámico)
    GLuint m_vboSprite      = 0;

    // ── Recursos ──────────────────────────────────────────────
    std::map<unsigned char, Glifo> m_glifos;
    std::unordered_map<std::string, GLuint> m_texturaCache;

    float     m_tiempo  = 0.0f;
    bool      m_enFBO   = false;
    glm::vec2 m_camara  = {0.0f, 0.0f};
};
