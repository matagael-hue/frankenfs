#include "Renderer.h"
#include <stb_image.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <fstream>
#include <sstream>

// ════════════════════════════════════════════════════════════
//  FUENTES DE SHADERS (embebidas como strings)
// ════════════════════════════════════════════════════════════

// ── Sprite vertex ────────────────────────────────────────────
static const char* SPRITE_VERT = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uProjection;

out vec2 vUV;

void main() {
    gl_Position = uProjection * uModel * vec4(aPos, 0.0, 1.0);
    vUV = aUV;
}
)";

// ── Sprite fragment ───────────────────────────────────────────
static const char* SPRITE_FRAG = R"(
#version 330 core
in  vec2 vUV;
out vec4 FragColor;

uniform sampler2D uTextura;
uniform vec4      uTinte;

void main() {
    vec4 color = texture(uTextura, vUV) * uTinte;
    if (color.a < 0.01) discard;
    FragColor = color;
}
)";

// ── CRT vertex (quad pantalla completa) ───────────────────────
static const char* CRT_VERT = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
out vec2 vUV;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    vUV = aUV;
}
)";

// ── CRT fragment (efecto completo) ───────────────────────────
static const char* CRT_FRAG = R"(
#version 330 core
in  vec2 vUV;
out vec4 FragColor;

uniform sampler2D uPantalla;
uniform float     uTiempo;
uniform vec2      uResolucion;

// ── Distorsión barril suave ───────────────────────────────────
vec2 barrelDistort(vec2 uv) {
    vec2 cc = uv - 0.5;
    float dist = dot(cc, cc);
    return uv + cc * dist * 0.08;
}

// ── Scanlines ─────────────────────────────────────────────────
float scanline(vec2 uv) {
    float line = sin(uv.y * uResolucion.y * 3.14159) * 0.5 + 0.5;
    return 0.85 + 0.15 * line;
}

// ── Aberración cromática ──────────────────────────────────────
vec3 chromaticAberration(sampler2D tex, vec2 uv) {
    float offset = 0.002;
    float r = texture(tex, uv + vec2( offset, 0.0)).r;
    float g = texture(tex, uv                     ).g;
    float b = texture(tex, uv - vec2( offset, 0.0)).b;
    return vec3(r, g, b);
}

// ── Vignette ──────────────────────────────────────────────────
float vignette(vec2 uv) {
    vec2 cc = uv - 0.5;
    return 1.0 - dot(cc, cc) * 1.8;
}

// ── Ruido de pantalla ─────────────────────────────────────────
float noise(vec2 uv) {
    return fract(sin(dot(uv + uTiempo * 0.07, vec2(127.1, 311.7))) * 43758.5);
}

void main() {
    vec2 uv = barrelDistort(vUV);

    // Cortar fuera de pantalla tras distorsión
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    // Color base con aberración
    vec3 color = chromaticAberration(uPantalla, uv);

    // Tinte verde fósforo (mezcla con original para no perder colores)
    vec3 phosphor = vec3(0.0, 1.0, 0.53);
    color = mix(color, color * phosphor, 0.15);

    // Scanlines
    color *= scanline(uv);

    // Vignette
    color *= clamp(vignette(uv), 0.0, 1.0);

    // Ruido leve (grano CRT)
    color += noise(uv) * 0.025;

    // Brillo suave en canales verdes (fósforo)
    color.g = min(color.g * 1.05, 1.0);

    FragColor = vec4(color, 1.0);
}
)";

// ── Texto vertex ──────────────────────────────────────────────
static const char* TEXT_VERT = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;

uniform mat4 uProjection;

out vec2 vUV;

void main() {
    gl_Position = uProjection * vec4(aPos, 0.0, 1.0);
    vUV = aUV;
}
)";

// ── Texto fragment ────────────────────────────────────────────
static const char* TEXT_FRAG = R"(
#version 330 core
in  vec2 vUV;
out vec4 FragColor;

uniform sampler2D uFuente;
uniform vec3      uColor;

