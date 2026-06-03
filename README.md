# physiks — 3D Physics Engine

> **Vibe Coded** with [Claude Code](https://claude.ai/code) by Anthropic.
> Dieses Projekt wurde vollständig per KI-gestütztem Vibe Coding entwickelt —
> kein manuell geschriebener Code, nur Prompts und Ergebnisse.

![C++](https://img.shields.io/badge/C%2B%2B-17-blue)
![OpenGL](https://img.shields.io/badge/OpenGL-4.5-green)
![License](https://img.shields.io/badge/license-MIT-lightgrey)

---

## Features

- **Realtime-Physik** — Schwerkraft (0–25 m/s²), Wind mit formspezifischem Luftwiderstand, Zeitskala
- **Formspezifischer Luftwiderstand** — Kugel (Cd 0.47) vs. Würfel (Cd 1.05): Wind trifft beide unterschiedlich stark
- **Kollisionserkennung** — AABB Broad-Phase + SAT Narrow-Phase (OBB), Impulse-based Response
- **3D-Rendering** — Phong-Shading, Shadow Mapping (PCF), orbitale Kamera
- **5 Primitiv-Formen** — Kugel, Würfel, Zylinder, Kegel, Kapsel
- **OBJ-Import** — eigene Blender-Modelle laden
- **Multi-Fenster UI** — ImGui mit 4 Panels
- **SQLite-Persistenz** — Szenen speichern & laden, Objekt-Templates
- **Test-Szenarien** — Schiefe Ebene, Windtest, Freier Fall, Chaos-Modus

## Steuerung

| Eingabe | Aktion |
|---|---|
| Rechtsklick + Drag | Kamera drehen |
| Mittlere Maustaste + Drag | Kamera schwenken |
| Mausrad | Zoom |
| Linksklick | Objekt auswählen / ziehen |
| `Space` | Pause / Play |
| `R` | Geschwindigkeiten zurücksetzen |
| `C` | Szene leeren |
| `F` | Fokus auf ausgewähltes Objekt |
| `Del` | Ausgewähltes Objekt löschen |
| `D` | Objekt duplizieren |

## Build

### Voraussetzungen
- Visual Studio 2022 (MSVC) oder GCC/Clang
- CMake ≥ 3.20
- [vcpkg](https://github.com/microsoft/vcpkg) — `VCPKG_ROOT` muss gesetzt sein

### Abhängigkeiten (werden automatisch via vcpkg installiert)
- `glfw3`, `glm`, `glew`
- `imgui[glfw-binding,opengl3-binding]`
- `sqlite3`

### Kompilieren

```bat
:: Setup (einmalig)
setup.bat

:: Oder manuell:
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release --parallel
```

Das Binary liegt in `build\Release\physiks.exe`.

### Blender OBJ-Import

1. Blender: `File → Export → Wavefront (.obj)`
2. In physiks: Objekt-Liste → Shape `"Eigene Form (OBJ)"` → Pfad eingeben

## Technologie-Stack

| Komponente | Technologie |
|---|---|
| Sprache | C++17 |
| Rendering | OpenGL 4.5 + GLEW + GLFW |
| Mathematik | GLM (Vektoren, Matrizen, Quaternionen) |
| UI | Dear ImGui |
| Physik | Custom Engine (semi-implicit Euler, SAT/GJK) |
| Persistenz | SQLite3 |

## Projektstruktur

```
src/
├── Application.h/cpp       — Hauptschleife, GLFW, Input
├── physics/                — Physik-Engine, Kollision
├── rendering/              — OpenGL Renderer, Shader, Meshes, Kamera
├── scene/                  — Szene-Objekte, Szenenverwaltung
├── ui/                     — ImGui Windows
└── persistence/            — SQLite Datenbank
shaders/                    — GLSL 4.50 Shader
```

---

*Vibe Coded mit ❤️ und Claude Code*
