# 3D-Train-Repair-Game
Built using OpenGL and C++ from scratch

# Train Repair Game — 3D OpenGL

A real-time 3D game in C++/OpenGL: an autonomous train runs a rail circuit across a
procedural landscape while the player drives a repair handcar (drezină) to fix rails that
randomly break — before too many fail and the line goes down.

> Built on the UPB Computer Graphics framework (`lab_m1` / `gfxc::SimpleScene`).

## Gameplay

- An **autonomous train** (locomotive + wagon) travels a looped rail network, stopping at
  randomly chosen stations and waiting before departing again.
- Rails **break at random** over time; a broken segment stops any train on it and is
  highlighted by a custom damage shader.
- The player drives a **handcar** along the track and repairs damaged segments.
- **Game over** when more than 50% of the rail segments are damaged.

### Controls
| Key | Action |
|-----|--------|
| `W` / `S` | Move the handcar forward / backward along the track |
| `F` | Repair the rail segment the handcar is on |

## Technical highlights

- **Procedural terrain** — a tiled grid painted into biomes (fields, water, mountains)
  from coordinate rules, forming rivers and a mountain range.
- **Hand-built geometry** — box and UV-sphere meshes generated in code (vertices +
  indices), no external model files.
- **Spline-free path following** — trains and the handcar move by linear interpolation
  along rail segments, with heading derived from each segment's direction, and the camera
  rigged as a third-person follow cam behind the handcar.
- **Rail types** — flat track, bridges, and tunnels, each rendered with distinct geometry.
- **Custom GLSL shader** (`DamageShader`) — animated, time-driven highlight for damaged
  rails, fed `isDamaged` / `time` uniforms per segment.
- **State & HUD** — station scheduling with wait timers, damage spawning, game-over state,
  and on-screen text via a font text renderer.

## Tech stack
C++ · OpenGL · GLSL · GLM · UPB `lab_m1` graphics framework

## Project structure

Tema2.h # scene class: rails, stations, train & handcar state
Tema2.cpp # gameplay, terrain, rendering, input, mesh generation
shaders/DamageShader.VS.glsl
shaders/DamageShader.FS.glsl


## Build & run

This is a scene inside the UPB `lab_m1` framework, not standalone. To run it:
1. Clone the framework (`gfx-framework` / `lab_m1`).
2. Drop `Tema2.h`, `Tema2.cpp` and the `shaders/` folder into `src/lab_m1/Tema2/`.
3. Register the `Tema2` scene in the framework's main, build with CMake, and run.