void main() {
    vec4 texColor = texture(uFuente, vUV);
    // texColor.r rescata la forma si el fondo es negro opaco.
    // texColor.a rescata la forma si el fondo es transparente.
    // Al multiplicarlos, funciona para ambos casos de exportación.
    float alpha = texColor.r * texColor.a; 
    
    if (alpha < 0.1) discard;
    FragColor = vec4(uColor, alpha);
}
)";

// ════════════════════════════════════════════════════════════
//  QUAD PANTALLA COMPLETA (NDC)
// ════════════════════════════════════════════════════════════
// pos(x,y)  uv(u,v)
static const float QUAD_VERTICES[] = {
    -1.0f,  1.0f,   0.0f, 1.0f,
    -1.0f, -1.0f,   0.0f, 0.0f,
     1.0f, -1.0f,   1.0f, 0.0f,
    -1.0f,  1.0f,   0.0f, 1.0f,
     1.0f, -1.0f,   1.0f, 0.0f,
     1.0f,  1.0f,   1.0f, 1.0f,
};

// ════════════════════════════════════════════════════════════
Renderer::Renderer(int anchoVentana, int altoVentana)
    : m_anchoVentana(anchoVentana), m_altoVentana(altoVentana) {}

Renderer::~Renderer() { shutdown(); }

// ────────────────────────────────────────────────────────────
bool Renderer::init() {
    if (!initFBO())      return false;
    if (!initShaders())  return false;
    if (!initQuadVAO())  return false;
    if (!initSpriteVAO()) return false;
    initFontTexture();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    std::cout << "[Renderer] Inicializado. FBO " << RES_W << "×" << RES_H << "\n";
    return true;
}

// ────────────────────────────────────────────────────────────
bool Renderer::initFBO() {
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

    // Textura de color
    glGenTextures(1, &m_fboTextura);
    glBindTexture(GL_TEXTURE_2D, m_fboTextura);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, RES_W, RES_H, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_fboTextura, 0);

    // Renderbuffer para profundidad (no lo usamos pero OpenGL lo requiere)
    glGenRenderbuffers(1, &m_fboRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, m_fboRenderbuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, RES_W, RES_H);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                              GL_RENDERBUFFER, m_fboRenderbuffer);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "[Renderer] ERROR: FBO incompleto\n";
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

// ────────────────────────────────────────────────────────────
bool Renderer::initShaders() {
    m_shaderSprite = compilarShader(SPRITE_VERT, SPRITE_FRAG);
    m_shaderCRT    = compilarShader(CRT_VERT,    CRT_FRAG);
    m_shaderTexto  = compilarShader(TEXT_VERT,   TEXT_FRAG);
    return (m_shaderSprite && m_shaderCRT && m_shaderTexto);
}

// ────────────────────────────────────────────────────────────
bool Renderer::initQuadVAO() {
    glGenVertexArrays(1, &m_vaoQuad);
    glGenBuffers(1, &m_vboQuad);

    glBindVertexArray(m_vaoQuad);
    glBindBuffer(GL_ARRAY_BUFFER, m_vboQuad);
    glBufferData(GL_ARRAY_BUFFER, sizeof(QUAD_VERTICES), QUAD_VERTICES, GL_STATIC_DRAW);

    // aPos  (location 0): 2 floats
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    // aUV   (location 1): 2 floats
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

    glBindVertexArray(0);
    return true;
}

// ────────────────────────────────────────────────────────────
bool Renderer::initSpriteVAO() {
    glGenVertexArrays(1, &m_vaoSprite);
    glGenBuffers(1, &m_vboSprite);

    glBindVertexArray(m_vaoSprite);
    glBindBuffer(GL_ARRAY_BUFFER, m_vboSprite);
    // Reservamos espacio para 6 vértices × 4 floats (pos + uv), dinámico
    glBufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

    glBindVertexArray(0);
    return true;
}

