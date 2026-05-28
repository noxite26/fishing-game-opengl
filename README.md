# 🎣 Sunset Shore Fishing Adventure
### A 2D OpenGL / GLUT Interactive Fishing Mini-Game

---

## Overview

A visually atmospheric, interactive 2D fishing game built entirely with **OpenGL** and **GLUT/FreeGLUT**. No external game engines or frameworks — just pure OpenGL primitives, trigonometry, and creative rendering.

---

## Features

### 🌅 Visual Atmosphere
- **Cinematic sunset sky** — 3-stop gradient (deep purple → warm pink → golden horizon)
- **Animated sun** with layered glow halos near the horizon
- **Drifting clouds** — soft puff silhouettes scrolling across the sky
- **Distant birds** — W-shaped silhouettes with sine-wave vertical motion
- **Shoreline** — sandy beach with rocks and grass tufts

### 🌊 Water System
- **Multi-layer animated waves** using `y = base + sin(x·freq + time)·amp`
- **Sunset shimmer reflection** — animated orange/yellow streaks on water
- **Wave crest highlight** — glowing top edge

### 🐟 Underwater World
- **Depth gradient** — dark blue deepening to near-black at the seabed
- **Underwater light rays** — diagonal transparent beams swaying gently
- **Swaying sea plants** — bezier-curved stems with frond leaves
- **Bubble particle system** — random sizes/speeds, rising from seabed
- **16 fish** — 3 types with unique AI movement

### 🐠 Fish Types
| Type         | Size   | Speed  | Score |
|-------------|--------|--------|-------|
| Small Fish   | Small  | Fast   | +10   |
| Medium Fish  | Medium | Medium | +20   |
| Golden Fish  | Medium | Very Fast | +50 |

All fish use:
- Smooth horizontal swimming with sine-wave vertical oscillation
- Edge-bouncing behavior
- **Scatter/flee reaction** when the net approaches

### 🎣 Fishing Net System (The Star Feature)
An 8-phase dynamic net with full animation:

1. **Wind-up** — fisherman arm swings back (0.5s)
2. **Flying** — parabolic arc trajectory with spinning rotation
3. **Expanding** — net opens outward to full radius
4. **Sinking** — net slowly descends into water
5. **Retracting** — net pulls back to shore
6. **Splash** — ripple rings + particle burst on water impact
7. **Collision detection** — circular radius catch check
8. **Score popups** — floating "+N" numbers

### 🎮 Controls
| Key           | Action                        |
|---------------|-------------------------------|
| `SPACE`       | Throw fishing net             |
| `← / →`       | Adjust throw direction (aim)  |
| `↑ / ↓`       | Adjust throw strength/depth   |
| `R`           | Reset game                    |
| `ESC`         | Quit                          |

A yellow aim indicator shows the projected throw direction in real-time.

### 📊 Scoring & Game Loop
- **90-second countdown** timer
- Score increases on fish catch
- Game-over screen with final score and fish count
- Press **R** to play again

---

## Build Instructions

### macOS (requires Xcode Command Line Tools)
```bash
make
./fishing_adventure
```

Or simply:
```bash
make run
```

### Linux (requires freeglut)
```bash
sudo apt install freeglut3-dev  # Debian/Ubuntu
make
./fishing_adventure
```

### Clean
```bash
make clean
```

---

## Technical Details

| Aspect              | Implementation                              |
|---------------------|---------------------------------------------|
| Rendering           | OpenGL 2D orthographic projection (gluOrtho2D) |
| Animation           | `glutTimerFunc` at ~60fps with delta-time    |
| Buffering           | `GLUT_DOUBLE` (double buffering, no flicker) |
| Transparency        | `glBlendFunc(GL_SRC_ALPHA, ONE_MINUS_SRC)` |
| Waves               | Multi-layer sine functions                   |
| Fish AI             | Sine-wave paths + edge-bounce + net scatter  |
| Net Physics         | Quadratic bezier arc + expansion animation  |
| Particles           | Simple struct-based particle pools           |
| Transformations     | `glPushMatrix/glPopMatrix/glRotatef/glTranslatef` |

---

## Project Structure

```
opengl project/
├── fishing_adventure.cpp   # Main source (all-in-one)
├── Makefile                # Cross-platform build
└── README.md               # This file
```

The entire project is contained in a **single, well-commented C++ file** (~800 lines) for easy understanding and modification.

---

## Concepts Demonstrated

- ✅ OpenGL 2D orthographic rendering
- ✅ Smooth animation with `glutTimerFunc` + delta-time
- ✅ Trigonometric motion (sine waves for water, plants, fish, birds)
- ✅ Particle systems (bubbles, splash, ripples, score popups)
- ✅ Collision detection (circular radius)
- ✅ Matrix transformations (glPushMatrix/glPopMatrix/glRotatef)
- ✅ Alpha blending & transparency layering
- ✅ Multi-layer atmospheric rendering
- ✅ State machine (net animation phases)
- ✅ Keyboard interactivity
- ✅ Game loop with timer and scoring
