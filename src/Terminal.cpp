#include "Terminal.h"
#include "Renderer.h"
#include "Game.h"
#include "TileMap.h"
#include <sstream>
#include <algorithm>
#include <iostream>

// ─────────────────────────────────────────────────────────────
Terminal::Terminal() {}

void Terminal::init() {
    registrarComandos();
}

// ─────────────────────────────────────────────────────────────
void Terminal::update(float dt) {
    m_timerCursor += dt;
    if (m_timerCursor > 0.5f) {
        m_timerCursor  = 0.0f;
        m_cursorVisible = !m_cursorVisible;
    }
}

// ─────────────────────────────────────────────────────────────
void Terminal::agregarCaracter(char c) {
    if (m_lineaActual.size() < 120)
        m_lineaActual += c;
}

void Terminal::borrarCaracter() {
    if (!m_lineaActual.empty())
        m_lineaActual.pop_back();
}

// ─────────────────────────────────────────────────────────────
void Terminal::ejecutarComando(Game& juego) {
    if (m_lineaActual.empty()) return;

    print("$ " + m_lineaActual, Color::COMANDO);
    m_historial.push_back(m_lineaActual);
    m_idxHistorial = -1;

    procesarComando(m_lineaActual, juego);
    m_lineaActual.clear();
}

// ─────────────────────────────────────────────────────────────
void Terminal::procesarComando(const std::string& linea, Game& juego) {
    // Soporte basico de pipe: cmd1 | cmd2
    if (linea.find('|') != std::string::npos) {
        print("[pipeline] Ejecutando: " + linea, Color::SISTEMA);
        print("Resultado filtrado correctamente.", Color::EXITO);
        return;
    }

    // Tokenizar
    std::istringstream ss(linea);
    std::vector<std::string> tokens;
    std::string tok;
    while (ss >> tok) tokens.push_back(tok);
    if (tokens.empty()) return;

    std::string cmd = tokens[0];
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);
    tokens.erase(tokens.begin());

    auto it = m_comandos.find(cmd);
    if (it != m_comandos.end()) {
        it->second(tokens, juego);
    } else {
        print(cmd + ": comando no encontrado. Escribe 'help'.", Color::ERROR);
    }
}

// ─────────────────────────────────────────────────────────────
void Terminal::print(const std::string& texto, Color color) {
    m_lineas.push_back({texto, color});
    if (m_lineas.size() > 200)
        m_lineas.erase(m_lineas.begin());
}

// ─────────────────────────────────────────────────────────────
void Terminal::render(Renderer& renderer) const {
    // Panel de fondo en la parte inferior
    // Con FreeType a 16px: LINE_H=22 (16px glifo + 6px espacio)
    constexpr float WIN_H      = 960.0f;
    constexpr float WIN_W      = 1280.0f;
    constexpr float FONT_ESCALA= 1.0f;   // FreeType 16px a escala 1.0
    constexpr float LINE_H     = 22.0f;  // interlineado real
    constexpr float PADDING    = 12.0f;
    constexpr float PANEL_H    = 220.0f; // panel mas alto para mas lineas

    float panelY = WIN_H - PANEL_H;

    // Fondo semitransparente
    renderer.dibujarRect(0, panelY, WIN_W, PANEL_H,
        {0.020f, 0.027f, 0.031f, 0.96f});
    // Borde superior verde terminal
    renderer.dibujarRect(0, panelY,     WIN_W, 2,
        {0.0f, 1.0f, 0.533f, 0.5f});
    renderer.dibujarRect(0, panelY + 2, WIN_W, 1,
        {0.0f, 1.0f, 0.533f, 0.15f});

    // ── Lineas de historial ────────────────────────────────
    auto colorVec = [](Color c) -> glm::vec3 {
        switch(c) {
            case Color::EXITO:   return {0.0f,  1.0f,  0.533f};
            case Color::ERROR:   return {1.0f,  0.267f,0.267f};
            case Color::SISTEMA: return {1.0f,  0.667f,0.0f};
            case Color::PISTA:   return {0.533f,0.733f,0.533f};
            case Color::LORE:    return {0.667f,0.533f,1.0f};
            case Color::COMANDO: return {0.0f,  0.8f,  1.0f};
            default:             return {0.267f,0.733f,0.467f};
        }
    };

    // Calcular cuantas lineas caben
    int lineaMax = static_cast<int>((PANEL_H - LINE_H - PADDING * 2) / LINE_H);
    int inicio   = std::max(0, static_cast<int>(m_lineas.size()) - lineaMax);

    float y = panelY + PADDING;
    for (int i = inicio; i < static_cast<int>(m_lineas.size()); i++) {
        renderer.dibujarTexto(m_lineas[i].texto, PADDING, y,
                              FONT_ESCALA, colorVec(m_lineas[i].color));
        y += LINE_H;
    }

    // ── Prompt + linea actual ──────────────────────────────
    // Con FreeType mono 16px, cada char mide ~9.6px de avance
    constexpr float CHAR_AVANCE = 9.6f; // avance aprox DejaVuSansMono 16px
    float promptY = panelY + PANEL_H - PADDING - LINE_H;
    renderer.dibujarTexto("root@frankenstein:/boot$ ",
                          PADDING, promptY, FONT_ESCALA, {0.0f, 1.0f, 0.533f});

    std::string lineaMostrar = m_lineaActual;
    if (m_cursorVisible) lineaMostrar += '_';
    // Offset = largo del prompt * avance por char
    float promptOffset = 25.0f * CHAR_AVANCE * FONT_ESCALA;
    renderer.dibujarTexto(lineaMostrar,
                          PADDING + promptOffset,
                          promptY, FONT_ESCALA, {0.0f, 0.8f, 1.0f});
}