// ────────────────────────────────────────────────────────────
// Fuente bitmap 8×8 generada proceduralmente (ASCII 32-126)
// En un juego real cargarías una imagen PNG con la fuente
bool Renderer::initFontTexture() {
    // Usar FreeType para renderizar fuente TTF real
    FT_Library ft;
    if (FT_Init_FreeType(&ft)) {
        std::cerr << "[Renderer] ERROR: No se pudo inicializar FreeType\n";
        return false;
    }
    FT_Face face = nullptr;
    const char* rutas[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf",
        nullptr
    };
    for (int i = 0; rutas[i]; i++) {
        if (FT_New_Face(ft, rutas[i], 0, &face) == 0) {
            std::cout << "[Renderer] Fuente TTF: " << rutas[i] << "\n";
            break;
        }
    }
    if (!face) {
        std::cerr << "[Renderer] ERROR: No se encontro fuente TTF\n";
        FT_Done_FreeType(ft);
        return false;
    }
    FT_Set_Pixel_Sizes(face, 0, 16);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (unsigned char ch = 32; ch < 127; ch++) {
        if (FT_Load_Char(face, ch, FT_LOAD_RENDER)) continue;
        GLuint tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RED,
                     face->glyph->bitmap.width,
                     face->glyph->bitmap.rows,
                     0, GL_RED, GL_UNSIGNED_BYTE,
                     face->glyph->bitmap.buffer);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        Glifo g;
        g.textura = tex;
        g.tamano  = {(int)face->glyph->bitmap.width, (int)face->glyph->bitmap.rows};
        g.origen  = {face->glyph->bitmap_left, face->glyph->bitmap_top};
        g.avance  = (int)(face->glyph->advance.x >> 6);
        m_glifos[ch] = g;
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    FT_Done_Face(face);
    FT_Done_FreeType(ft);
    std::cout << "[Renderer] FreeType: " << m_glifos.size() << " glifos cargados\n";
    return true;
}

// ════════════════════════════════════════════════════════════
//  CICLO DE FRAME
// ════════════════════════════════════════════════════════════
void Renderer::iniciarEscena() {
    // Renderizar al FBO de baja resolución
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, RES_W, RES_H);
    glClearColor(0.047f, 0.055f, 0.067f, 1.0f); // #0c0e11
    glClear(GL_COLOR_BUFFER_BIT);
    m_enFBO = true;
}

void Renderer::presentar() {
    m_enFBO = false;
    // Volver al framebuffer de la ventana
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, m_anchoVentana, m_altoVentana);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Aplicar shader CRT
    glUseProgram(m_shaderCRT);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_fboTextura);
    glUniform1i(glGetUniformLocation(m_shaderCRT, "uPantalla"), 0);
    glUniform1f(glGetUniformLocation(m_shaderCRT, "uTiempo"), m_tiempo);
    glUniform2f(glGetUniformLocation(m_shaderCRT, "uResolucion"),
                static_cast<float>(RES_W), static_cast<float>(RES_H));

    glBindVertexArray(m_vaoQuad);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

