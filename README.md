# FRANKEN/FS — RPG de Linux en OpenGL

Juego 2D top-down educativo donde aprendes comandos Linux reales
explorando un servidor "Frankenstein" hecho de discos viejos y cables SATA.

---

## Dependencias

| Librería   | Versión mínima | Instalación (Ubuntu/Debian)              |
|------------|----------------|------------------------------------------|
| OpenGL     | 3.3            | incluida con el driver de GPU            |
| GLFW       | 3.3            | `sudo apt install libglfw3-dev`          |
| GLM        | 0.9.9          | `sudo apt install libglm-dev`            |
| FreeType   | 2.10           | `sudo apt install libfreetype6-dev`      |
| CMake      | 3.16           | `sudo apt install cmake`                 |
| GLAD       | manual         | ver instrucciones abajo                  |
| stb_image  | manual         | header-only, ya incluido                 |

### Instalar GLAD
1. Ve a https://glad.dav1d.de
2. Selecciona: Language=C/C++, Specification=OpenGL, gl=3.3, Profile=Core
3. Descarga y coloca los archivos en `external/glad/`

### stb_image (header-only)
```
mkdir -p external/stb
# Descarga stb_image.h desde https://github.com/nothings/stb
# Crea external/stb/stb_image_impl.cpp con:
#   #define STB_IMAGE_IMPLEMENTATION
#   #include "stb_image.h"
```

---

## Estructura del proyecto
```
frankenfs/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── Game.h / Game.cpp
│   ├── Renderer.h / Renderer.cpp    ← FBO + shaders + CRT
│   ├── TileMap.h / TileMap.cpp      ← mapa por tiles 16×16
│   ├── Player.h / Player.cpp        ← movimiento WASD + colisión
│   ├── Terminal.h / Terminal.cpp    ← parser de comandos Linux
│   └── DialogSystem.h / .cpp       ← diálogos con typewriter
├── external/
│   ├── glad/                        ← descargar de glad.dav1d.de
│   └── stb/                         ← stb_image.h
└── assets/
    └── (sprites, tilesets futuros)
```

---

## Compilar y ejecutar

```bash
# 1. Clonar / preparar dependencias externas (ver arriba)

# 2. Configurar con CMake
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release

# 3. Compilar
make -j$(nproc)

# 4. Ejecutar
./frankenfs
```

---

## Controles

| Tecla         | Acción                        |
|---------------|-------------------------------|
| WASD / Flechas| Mover al personaje            |
| TAB           | Abrir / cerrar terminal       |
| ENTER         | Ejecutar comando / avanzar    |
| ESC           | Cerrar diálogo / terminal     |
| Backspace     | Borrar carácter en terminal   |

---

## Comandos Linux disponibles

```
ls [-la]        cat <archivo>    chmod <perms> <archivo>
pwd             grep <patron>    mkdir <dir>
cd <dir>        ps [aux]         echo <texto>
kill [-9] <PID> man <comando>    whoami
uname           help             clear
```

---

## Sistemas por implementar (roadmap)

- [ ] `RhythmSystem` — puzzles de escritura bajo presión de tiempo
- [ ] `EntityManager` — NPCs y enemigos con IA de patrulla
- [ ] Sectores 1-3 (`/home`, `/etc`, `/var/log`)
- [ ] Boss final: proceso ROOTKIT
- [ ] Spritesheet real (reemplazar rects de colores)
- [ ] Audio reactivo (SDL_mixer o OpenAL)
- [ ] Guardado de progreso (JSON)