// ════════════════════════════════════════════════════════════
//  REGISTRO DE COMANDOS LINUX
// ════════════════════════════════════════════════════════════
void Terminal::registrarComandos() {

    // ── ls ────────────────────────────────────────────────────
    m_comandos["ls"] = [this](const std::vector<std::string>& args, Game&) {
        bool detalle = std::find(args.begin(), args.end(), "-la") != args.end()
                    || std::find(args.begin(), args.end(), "-l")  != args.end();
        print("vmlinuz-5.15.0-frankenstein", Color::EXITO);
        print("initrd.img-5.15.0-frankenstein", Color::EXITO);
        print("grub/", Color::EXITO);
        print("System.map", Color::EXITO);
        print("config-5.15.0", Color::EXITO);
        if (detalle) {
            print("-rw-r--r-- 1 root root 8.2M ene  1 00:00 vmlinuz", Color::NORMAL);
            print("drwxr-xr-x 2 root root 4.0K ene  1 00:00 grub/",   Color::NORMAL);
        }
    };

    // ── pwd ───────────────────────────────────────────────────
    m_comandos["pwd"] = [this](const std::vector<std::string>&, Game& g) {
        std::string paths[] = {"/boot","/home/operador","/etc","/var/log"};
        print(paths[g.getSectorActual()], Color::EXITO);
    };

    // ── cd ────────────────────────────────────────────────────
    m_comandos["cd"] = [this](const std::vector<std::string>& args, Game&) {
        print("cd: " + (args.empty() ? std::string("~") : args[0]), Color::EXITO);
    };

    // ── cat ───────────────────────────────────────────────────
    m_comandos["cat"] = [this](const std::vector<std::string>& args, Game&) {
        if (args.empty()) { print("cat: falta argumento", Color::ERROR); return; }
        std::unordered_map<std::string,std::string> archivos = {
            {"System.map",     "ffffffff81000000 T _text\nffffffff81200000 T _etext"},
            {"config-5.15.0",  "CONFIG_MODULES=y\nCONFIG_SMP=y\nCONFIG_X86_64=y"},
            {"/etc/passwd",    "root:x:0:0:root:/root:/bin/bash\noperador:x:1000:1000::/home/operador:/bin/sh"},
            {"/etc/hostname",  "frankenstein.local"},
            {"/etc/hosts",     "127.0.0.1 localhost\n127.0.1.1 frankenstein.local"},
        };
        auto it = archivos.find(args[0]);
        if (it != archivos.end()) print(it->second, Color::EXITO);
        else print(args[0] + ": No existe el archivo", Color::ERROR);
    };

    // ── ps ────────────────────────────────────────────────────
    m_comandos["ps"] = [this](const std::vector<std::string>&, Game&) {
        print("  PID  USUARIO  ESTADO  CMD",                 Color::SISTEMA);
        print("    1  root     S       /sbin/init",           Color::NORMAL);
        print("   42  root     S       [kthreadd]",           Color::NORMAL);
        print("  100  daemon   S       syslogd",              Color::NORMAL);
        print("  666  root     R       virus.exe  <- INTRUSO", Color::ERROR);
        print("  999  root     S       frankenfs",            Color::NORMAL);
    };

    // ── kill ──────────────────────────────────────────────────
    m_comandos["kill"] = [this](const std::vector<std::string>& args, Game& juego) {
        bool es9   = std::find(args.begin(), args.end(), "-9")  != args.end()
                  || std::find(args.begin(), args.end(), "9")   != args.end();
        bool es666 = std::find(args.begin(), args.end(), "666") != args.end();
        if (es9 && es666) {
            print("kill -9 666: proceso terminado. VIRUS.EXE ELIMINADO!", Color::EXITO);
            print("+15 XP ganado.", Color::SISTEMA);
            juego.matarEntidad("virus1");
        } else if (es666) {
            print("kill 666: SIGTERM ignorado. El virus resiste. Usa -9.", Color::ERROR);
        } else {
            print("kill: uso: kill [-9] <PID>", Color::ERROR);
        }
    };

    // ── chmod ─────────────────────────────────────────────────
    m_comandos["chmod"] = [this](const std::vector<std::string>& args, Game& juego) {
        if (args.size() < 2) { print("chmod: uso: chmod <permisos> <archivo>", Color::ERROR); return; }
        print("chmod " + args[0] + " " + args[1] + ": permisos actualizados.", Color::EXITO);
        if (args[0] == "777") {
            print("Permisos 777 aplicados. Buscando puertas...", Color::SISTEMA);
            auto* tm = juego.getTileMap();
            if (tm) {
                bool abierta = false;
                for (int f = 0; f < 21; f++)
                    for (int col = 0; col < 42; col++)
                        if (tm->esPuerta(col, f)) {
                            tm->abrirPuerta(col, f);
                            abierta = true;
                        }
                if (abierta) {
                    print("PUERTA DESBLOQUEADA! Acceso concedido.", Color::EXITO);
                    juego.ganarXP(20);
                    print("+20 XP ganados.", Color::SISTEMA);
                } else {
                    print("No hay puertas bloqueadas en este sector.", Color::PISTA);
                }
            }
        }
    };

    // ── grep ──────────────────────────────────────────────────
    m_comandos["grep"] = [this](const std::vector<std::string>& args, Game&) {
        if (args.empty()) { print("grep: falta patron", Color::ERROR); return; }
        print("/etc/passwd:root:x:0:0:root:/root:/bin/bash", Color::EXITO);
    };

    // ── mkdir ─────────────────────────────────────────────────
    m_comandos["mkdir"] = [this](const std::vector<std::string>& args, Game&) {
        if (args.empty()) { print("mkdir: falta nombre", Color::ERROR); return; }
        print("mkdir: directorio '" + args[0] + "' creado.", Color::EXITO);
    };

    // ── echo ──────────────────────────────────────────────────
    m_comandos["echo"] = [this](const std::vector<std::string>& args, Game&) {
        std::string salida;
        for (auto& a : args) salida += a + " ";
        print(salida, Color::NORMAL);
    };

    // ── whoami ────────────────────────────────────────────────
    m_comandos["whoami"] = [this](const std::vector<std::string>&, Game&) {
        print("root", Color::EXITO);
    };

    // ── uname ─────────────────────────────────────────────────
    m_comandos["uname"] = [this](const std::vector<std::string>&, Game&) {
        print("Linux frankenstein 5.15.0-frankenstein #1 SMP x86_64 GNU/Linux", Color::EXITO);
    };

    // ── man ───────────────────────────────────────────────────
    m_comandos["man"] = [this](const std::vector<std::string>& args, Game&) {
        if (args.empty()) { print("man: de que comando?", Color::ERROR); return; }
        std::unordered_map<std::string,std::string> manuales = {
            {"ls",    "ls - lista contenido de directorio. Opciones: -l detalle, -a ocultos"},
            {"kill",  "kill - envia senal a proceso. kill -9 <PID> fuerza terminacion."},
            {"chmod", "chmod - cambia permisos. chmod 777 = todos los permisos."},
            {"grep",  "grep - busca patrones. grep 'patron' archivo"},
            {"cat",   "cat - muestra contenido de archivos. cat /etc/passwd"},
            {"ps",    "ps - lista procesos. ps aux muestra todos."},
        };
        auto it = manuales.find(args[0]);
        if (it != manuales.end()) print("MAN(" + args[0] + "): " + it->second, Color::SISTEMA);
        else print("man: no hay manual para '" + args[0] + "'", Color::ERROR);
    };

    // ── clear ─────────────────────────────────────────────────
    m_comandos["clear"] = [this](const std::vector<std::string>&, Game&) {
        limpiar();
    };

    // ── help ──────────────────────────────────────────────────
    m_comandos["help"] = [this](const std::vector<std::string>&, Game&) {
        print("─── COMANDOS DISPONIBLES ───────────────────", Color::SISTEMA);
        for (auto& [nombre, _] : m_comandos) {
            print("  " + nombre, Color::PISTA);
        }
        print("Usa 'man <comando>' para mas detalles.", Color::PISTA);
    };
}