// ════════════════════════════════════════════════════════════
//  DIBUJAR SPRITE
// ════════════════════════════════════════════════════════════
void Renderer::dibujarSprite(GLuint textura,
                              float px, float py, float ancho, float alto,
                              float u0, float v0, float u1, float v1,
                              float rotacion, glm::vec4 tinte) {
    // Proyeccion con camara: cuando estamos en FBO aplicamos offset de camara
    glm::mat4 proj;
    if (m_enFBO) {
        // Camara: desplazar el mundo por el offset
        proj = glm::ortho(m_camara.x, m_camara.x + RES_W,
                          m_camara.y + RES_H, m_camara.y);
    } else {
        proj = glm::ortho(0.0f, (float)m_anchoVentana, (float)m_altoVentana, 0.0f);
    }

    // Modelo: traslación + rotación + escala
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(px + ancho * 0.5f, py + alto * 0.5f, 0.0f));
    model = glm::rotate(model, rotacion, glm::vec3(0, 0, 1));
    model = glm::translate(model, glm::vec3(-ancho * 0.5f, -alto * 0.5f, 0.0f));
    model = glm::scale(model, glm::vec3(ancho, alto, 1.0f));

    // Vértices del quad: pos(2) + uv(2)
    float vertices[] = {
        0, 0,   u0, v0,
        0, 1,   u0, v1,
        1, 1,   u1, v1,
        0, 0,   u0, v0,
        1, 1,   u1, v1,
        1, 0,   u1, v0,
    };

    glBindVertexArray(m_vaoSprite);
    glBindBuffer(GL_ARRAY_BUFFER, m_vboSprite);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

    glUseProgram(m_shaderSprite);
    glUniformMatrix4fv(glGetUniformLocation(m_shaderSprite, "uModel"),      1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(m_shaderSprite, "uProjection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform4fv(glGetUniformLocation(m_shaderSprite, "uTinte"), 1, glm::value_ptr(tinte));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textura);
    glUniform1i(glGetUniformLocation(m_shaderSprite, "uTextura"), 0);

    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

// ════════════════════════════════════════════════════════════
//  DIBUJAR RECTÁNGULO SÓLIDO
// ════════════════════════════════════════════════════════════
void Renderer::dibujarRect(float px, float py, float ancho, float alto,
                            glm::vec4 color) {
    // Usar una textura blanca de 1×1 como placeholder
    static GLuint texBlanca = 0;
    if (!texBlanca) {
        unsigned char blanco[] = {255, 255, 255, 255};
        glGenTextures(1, &texBlanca);
        glBindTexture(GL_TEXTURE_2D, texBlanca);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, blanco);
    }
    dibujarSprite(texBlanca, px, py, ancho, alto, 0, 0, 1, 1, 0.0f, color);
}

// ════════════════════════════════════════════════════════════
//  DIBUJAR TEXTO BITMAP
// ════════════════════════════════════════════════════════════
void Renderer::dibujarTexto(const std::string& texto, float px, float py,
                             float escala, glm::vec3 color) {
    glm::mat4 proj = m_enFBO
        ? glm::ortho(m_camara.x, m_camara.x + RES_W,
                     m_camara.y + RES_H, m_camara.y)
        : glm::ortho(0.0f, (float)m_anchoVentana, (float)m_altoVentana, 0.0f);

    glUseProgram(m_shaderTexto);
    glUniformMatrix4fv(glGetUniformLocation(m_shaderTexto, "uProjection"),
                       1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(m_shaderTexto, "uColor"),
                 1, glm::value_ptr(color));
    glUniform1i(glGetUniformLocation(m_shaderTexto, "uFuente"), 0);

    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(m_vaoSprite);
    glBindBuffer(GL_ARRAY_BUFFER, m_vboSprite);

    float startX = px;
    float lineH  = 16.0f * escala;

    for (unsigned char ch : texto) {
        if (ch == '\n') { px = startX; py += lineH; continue; }
        if (ch < 32 || ch > 126) { px += 8.0f * escala; continue; }

        auto it = m_glifos.find(ch);
        if (it == m_glifos.end()) { px += 8.0f * escala; continue; }

        const Glifo& g = it->second;
        if (g.tamano.x == 0 || g.tamano.y == 0) {
            px += g.avance * escala;
            continue;
        }

        float xpos = px + g.origen.x * escala;
        float ypos = py - g.origen.y * escala;
        float w    = g.tamano.x * escala;
        float h    = g.tamano.y * escala;

        float verts[] = {
            xpos,   ypos,     0.0f, 0.0f,
            xpos,   ypos+h,   0.0f, 1.0f,
            xpos+w, ypos+h,   1.0f, 1.0f,
            xpos,   ypos,     0.0f, 0.0f,
            xpos+w, ypos+h,   1.0f, 1.0f,
            xpos+w, ypos,     1.0f, 0.0f,
        };
        glBindTexture(GL_TEXTURE_2D, g.textura);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        px += g.avance * escala;
    }
    glBindVertexArray(0);
}

// ════════════════════════════════════════════════════════════
//  CARGAR TEXTURA (stb_image)
// ════════════════════════════════════════════════════════════
GLuint Renderer::cargarTextura(const std::string& ruta) {
    auto it = m_texturaCache.find(ruta);
    if (it != m_texturaCache.end()) return it->second;

    stbi_set_flip_vertically_on_load(false);
    int ancho, alto, canales;
    unsigned char* datos = stbi_load(ruta.c_str(), &ancho, &alto, &canales, 0);
    if (!datos) {
        std::cerr << "[Renderer] No se pudo cargar: " << ruta << "\n";
        return 0;
    }
    GLenum formato = (canales == 4) ? GL_RGBA : GL_RGB;
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, formato, ancho, alto, 0, formato, GL_UNSIGNED_BYTE, datos);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    stbi_image_free(datos);

    m_texturaCache[ruta] = id;
    std::cout << "[Renderer] Textura cargada: " << ruta << " (" << ancho << "×" << alto << ")\n";
    return id;
}

// ════════════════════════════════════════════════════════════
//  COMPILAR SHADER
// ════════════════════════════════════════════════════════════
GLuint Renderer::compilarShader(const char* vertSrc, const char* fragSrc) {
    auto compilar = [](GLenum tipo, const char* src) -> GLuint {
        GLuint s = glCreateShader(tipo);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        GLint ok;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[512];
            glGetShaderInfoLog(s, 512, nullptr, log);
            std::cerr << "[Shader] ERROR: " << log << "\n";
            glDeleteShader(s);
            return 0;
        }
        return s;
    };

    GLuint vert = compilar(GL_VERTEX_SHADER,   vertSrc);
    GLuint frag = compilar(GL_FRAGMENT_SHADER, fragSrc);
    if (!vert || !frag) return 0;

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vert);
    glAttachShader(prog, frag);
    glLinkProgram(prog);

    GLint ok;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetProgramInfoLog(prog, 512, nullptr, log);
        std::cerr << "[Shader] LINK ERROR: " << log << "\n";
        glDeleteProgram(prog);
        prog = 0;
    }
    glDeleteShader(vert);
    glDeleteShader(frag);
    return prog;
}

// ════════════════════════════════════════════════════════════
//  LIMPIEZA
// ════════════════════════════════════════════════════════════
// ════════════════════════════════════════════════════════════
//  CAMARA
// ════════════════════════════════════════════════════════════
void Renderer::setCamara(float cx, float cy) {
    // Centrar la camara en el punto dado, con limites del mapa
    // El FBO es 320x240, la vista muestra esa resolucion
    // Offset = posicion del jugador - centro del FBO
    m_camara.x = cx - RES_W * 0.5f;
    m_camara.y = cy - RES_H * 0.5f;

    // Limitar a los bordes del mapa (42 tiles * 16px = 672, 21 tiles * 16px = 336)
    constexpr float MAPA_W = 42 * 16.0f;
    constexpr float MAPA_H = 21 * 16.0f;
    if (m_camara.x < 0) m_camara.x = 0;
    if (m_camara.y < 0) m_camara.y = 0;
    if (m_camara.x > MAPA_W - RES_W) m_camara.x = MAPA_W - RES_W;
    if (m_camara.y > MAPA_H - RES_H) m_camara.y = MAPA_H - RES_H;
}

glm::vec2 Renderer::mundoAPantalla(float wx, float wy) const {
    // Escala del FBO a ventana
    float escX = (float)m_anchoVentana / RES_W;
    float escY = (float)m_altoVentana  / RES_H;
    return {(wx - m_camara.x) * escX, (wy - m_camara.y) * escY};
}
glm::vec2 Renderer::getCamara() const {
    return m_camara;
}
void Renderer::shutdown() {
    for (auto& [ch, g] : m_glifos) glDeleteTextures(1, &g.textura);
    m_glifos.clear();
    for (auto& [ruta, id] : m_texturaCache) glDeleteTextures(1, &id);
    m_texturaCache.clear();
    if (m_fboTextura)       glDeleteTextures(1, &m_fboTextura);
    if (m_fboRenderbuffer)  glDeleteRenderbuffers(1, &m_fboRenderbuffer);
    if (m_fbo)              glDeleteFramebuffers(1, &m_fbo);
    if (m_shaderSprite)     glDeleteProgram(m_shaderSprite);
    if (m_shaderCRT)        glDeleteProgram(m_shaderCRT);
    if (m_shaderTexto)      glDeleteProgram(m_shaderTexto);
    if (m_vaoQuad)          glDeleteVertexArrays(1, &m_vaoQuad);
    if (m_vboQuad)          glDeleteBuffers(1, &m_vboQuad);
    if (m_vaoSprite)        glDeleteVertexArrays(1, &m_vaoSprite);
    if (m_vboSprite)        glDeleteBuffers(1, &m_vboSprite);
}

void Renderer::redimensionar(int ancho, int alto) {
    m_anchoVentana = ancho;
    m_altoVentana  = alto;
}
