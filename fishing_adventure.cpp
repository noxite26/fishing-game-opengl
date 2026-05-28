// ============================================================
//  Sunset Shore Fishing Adventure  ·  Cinematic Polish Pass
//  2D OpenGL / GLUT  –  fully cinematic stylized scene
//  OpenGL + GLUT/FreeGLUT + Standard C/C++ only
// ============================================================
#define GL_SILENCE_DEPRECATION
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Polyfill for macOS SDK bug with older clang versions missing generic builtins
#ifndef __builtin_ctzg
#define __builtin_ctzg(x, y) __builtin_ctzll(x)
#endif
#ifndef __builtin_clzg
#define __builtin_clzg(x, y) __builtin_clzll(x)
#endif

#include <chrono>
#include <random>

// ============================================================
//  Window / World constants
// ============================================================
const int WIN_W = 1200;
const int WIN_H = 700;
const float WORLD_W = 1200.0f;
const float WORLD_H = 700.0f;

// Scene Y boundaries
const float HORIZON_Y = 380.0f;
const float WATER_TOP_Y = 365.0f;
const float SEABED_Y = 45.0f;

// Sun position
const float SUN_X = 640.0f;
const float SUN_Y = HORIZON_Y + 15.0f;

// Fisherman position
const float FISHERMAN_X = 970.0f;
const float FISHERMAN_Y = 345.0f;

// ============================================================
//  Math helpers
// ============================================================
constexpr float PI = 3.1415926535f;
static inline float degToRad(float d) { return d * PI / 180.0f; }

static std::mt19937 gRng(1234);
static inline float randF(float lo, float hi) {
  std::uniform_real_distribution<float> dist(lo, hi);
  return dist(gRng);
}
static inline float clampF(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
static inline float smoothStep(float t) {
  t = clampF(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}
static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float lerpColor(float a, float b, float t) {
  return lerp(a, b, clampF(t, 0.f, 1.f));
}

// ============================================================
//  Primitive draw helpers
// ============================================================
static void drawCircle(float cx, float cy, float r, int segs = 40) {
  glBegin(GL_TRIANGLE_FAN);
  glVertex2f(cx, cy);
  for (int i = 0; i <= segs; ++i) {
    float a = 2.f * PI * i / segs;
    glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
  }
  glEnd();
}
static void drawCircleOutline(float cx, float cy, float r, int segs = 40) {
  glBegin(GL_LINE_LOOP);
  for (int i = 0; i < segs; ++i) {
    float a = 2.f * PI * i / segs;
    glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
  }
  glEnd();
}
static void drawEllipse(float cx, float cy, float rx, float ry, int segs = 28) {
  glBegin(GL_TRIANGLE_FAN);
  glVertex2f(cx, cy);
  for (int i = 0; i <= segs; ++i) {
    float a = 2.f * PI * i / segs;
    glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
  }
  glEnd();
}
static void drawRoundedRect(float x0, float y0, float x1, float y1, float r,
                            int cs = 8) {
  glBegin(GL_TRIANGLE_FAN);
  glVertex2f((x0 + x1) * 0.5f, (y0 + y1) * 0.5f);
  for (int i = 0; i <= cs; ++i) {
    float a = PI + i * PI * 0.5f / cs;
    glVertex2f(x0 + r + cosf(a) * r, y0 + r + sinf(a) * r);
  }
  for (int i = 0; i <= cs; ++i) {
    float a = PI * 1.5f + i * PI * 0.5f / cs;
    glVertex2f(x1 - r + cosf(a) * r, y0 + r + sinf(a) * r);
  }
  for (int i = 0; i <= cs; ++i) {
    float a = i * PI * 0.5f / cs;
    glVertex2f(x1 - r + cosf(a) * r, y1 - r + sinf(a) * r);
  }
  for (int i = 0; i <= cs; ++i) {
    float a = PI * 0.5f + i * PI * 0.5f / cs;
    glVertex2f(x0 + r + cosf(a) * r, y1 - r + sinf(a) * r);
  }
  glVertex2f(x0 + r + cosf(PI) * r, y0 + r + sinf(PI) * r);
  glEnd();
}

// ============================================================
//  GLOBAL TIME + CAMERA BOB
// ============================================================
static float gTime = 0.0f;
static std::chrono::high_resolution_clock::time_point gLastTime;
static float gDt = 0.0f;

static float gCamX = 0.0f, gCamY = 0.0f;

// ============================================================
//  PALM TREE DATA
// ============================================================
struct PalmFrond {
  float angle, length, phase;
};
struct PalmTree {
  float x, y, height, phase;
  PalmFrond fronds[8];
};
static PalmTree gPalms[2];

static void initPalms() {
  float px[] = {WORLD_W - 40.f, WORLD_W - 90.f};
  float py[] = {FISHERMAN_Y - 40.f, FISHERMAN_Y - 30.f};
  float ph[] = {315.f, 245.f};
  for (int i = 0; i < 2; ++i) {
    gPalms[i].x = px[i];
    gPalms[i].y = py[i];
    gPalms[i].height = ph[i];
    gPalms[i].phase = (float)i;
    for (int f = 0; f < 8; ++f) {
      gPalms[i].fronds[f].angle = degToRad(-40.f + f * 30.f);
      gPalms[i].fronds[f].length = 60.f + randF(-5, 5);
      gPalms[i].fronds[f].phase = f * 0.2f;
    }
  }
}

// ============================================================
//  SEAWEED DATA
// ============================================================
struct SeaweedStrand {
  float x, height, phase;
};
struct SeaweedGroup {
  SeaweedStrand strands[4];
  int count;
  float swaySpd, swayAmp;
};
static SeaweedGroup gFgSeaweed[3];
static SeaweedGroup gMgSeaweed[4];

static void initSeaweed() {
  for (int group = 0; group < 3; ++group) {
    float baseX = 40.f + group * 150.f;
    gFgSeaweed[group].count = 4;
    gFgSeaweed[group].swaySpd = 0.4f;
    gFgSeaweed[group].swayAmp = 6.f;
    for (int i = 0; i < 4; ++i) {
      gFgSeaweed[group].strands[i].x = baseX + i * 25.f + randF(-5, 5);
      gFgSeaweed[group].strands[i].height = 90.f + randF(10.f, 40.f);
      gFgSeaweed[group].strands[i].phase = group + i * 0.5f + randF(0, 0.2f);
    }
  }
  for (int group = 0; group < 4; ++group) {
    float baseX = 120.f + group * 200.f;
    gMgSeaweed[group].count = 3;
    gMgSeaweed[group].swaySpd = 0.35f;
    gMgSeaweed[group].swayAmp = 4.f;
    for (int i = 0; i < 3; ++i) {
      gMgSeaweed[group].strands[i].x = baseX + i * 20.f;
      gMgSeaweed[group].strands[i].height = 60.f + randF(10.f, 30.f);
      gMgSeaweed[group].strands[i].phase = group * 1.5f + i * 0.5f;
    }
  }
}

// ============================================================
//  CLOUD DATA
// ============================================================
struct Cloud {
  float x, y, w, h, speed, alpha, layer;
};
static const int NUM_CLOUDS = 10;
static Cloud gClouds[NUM_CLOUDS];

static void initClouds() {
  float baseY[] = {650, 620, 590, 560, 540, 510, 480, 450, 420, 400};
  float baseW[] = {200, 260, 180, 220, 150, 200, 160, 250, 180, 300};
  for (int i = 0; i < NUM_CLOUDS; ++i) {
    int lay = i < 3 ? 0 : (i < 7 ? 1 : 2);
    gClouds[i].x = randF(0, WORLD_W);
    gClouds[i].y = baseY[i] + randF(-10, 10);
    gClouds[i].w = baseW[i] * (0.5f + lay * 0.25f);
    gClouds[i].h = gClouds[i].w * 0.25f;
    gClouds[i].speed = randF(2.0f, 6.0f) * (0.5f + lay * 0.3f);
    gClouds[i].alpha = randF(0.1f, 0.18f) + lay * 0.05f;
    gClouds[i].layer = (float)lay;
  }
}

// ============================================================
//  BIRD DATA
// ============================================================
struct Bird {
  float x, y, speed, phase, amp, scale;
};
static const int NUM_BIRDS = 15;
static Bird gBirds[NUM_BIRDS];

static void initBirds() {
  for (int i = 0; i < NUM_BIRDS; ++i) {
    gBirds[i].x = randF(0, WORLD_W);
    gBirds[i].y = randF(450.f, 650.f);
    gBirds[i].speed = randF(20.f, 55.f);
    gBirds[i].phase = randF(0, 2.f * PI);
    gBirds[i].amp = randF(3.f, 10.f);
    gBirds[i].scale = 0.3f + 0.5f * (gBirds[i].y - 450.f) / 200.f;
  }
}

// ============================================================
//  BUBBLE DATA
// ============================================================
struct Bubble {
  float x, y, r, speed, alpha, drift, driftPhase;
};
static const int NUM_BUBBLES = 80;
static Bubble gBubbles[NUM_BUBBLES];

static void initBubbles() {
  for (int i = 0; i < NUM_BUBBLES; ++i) {
    gBubbles[i].x = randF(10.f, WORLD_W - 10.f);
    gBubbles[i].y = randF(SEABED_Y, WATER_TOP_Y - 10.f);
    gBubbles[i].r = randF(1.0f, 6.0f);
    gBubbles[i].speed = randF(12.f, 40.f);
    gBubbles[i].alpha = randF(0.15f, 0.45f);
    gBubbles[i].drift = randF(5.f, 18.f);
    gBubbles[i].driftPhase = randF(0, 2.f * PI);
  }
}

// ============================================================
//  PLANKTON / DUST
// ============================================================
struct Plankton {
  float x, y, r, speed, alpha, phase;
};
static const int NUM_PLANKTON = 100;
static Plankton gPlankton[NUM_PLANKTON];

static void initPlankton() {
  for (int i = 0; i < NUM_PLANKTON; ++i) {
    gPlankton[i].x = randF(0, WORLD_W);
    gPlankton[i].y = randF(SEABED_Y, WATER_TOP_Y);
    gPlankton[i].r = randF(0.5f, 3.0f);
    gPlankton[i].speed = randF(1.f, 6.f);
    gPlankton[i].alpha = randF(0.04f, 0.18f);
    gPlankton[i].phase = randF(0, 2.f * PI);
  }
}

// ============================================================
//  CAUSTIC RIBBONS
// ============================================================
struct Caustic {
  float x, y, w, h, speed, phase, alpha;
};
static const int NUM_CAUSTICS = 18;
static Caustic gCaustics[NUM_CAUSTICS];

static void initCaustics() {
  for (int i = 0; i < NUM_CAUSTICS; ++i) {
    gCaustics[i].x = randF(10.f, WORLD_W - 10.f);
    gCaustics[i].y = randF(SEABED_Y, SEABED_Y + 60.f);
    gCaustics[i].w = randF(30.f, 100.f);
    gCaustics[i].h = randF(5.f, 15.f);
    gCaustics[i].speed = randF(6.f, 18.f);
    gCaustics[i].phase = randF(0, 2.f * PI);
    gCaustics[i].alpha = randF(0.05f, 0.15f);
  }
}

// ============================================================
//  LIGHT RAY DATA (God Rays)
// ============================================================
struct LightRay {
  float x, botOffset, width, speed, phase, alpha;
};
static const int NUM_RAYS = 12;
static LightRay gRays[NUM_RAYS];

static void initRays() {
  for (int i = 0; i < NUM_RAYS; ++i) {
    gRays[i].x = SUN_X + randF(-80.f, 80.f);
    gRays[i].botOffset =
        (gRays[i].x - SUN_X) * randF(2.0f, 4.0f) + randF(-100, 100);
    gRays[i].width = randF(20.f, 80.f);
    gRays[i].speed = randF(0.1f, 0.4f);
    gRays[i].phase = randF(0, 2.f * PI);
    gRays[i].alpha = randF(0.04f, 0.12f);
  }
}

// ============================================================
//  FISH DATA
// ============================================================
enum FishType { FISH_SMALL = 0, FISH_MEDIUM = 1, FISH_GOLDEN = 2 };
struct Fish {
  float x, y, speed, phase, amp, freq, size;
  float catchTimer;
  bool caught;
  float lerpX, lerpY;
  FishType type;
  int layer;
};
static const int NUM_FISH = 25;
static Fish gFish[NUM_FISH];

static void initFish() {
  for (int i = 0; i < NUM_FISH; ++i) {
    FishType t;
    int lay;
    if (i < 12) {
      t = FISH_SMALL;
      lay = i % 3;
    } else if (i < 21) {
      t = FISH_MEDIUM;
      lay = 1 + i % 2;
    } else {
      t = FISH_GOLDEN;
      lay = 2;
    }

    gFish[i].type = t;
    gFish[i].layer = lay;
    gFish[i].x = randF(50.f, WORLD_W - 50.f);
    gFish[i].y = randF(SEABED_Y + 20.f, WATER_TOP_Y - 30.f);
    gFish[i].phase = randF(0, 2.f * PI);
    gFish[i].amp = randF(5.f, 20.f);
    gFish[i].freq = randF(0.5f, 1.8f);
    gFish[i].caught = false;
    gFish[i].catchTimer = 0.f;
    gFish[i].lerpX = gFish[i].x;
    gFish[i].lerpY = gFish[i].y;

    switch (t) {
    case FISH_SMALL:
      gFish[i].speed = randF(20.f, 45.f) * (rand() % 2 ? 1 : -1);
      gFish[i].size = 12.f + lay * 3.f;
      break;
    case FISH_MEDIUM:
      gFish[i].speed = randF(15.f, 30.f) * (rand() % 2 ? 1 : -1);
      gFish[i].size = 20.f + lay * 4.f;
      break;
    case FISH_GOLDEN:
      gFish[i].speed = randF(35.f, 55.f) * (rand() % 2 ? 1 : -1);
      gFish[i].size = 18.f;
      break;
    }
  }
}

// ============================================================
//  RIPPLE / SPLASH / POPUPS / GAME STATE
// ============================================================
struct Ripple {
  float x, y, r, maxR, alpha, speed;
};
struct SplashP {
  float x, y, vx, vy, alpha, r;
  bool active;
};
static const int MAX_RIPPLES = 7;
static const int MAX_SPLASHES = 40;
static Ripple gRipples[MAX_RIPPLES];
static SplashP gSplash[MAX_SPLASHES];
static bool gSplashActive = false;

struct ScorePopup {
  float x, y, vy, alpha;
  int value;
  bool active;
};
static const int MAX_POPUPS = 10;
static ScorePopup gPopups[MAX_POPUPS];

enum NetState {
  NET_IDLE,
  NET_WINDUP,
  NET_FLYING,
  NET_EXPANDING,
  NET_SINKING,
  NET_RETRACTING,
  NET_DONE
};
struct NetData {
  NetState state;
  float x, y, startX, startY, targetX, targetY;
  float angle, radius, maxRadius, flyT, stateTimer;
};
static NetData gNet;

struct GameState {
  int score, fishCaught;
  float timeLeft;
  bool gameOver;
  float gameOverAlpha;
  float throwAngleDeg;
  float throwStrength;
};
static GameState gGame;

// ============================================================
//  FORWARD DECLARATIONS
// ============================================================
void drawSky();
void drawDistantSilhouettes();
void drawSun();
void drawClouds();
void drawBirds();
void drawLeftForegroundRock();
void drawRightForegroundRock();
void drawTopPalmLeaves();
void drawFisherman();
void drawWater();
void drawUnderwater();
void drawLightRays();
void drawCaustics();
void drawSeabed();
void drawUnderwaterFraming();
void drawBubbles();
void drawPlankton();
void drawFish();
void drawNet();
void drawSplash();
void drawVignette();
void drawUI();
void updateAnimation(int val);
void handleKeyboard(unsigned char key, int x, int y);
void handleSpecial(int key, int x, int y);
void throwNet();
void resetGame();
void spawnSplash(float cx, float cy);
void spawnPopup(float x, float y, int val);
void checkFishCollisions();
void renderString(float x, float y, const char *str,
                  void *font = GLUT_BITMAP_HELVETICA_18);

void renderString(float x, float y, const char *str, void *font) {
  glRasterPos2f(x, y);
  for (const char *c = str; *c; ++c)
    glutBitmapCharacter(font, *c);
}

// ============================================================
//  DRAW SKY  –  Deep painterly sunset gradient
// ============================================================
void drawSky() {
  glBegin(GL_QUADS);
  glColor4f(0.15f, 0.05f, 0.25f, 1.f);
  glVertex2f(0, WORLD_H);
  glColor4f(0.15f, 0.05f, 0.25f, 1.f);
  glVertex2f(WORLD_W, WORLD_H);
  glColor4f(0.50f, 0.15f, 0.40f, 1.f);
  glVertex2f(WORLD_W, HORIZON_Y + 180.f);
  glColor4f(0.50f, 0.15f, 0.40f, 1.f);
  glVertex2f(0, HORIZON_Y + 180.f);
  glEnd();

  glBegin(GL_QUADS);
  glColor4f(0.50f, 0.15f, 0.40f, 1.f);
  glVertex2f(0, HORIZON_Y + 180.f);
  glColor4f(0.50f, 0.15f, 0.40f, 1.f);
  glVertex2f(WORLD_W, HORIZON_Y + 180.f);
  glColor4f(0.85f, 0.35f, 0.30f, 1.f);
  glVertex2f(WORLD_W, HORIZON_Y + 80.f);
  glColor4f(0.85f, 0.35f, 0.30f, 1.f);
  glVertex2f(0, HORIZON_Y + 80.f);
  glEnd();

  glBegin(GL_QUADS);
  glColor4f(0.85f, 0.35f, 0.30f, 1.f);
  glVertex2f(0, HORIZON_Y + 80.f);
  glColor4f(0.85f, 0.35f, 0.30f, 1.f);
  glVertex2f(WORLD_W, HORIZON_Y + 80.f);
  glColor4f(1.00f, 0.85f, 0.20f, 1.f);
  glVertex2f(WORLD_W, HORIZON_Y);
  glColor4f(1.00f, 0.85f, 0.20f, 1.f);
  glVertex2f(0, HORIZON_Y);
  glEnd();
}

// ============================================================
//  DRAW DISTANT SILHOUETTES
// ============================================================
void drawDistantSilhouettes() {
  const float sr = 0.25f, sg = 0.10f, sb = 0.20f, sa = 0.50f;

  glColor4f(sr, sg, sb, sa);
  glBegin(GL_TRIANGLE_FAN);
  glVertex2f(450, HORIZON_Y);
  glVertex2f(0, HORIZON_Y);
  glVertex2f(0, HORIZON_Y + 55);
  glVertex2f(80, HORIZON_Y + 75);
  glVertex2f(160, HORIZON_Y + 50);
  glVertex2f(250, HORIZON_Y + 30);
  glVertex2f(350, HORIZON_Y + 15);
  glEnd();

  glBegin(GL_TRIANGLE_FAN);
  glVertex2f(WORLD_W, HORIZON_Y);
  glVertex2f(800, HORIZON_Y);
  glVertex2f(900, HORIZON_Y + 25);
  glVertex2f(1050, HORIZON_Y + 45);
  glVertex2f(WORLD_W, HORIZON_Y + 60);
  glEnd();

  float px = 1000.f, py = HORIZON_Y + 40.f;
  glColor4f(sr * 0.8f, sg * 0.8f, sb * 0.8f, sa);
  glBegin(GL_QUADS);
  glVertex2f(px - 2, py);
  glVertex2f(px + 2, py);
  glVertex2f(px + 4, py + 35);
  glVertex2f(px, py + 35);
  glEnd();
  drawCircle(px + 2, py + 35, 12, 5);
}

// ============================================================
//  DRAW SUN
// ============================================================
void drawSun() {
  float pulse = 1.0f + 0.02f * sinf(gTime * 0.8f);

  for (int i = 8; i >= 1; --i) {
    float ra = (60.f + i * 35.f) * pulse;
    float aa = 0.01f + (8.f - i) * 0.005f;
    glColor4f(1.f, 0.60f + i * 0.04f, 0.10f, aa);
    drawCircle(SUN_X, SUN_Y, ra, 48);
  }

  glColor4f(1.f, 0.90f, 0.30f, 0.30f);
  drawCircle(SUN_X, SUN_Y, 110.f * pulse, 48);
  glColor4f(1.f, 0.98f, 0.60f, 1.f);
  drawCircle(SUN_X, SUN_Y, 60.f * pulse, 48);
  glColor4f(1.f, 1.f, 0.95f, 1.f);
  drawCircle(SUN_X, SUN_Y, 35.f * pulse, 32);

  glBegin(GL_QUADS);
  glColor4f(1.f, 0.95f, 0.40f, 0.15f);
  glVertex2f(SUN_X - 300, SUN_Y - 2);
  glColor4f(1.f, 0.95f, 0.40f, 0.15f);
  glVertex2f(SUN_X + 300, SUN_Y - 2);
  glColor4f(1.f, 0.95f, 0.40f, 0.0f);
  glVertex2f(SUN_X + 500, SUN_Y - 15);
  glColor4f(1.f, 0.95f, 0.40f, 0.0f);
  glVertex2f(SUN_X - 500, SUN_Y - 15);
  glEnd();
}

// ============================================================
//  DRAW CLOUDS
// ============================================================
void drawClouds() {
  for (int i = 0; i < NUM_CLOUDS; ++i) {
    float cx = gClouds[i].x, cy = gClouds[i].y, w = gClouds[i].w,
          h = gClouds[i].h;

    float ox[] = {0,        -w * .3f, w * .3f, -w * .15f,
                  w * .15f, w * .05f, -w * .1f};
    float oy[] = {0, h * .1f, h * .1f, -h * .05f, -h * .05f, h * .2f, h * .15f};
    float sx[] = {1.f, .6f, .6f, .45f, .45f, .3f, .4f};
    float sy[] = {1.f, .7f, .7f, .6f, .6f, .5f, .55f};

    for (int j = 0; j < 7; ++j) {
      float t = clampF((oy[j] / h) + 0.2f, 0.f, 1.f);
      float cr = lerpColor(0.80f, 1.0f, t), cg = lerpColor(0.40f, 0.60f, t),
            cb = lerpColor(0.55f, 0.45f, t);
      float distToSun = fabsf(cx + ox[j] - SUN_X);
      float sunGlow = clampF(1.0f - (distToSun / 400.f), 0.f, 1.f);

      cr = lerpColor(cr, 1.0f, sunGlow * 0.4f);
      cg = lerpColor(cg, 0.85f, sunGlow * 0.4f);
      cb = lerpColor(cb, 0.40f, sunGlow * 0.4f);

      glColor4f(cr, cg, cb, gClouds[i].alpha);
      drawEllipse(cx + ox[j], cy + oy[j], w * .5f * sx[j], h * .5f * sy[j], 24);
    }
  }
}

// ============================================================
//  DRAW BIRDS
// ============================================================
void drawBirds() {
  glLineWidth(2.0f);
  for (int i = 0; i < NUM_BIRDS; ++i) {
    float y =
        gBirds[i].y + sinf(gTime * 0.8f + gBirds[i].phase) * gBirds[i].amp;
    float sc = gBirds[i].scale;
    float cx = gBirds[i].x;
    float cy = y;

    float beat = sinf(gTime * 4.0f) * sc * 4.0f;
    float beat2 = sinf(gTime * 4.0f + 0.5f) * sc * 3.5f;

    glColor4f(0.15f, 0.05f, 0.20f, 0.80f);
    glBegin(GL_LINE_STRIP);
    glVertex2f(cx - 12 * sc, cy - beat);
    glVertex2f(cx - 6 * sc, cy + beat * 0.4f);
    glVertex2f(cx, cy);
    glVertex2f(cx + 6 * sc, cy + beat2 * 0.4f);
    glVertex2f(cx + 12 * sc, cy - beat2);
    glEnd();
  }
  glLineWidth(1.f);
}

// ============================================================
//  DRAW RIGHT FOREGROUND ROCK (Tapered organic shoreline)
// ============================================================
void drawRightForegroundRock() {
  // Base dark rock layer fading into water
  glColor4f(0.04f, 0.02f, 0.08f, 1.0f);
  glBegin(GL_TRIANGLE_FAN);
  glVertex2f(WORLD_W, 0);
  glVertex2f(WORLD_W, FISHERMAN_Y + 20);
  int pts = 20;
  for (int i = 0; i <= pts; ++i) {
    float t = i / (float)pts;
    float rx = lerp(WORLD_W, FISHERMAN_X - 150.f, t);
    float ry = lerp(FISHERMAN_Y + 20, WATER_TOP_Y - 40.f, t) -
               sinf(t * PI * 0.5f) * 45.f;
    glVertex2f(rx, ry);
  }
  glVertex2f(FISHERMAN_X - 150.f, 0);
  glEnd();

  // Mid layered sand/rock tone
  glColor4f(0.12f, 0.06f, 0.14f, 1.0f);
  glBegin(GL_TRIANGLE_FAN);
  glVertex2f(WORLD_W, 0);
  glVertex2f(WORLD_W, FISHERMAN_Y - 15);
  for (int i = 0; i <= pts; ++i) {
    float t = i / (float)pts;
    float rx = lerp(WORLD_W, FISHERMAN_X - 110.f, t);
    float ry = lerp(FISHERMAN_Y - 15, WATER_TOP_Y - 60.f, t) -
               sinf(t * PI * 0.5f) * 35.f;
    glVertex2f(rx, ry);
  }
  glVertex2f(FISHERMAN_X - 110.f, 0);
  glEnd();

  // Edge highlight rim
  glColor4f(0.40f, 0.25f, 0.20f, 0.5f);
  glBegin(GL_LINE_STRIP);
  glLineWidth(4.0f);
  for (int i = 0; i <= pts; ++i) {
    float t = i / (float)pts;
    float rx = lerp(WORLD_W, FISHERMAN_X - 150.f, t);
    float ry = lerp(FISHERMAN_Y + 20, WATER_TOP_Y - 40.f, t) -
               sinf(t * PI * 0.5f) * 45.f;
    if (ry > WATER_TOP_Y)
      glVertex2f(rx, ry); // only highlight above water
  }
  glEnd();
  glLineWidth(1.0f);

  // Palm tree silhouettes framing the right side
  for (int i = 0; i < 2; ++i) {
    float sway = sinf(gTime * 0.15f + gPalms[i].phase) *
                 2.f; // smoother slow palm trunk sway

    // Trunk
    glColor4f(0.04f, 0.02f, 0.08f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(gPalms[i].x - 6, gPalms[i].y);
    glVertex2f(gPalms[i].x + 6, gPalms[i].y);
    glVertex2f(gPalms[i].x + 4 + sway, gPalms[i].y + gPalms[i].height);
    glVertex2f(gPalms[i].x - 4 + sway, gPalms[i].y + gPalms[i].height);
    glEnd();

    // Fronds
    float tipX = gPalms[i].x + sway, tipY = gPalms[i].y + gPalms[i].height;
    for (int f = 0; f < 8; ++f) {
      float ang = gPalms[i].fronds[f].angle;
      float fLen = gPalms[i].fronds[f].length;
      float swayF = sinf(gTime * 0.2f + gPalms[i].fronds[f].phase) *
                    2.5f; // unified drift
      float ex = tipX + cosf(ang) * fLen + swayF;
      float ey = tipY + sinf(ang) * fLen + swayF * 0.5f;

      glBegin(GL_TRIANGLES);
      glVertex2f(tipX, tipY);
      glVertex2f(ex - cosf(ang + 1.2f) * 12, ey - sinf(ang + 1.2f) * 12);
      glVertex2f(ex + cosf(ang + 1.2f) * 12, ey + sinf(ang + 1.2f) * 12);
      glEnd();
    }
  }
}

// ============================================================
//  DRAW LEFT FOREGROUND ROCK
// ============================================================
void drawLeftForegroundRock() {
  glColor4f(0.04f, 0.02f, 0.08f, 1.0f);

  glBegin(GL_TRIANGLE_FAN);
  glVertex2f(0, 0);
  glVertex2f(0, 500);
  glVertex2f(60, 480);
  glVertex2f(120, 390);
  glVertex2f(160, 280);
  glVertex2f(190, 150);
  glVertex2f(210, 0);
  glEnd();

  glColor4f(0.50f, 0.30f, 0.20f, 0.4f);
  glBegin(GL_LINE_STRIP);
  glLineWidth(4.0f);
  glVertex2f(60, 480);
  glVertex2f(120, 390);
  glVertex2f(160, 280);
  glVertex2f(190, 150);
  glVertex2f(210, 0);
  glEnd();
  glLineWidth(1.0f);
}

// ============================================================
//  DRAW TOP PALM LEAVES
// ============================================================
void drawTopPalmLeaves() {
  glColor4f(0.03f, 0.01f, 0.06f, 1.0f);

  float startX = 0, startY = WORLD_H;
  for (int f = 0; f < 5; ++f) {
    float ang = degToRad(-20.f - f * 20.f);
    float fLen = 220.f + f * 20.f;
    float sway = sinf(gTime * 0.15f + f * 0.2f) *
                 3.f; // very slow, smooth, minimal amplitude
    float ex = startX + cosf(ang) * fLen + sway;
    float ey = startY + sinf(ang) * fLen;

    glBegin(GL_TRIANGLES);
    glVertex2f(startX, startY);
    glVertex2f(ex - cosf(ang + 1.0f) * 25, ey - sinf(ang + 1.0f) * 25);
    glVertex2f(ex + cosf(ang + 1.0f) * 25, ey + sinf(ang + 1.0f) * 25);
    glEnd();
  }
}

// ============================================================
//  DRAW WATER SURFACE (ABOVE WATER)
// ============================================================
void drawWater() {
  glBegin(GL_QUADS);
  glColor4f(0.12f, 0.32f, 0.48f, 1.f);
  glVertex2f(0, WATER_TOP_Y + 10);
  glColor4f(0.12f, 0.32f, 0.48f, 1.f);
  glVertex2f(WORLD_W, WATER_TOP_Y + 10);
  glColor4f(0.20f, 0.15f, 0.30f, 1.f);
  glVertex2f(WORLD_W, HORIZON_Y);
  glColor4f(0.20f, 0.15f, 0.30f, 1.f);
  glVertex2f(0, HORIZON_Y);
  glEnd();

  float wBaseY[] = {HORIZON_Y - 5, HORIZON_Y - 12, WATER_TOP_Y + 15,
                    WATER_TOP_Y + 5};
  float wFreq[] = {0.005f, 0.007f, 0.004f, 0.006f};
  float wAmp[] = {4.f, 6.f, 12.f, 8.f};
  float wSpd[] = {0.6f, 0.9f, 1.2f, 0.8f}; // slightly slower, eased
  float wR[] = {0.25f, 0.18f, 0.15f, 0.12f};
  float wG[] = {0.20f, 0.25f, 0.38f, 0.42f};
  float wB[] = {0.35f, 0.40f, 0.55f, 0.58f};

  for (int layer = 0; layer < 4; ++layer) {
    float t = gTime * wSpd[layer];
    int segs = 80;
    float dx = WORLD_W / segs;
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= segs; ++i) {
      float x = i * dx;
      float yw = wBaseY[layer] + sinf(x * wFreq[layer] + t) * wAmp[layer] +
                 sinf(x * wFreq[layer] * 2.5f + t * 0.5f) * wAmp[layer] * 0.3f;
      glColor4f(wR[layer], wG[layer], wB[layer], 1.0f);
      glVertex2f(x, yw);
      glVertex2f(x, yw - 30.f);
    }
    glEnd();
  }

  // Broken golden reflection trail
  int numStreaks = 35;
  for (int i = 0; i < numStreaks; ++i) {
    float prog = (float)i / numStreaks;
    float yCenter = lerp(HORIZON_Y - 2, WATER_TOP_Y + 2, prog);
    float width = lerp(40.f, 250.f, prog * prog);
    float height = lerp(1.f, 4.f, prog);

    float xOff = sinf(gTime * 1.0f + i * 0.5f) * lerp(5.f, 30.f, prog);
    float sx = SUN_X + xOff;

    float alpha =
        lerp(0.9f, 0.2f, prog) * (0.7f + 0.3f * sinf(gTime * 2.0f + i));

    glColor4f(1.f, 0.85f, 0.30f, alpha);
    glBegin(GL_QUADS);
    glVertex2f(sx - width / 2, yCenter - height / 2);
    glVertex2f(sx + width / 2, yCenter - height / 2);
    glVertex2f(sx + width / 2, yCenter + height / 2);
    glVertex2f(sx - width / 2, yCenter + height / 2);
    glEnd();
  }
}

// ============================================================
//  DRAW UNDERWATER (Cross-section and depth)
// ============================================================
void drawUnderwater() {
  // Richer teal gradient
  glBegin(GL_QUADS);
  glColor4f(0.10f, 0.55f, 0.60f, 1.f);
  glVertex2f(0, WATER_TOP_Y);
  glColor4f(0.10f, 0.55f, 0.60f, 1.f);
  glVertex2f(WORLD_W, WATER_TOP_Y);
  glColor4f(0.01f, 0.06f, 0.12f, 1.f);
  glVertex2f(WORLD_W, SEABED_Y);
  glColor4f(0.01f, 0.06f, 0.12f, 1.f);
  glVertex2f(0, SEABED_Y);
  glEnd();

  // Waterline cross-section line
  int segs = 100;
  float dx = WORLD_W / segs;
  float t = gTime * 1.2f; // smoother

  glBegin(GL_TRIANGLE_STRIP);
  for (int i = 0; i <= segs; ++i) {
    float x = i * dx;
    float yw = WATER_TOP_Y + sinf(x * 0.015f + t) * 6.f +
               sinf(x * 0.035f + t * 1.2f) * 2.f;
    glColor4f(0.40f, 0.90f, 0.95f, 0.6f);
    glVertex2f(x, yw);
    glColor4f(0.40f, 0.90f, 0.95f, 0.0f);
    glVertex2f(x, yw - 15.f);
  }
  glEnd();

  glLineWidth(4.0f);
  glBegin(GL_LINE_STRIP);
  for (int i = 0; i <= segs; ++i) {
    float x = i * dx;
    float yw = WATER_TOP_Y + sinf(x * 0.015f + t) * 6.f +
               sinf(x * 0.035f + t * 1.2f) * 2.f;
    glColor4f(0.85f, 1.00f, 1.00f, 0.9f);
    glVertex2f(x, yw);
  }
  glEnd();
  glLineWidth(1.0f);

  // Tiny foam sparkles at crests
  for (int i = 0; i <= segs; ++i) {
    float x = i * dx;
    float yw = WATER_TOP_Y + sinf(x * 0.015f + t) * 6.f +
               sinf(x * 0.035f + t * 1.2f) * 2.f;
    if (sinf(x * 0.015f + t) > 0.8f && rand() % 3 == 0) {
      float fa = 0.5f + 0.5f * sinf(gTime * 4.f + i);
      glColor4f(1.f, 1.f, 1.f, fa);
      drawCircle(x, yw + 2.f, 1.5f, 6);
    }
  }
}

// ============================================================
//  DRAW GOD RAYS
// ============================================================
void drawLightRays() {
  for (int i = 0; i < NUM_RAYS; ++i) {
    float pulse =
        gRays[i].alpha * (0.8f + 0.2f * sinf(gTime * 1.2f + gRays[i].phase));
    float sway =
        sinf(gTime * gRays[i].speed + gRays[i].phase) * 30.f; // smoother
    float topX = gRays[i].x;
    float botX = gRays[i].x + gRays[i].botOffset + sway;
    float hw = gRays[i].width * 0.5f;

    glBegin(GL_QUADS);
    glColor4f(0.50f, 0.85f, 0.90f, pulse);
    glVertex2f(topX - hw, WATER_TOP_Y);
    glVertex2f(topX + hw, WATER_TOP_Y);
    glColor4f(0.15f, 0.50f, 0.60f, 0.f);
    glVertex2f(botX + hw * 2.f, SEABED_Y);
    glVertex2f(botX - hw * 2.f, SEABED_Y);
    glEnd();
  }
}

// ============================================================
//  DRAW CAUSTICS & SEABED
// ============================================================
void drawCaustics() {
  for (int i = 0; i < NUM_CAUSTICS; ++i) {
    float t = gTime * gCaustics[i].speed * 0.04f + gCaustics[i].phase; // slower
    float cx = gCaustics[i].x + sinf(t * 0.5f) * 20.f;
    float cy = gCaustics[i].y;
    float ww = gCaustics[i].w * (0.8f + 0.2f * sinf(t));
    float hh = gCaustics[i].h;

    glColor4f(0.60f, 0.95f, 0.90f, gCaustics[i].alpha);
    drawEllipse(cx, cy, ww, hh, 16);
  }
}

void drawSeabed() {
  glBegin(GL_QUADS);
  glColor4f(0.12f, 0.25f, 0.20f, 1.f);
  glVertex2f(0, SEABED_Y);
  glColor4f(0.12f, 0.25f, 0.20f, 1.f);
  glVertex2f(WORLD_W, SEABED_Y);
  glColor4f(0.04f, 0.08f, 0.10f, 1.f);
  glVertex2f(WORLD_W, 0);
  glColor4f(0.04f, 0.08f, 0.10f, 1.f);
  glVertex2f(0, 0);
  glEnd();

  int segs = 60;
  float dx = WORLD_W / segs;
  glBegin(GL_TRIANGLE_STRIP);
  for (int i = 0; i <= segs; ++i) {
    float x = i * dx;
    float y = SEABED_Y + sinf(x * 0.015f) * 12.f + sinf(x * 0.045f) * 4.f;
    glColor4f(0.15f, 0.30f, 0.25f, 1.f);
    glVertex2f(x, y);
    glColor4f(0.08f, 0.15f, 0.12f, 1.f);
    glVertex2f(x, y - 15.f);
  }
  glEnd();
}

// ============================================================
//  DRAW UNDERWATER FRAMING (Seaweed, Coral, Ambient Fish)
// ============================================================
void drawUnderwaterFraming() {
  // Distant coral silhouettes
  glColor4f(0.06f, 0.18f, 0.25f, 0.6f);
  for (int i = 0; i < 6; ++i) {
    float cx = 100.f + i * 160.f;
    float ch = 50.f + sinf(i * 2.f) * 25.f;
    drawEllipse(cx, SEABED_Y, 70.f, ch, 16);
    drawEllipse(cx + 30, SEABED_Y, 40.f, ch * 1.3f, 16);
  }

  // Ambient tiny distant fish schools
  glColor4f(0.08f, 0.28f, 0.38f, 0.5f);
  for (int i = 0; i < 20; ++i) {
    float fx = fmodf(50.f + i * 85.f + gTime * (8.f + i % 4), WORLD_W);
    float fy = SEABED_Y + 40.f + i * 12.f + sinf(gTime * 0.4f + i) * 12.f;
    drawEllipse(fx, fy, 6, 2, 8);
  }

  // Foreground Seaweed
  for (int group = 0; group < 3; ++group) {
    for (int i = 0; i < gFgSeaweed[group].count; ++i) {
      SeaweedStrand &strand = gFgSeaweed[group].strands[i];
      float sway = sinf(gTime * gFgSeaweed[group].swaySpd + strand.phase) *
                   gFgSeaweed[group].swayAmp;

      glColor4f(0.02f, 0.10f, 0.08f, 0.95f);
      glLineWidth(5.0f);
      glBegin(GL_LINE_STRIP);
      for (int s = 0; s <= 10; ++s) {
        float t = s / 10.0f;
        float bend =
            t * t * (2.0f - t); // 0 at bottom, 37.5% at mid, 100% at top
        float sx = strand.x + sway * bend;
        float sy = SEABED_Y + strand.height * t;
        glVertex2f(sx, sy);
      }
      glEnd();
      glLineWidth(1.0f);

      // Wider leaves along the stem
      for (int s = 2; s <= 9; ++s) {
        float t = s / 10.0f;
        float bend = t * t * (2.0f - t);
        float sx = strand.x + sway * bend;
        float sy = SEABED_Y + strand.height * t;
        drawEllipse(sx - 6, sy, 10, 5, 8);
        drawEllipse(sx + 6, sy, 10, 5, 8);
      }
    }
  }

  // Midground Seaweed
  for (int group = 0; group < 4; ++group) {
    for (int i = 0; i < gMgSeaweed[group].count; ++i) {
      SeaweedStrand &strand = gMgSeaweed[group].strands[i];
      float sway = sinf(gTime * gMgSeaweed[group].swaySpd + strand.phase) *
                   gMgSeaweed[group].swayAmp;

      glColor4f(0.04f, 0.15f, 0.18f, 0.8f);
      glLineWidth(3.0f);
      glBegin(GL_LINE_STRIP);
      for (int s = 0; s <= 10; ++s) {
        float t = s / 10.0f;
        float bend = t * t * (2.0f - t);
        float sx = strand.x + sway * bend;
        float sy = SEABED_Y + strand.height * t;
        glVertex2f(sx, sy);
      }
      glEnd();
      glLineWidth(1.0f);
    }
  }
}

// ============================================================
//  DRAW PARTICLES (Bubbles & Plankton)
// ============================================================
void drawBubbles() {
  for (int i = 0; i < NUM_BUBBLES; ++i) {
    if (gBubbles[i].y > WATER_TOP_Y)
      continue;
    float r = gBubbles[i].r;
    float dx2 = gBubbles[i].x +
                sinf(gTime * 0.8f + gBubbles[i].driftPhase) * gBubbles[i].drift;
    glColor4f(0.70f, 0.95f, 1.f, gBubbles[i].alpha);
    drawCircleOutline(dx2, gBubbles[i].y, r, 10);
    glColor4f(1.f, 1.f, 1.f, gBubbles[i].alpha * 0.8f);
    drawCircle(dx2 - r * .3f, gBubbles[i].y + r * .3f, r * .3f, 6);
  }
}

void drawPlankton() {
  for (int i = 0; i < NUM_PLANKTON; ++i) {
    float px = gPlankton[i].x + sinf(gTime * .3f + gPlankton[i].phase) * 12.f;
    float py =
        gPlankton[i].y + sinf(gTime * .5f + gPlankton[i].phase * 1.5f) * 8.f;
    if (py > WATER_TOP_Y || py < SEABED_Y)
      continue;
    glColor4f(0.50f, 0.85f, 0.95f, gPlankton[i].alpha);
    drawCircle(px, py, gPlankton[i].r, 6);
  }
}

// ============================================================
//  DRAW FISH
// ============================================================
static void drawOneFish(const Fish &f) {
  float drawX, drawY;
  if (f.caught && f.catchTimer > 0.f) {
    float t = clampF(1.f - f.catchTimer / 0.65f, 0.f, 1.f);
    float easeT = t * t * (3.f - 2.f * t); // smoothstep lerp
    drawX = lerp(f.x, f.lerpX, easeT);
    drawY = lerp(f.y, f.lerpY, easeT);
  } else {
    drawX = f.x;
    drawY = f.y + sinf(gTime * f.freq + f.phase) * f.amp;
  }
  float sz = f.size;
  bool faceLeft = f.speed < 0;
  if (f.caught)
    faceLeft = (f.lerpX < f.x);

  float layerBright = 0.40f + f.layer * 0.30f;
  float layerAlpha = 0.40f + f.layer * 0.30f;
  float sq = 1.f + 0.05f * sinf(gTime * f.freq * 2.f + f.phase);

  glPushMatrix();
  glTranslatef(drawX, drawY, 0);
  if (faceLeft)
    glScalef(-1, 1, 1);
  glScalef(1.f / sq, sq, 1);

  float fr, fg, fb;
  if (f.type == FISH_SMALL) {
    fr = 0.20f;
    fg = 0.60f;
    fb = 0.85f;
  }
  if (f.type == FISH_MEDIUM) {
    fr = 0.45f;
    fg = 0.25f;
    fb = 0.60f;
  }
  if (f.type == FISH_GOLDEN) {
    fr = 0.95f;
    fg = 0.75f;
    fb = 0.15f;
  }
  fr *= layerBright;
  fg *= layerBright;
  fb *= layerBright;

  float tw = sinf(gTime * f.freq * 3.0f + f.phase) * 20.f; // smoother tail

  glColor4f(fr, fg, fb, layerAlpha);
  drawEllipse(sz * .1f, 0, sz * .9f, sz * .5f, 24);
  glColor4f(fminf(fr + .3f, 1.f), fminf(fg + .3f, 1.f), fminf(fb + .3f, 1.f),
            layerAlpha * .5f);
  drawEllipse(sz * .1f, -sz * .15f, sz * .6f, sz * .25f, 16);

  glPushMatrix();
  glTranslatef(-sz * .8f, 0, 0);
  glRotatef(tw, 0, 0, 1);
  glColor4f(fr * .8f, fg * .8f, fb * .8f, layerAlpha);
  glBegin(GL_TRIANGLES);
  glVertex2f(0, 0);
  glVertex2f(-sz * .7f, sz * .6f);
  glVertex2f(-sz * .7f, -sz * .6f);
  glEnd();
  glPopMatrix();

  glColor4f(fr * .7f, fg * .7f, fb * .7f, layerAlpha);
  drawEllipse(sz * .1f, sz * .5f, sz * .3f, sz * .2f, 10);
  drawEllipse(sz * .2f, -sz * .2f, sz * .25f, sz * .1f, 8);

  glColor4f(0.9f, 0.9f, 0.9f, layerAlpha);
  drawCircle(sz * .5f, sz * .1f, sz * .12f, 12);
  glColor4f(0.1f, 0.1f, 0.1f, layerAlpha);
  drawCircle(sz * .53f, sz * .1f, sz * .06f, 8);

  if (f.type == FISH_GOLDEN) {
    glColor4f(1.f, .9f, .4f, 0.2f * layerAlpha);
    drawEllipse(0, 0, sz * 1.3f, sz * .8f, 20);
  }
  glPopMatrix();
}

void drawFish() {
  for (int lay = 0; lay < 3; ++lay)
    for (int i = 0; i < NUM_FISH; ++i)
      if (gFish[i].layer == lay)
        drawOneFish(gFish[i]);
}

// ============================================================
//  DRAW FISHERMAN (Dynamic cinematic pose + Rim light)
// ============================================================
void drawFisherman() {
  // Slightly enlarged overall scale
  float fx = FISHERMAN_X, fy = FISHERMAN_Y;
  float scale = 1.05f;

  float armA = -35.f, rodA = -45.f, lean = -18.f; // more exaggerated lean
  if (gNet.state == NET_WINDUP) {
    float t = smoothStep(gNet.stateTimer / 0.5f);
    armA = lerp(-35.f, 50.f, t);
    rodA = lerp(-45.f, 60.f, t);
    lean = lerp(-18.f, 15.f, t);
  } else if (gNet.state == NET_FLYING || gNet.state == NET_EXPANDING ||
             gNet.state == NET_SINKING) {
    armA = 30.f;
    rodA = 25.f;
    lean = 5.f;
  } else if (gNet.state == NET_RETRACTING) {
    float t = smoothStep(gNet.stateTimer / 0.7f);
    armA = lerp(30.f, -35.f, t);
    rodA = lerp(25.f, -45.f, t);
    lean = lerp(5.f, -18.f, t);
  }

  const float SR = 0.04f, SG = 0.02f, SB = 0.08f;

  glPushMatrix();
  glTranslatef(fx, fy, 0);
  glScalef(scale, scale, 1.f);
  glRotatef(lean, 0, 0, 1);

  // Legs
  glColor4f(SR, SG, SB, 1.f);
  glBegin(GL_QUADS);
  glVertex2f(-5, 0);
  glVertex2f(-15, 0);
  glVertex2f(-22, -40);
  glVertex2f(-12, -40);
  glEnd();
  glBegin(GL_QUADS);
  glVertex2f(5, 0);
  glVertex2f(15, 0);
  glVertex2f(28, -40);
  glVertex2f(18, -40);
  glEnd();

  // Torso
  glBegin(GL_QUADS);
  glVertex2f(-12, 0);
  glVertex2f(12, 0);
  glVertex2f(16, 45);
  glVertex2f(-10, 45);
  glEnd();

  // Head
  drawCircle(2, 58, 16.f, 20);

  // Hat
  glBegin(GL_TRIANGLES);
  glVertex2f(2, 85);
  glVertex2f(-35, 62);
  glVertex2f(40, 62);
  glEnd();
  drawEllipse(2, 62, 37, 6, 16);

  // Left arm
  glPushMatrix();
  glTranslatef(-10, 40, 0);
  glRotatef(armA, 0, 0, 1);
  glBegin(GL_QUADS);
  glVertex2f(-6, 0);
  glVertex2f(6, 0);
  glVertex2f(5, 28);
  glVertex2f(-5, 28);
  glEnd();
  glPopMatrix();

  // Right arm + rod
  glPushMatrix();
  glTranslatef(12, 40, 0);
  glRotatef(rodA, 0, 0, 1);
  glBegin(GL_QUADS);
  glVertex2f(-5, 0);
  glVertex2f(5, 0);
  glVertex2f(4, 25);
  glVertex2f(-4, 25);
  glEnd();
  glTranslatef(0, 25, 0);
  glBegin(GL_QUADS);
  glVertex2f(-4, 0);
  glVertex2f(4, 0);
  glVertex2f(3, 18);
  glVertex2f(-3, 18);
  glEnd();

  // Rod
  glColor4f(0.12f, 0.06f, 0.03f, 1.f);
  glLineWidth(4.0f);
  glBegin(GL_LINE_STRIP);
  glVertex2f(0, 18);
  for (int i = 1; i <= 10; ++i) {
    float t = i / 10.0f;
    float rx = lerp(0.f, -120.f, t);
    float ry = lerp(18.f, 90.f, t) - sinf(t * PI) * 40.f;
    glVertex2f(rx, ry);
  }
  glEnd();

  // Line
  glColor4f(0.8f, 0.8f, 0.8f, 0.3f);
  glLineWidth(1.5f);
  glBegin(GL_LINES);
  glVertex2f(-120, 90);
  glVertex2f(-160, 20);
  glEnd();
  glPopMatrix(); // right arm

  // ---- RIM LIGHTING (Sunset Edge Glow) ----
  // Draw subtle warm highlight on the left/top edges facing the sun
  glColor4f(1.0f, 0.65f, 0.20f, 0.7f);
  glLineWidth(2.5f);
  // Back/shoulder rim
  glBegin(GL_LINE_STRIP);
  glVertex2f(-12, 0);
  glVertex2f(-10, 45);
  glEnd();
  // Hat rim
  glBegin(GL_LINE_STRIP);
  glVertex2f(-35, 62);
  glVertex2f(2, 85);
  glEnd();
  glLineWidth(1.0f);

  glPopMatrix(); // main fisherman
}

// ============================================================
//  DRAW NET & SPLASH
// ============================================================
void drawNet() {
  if (gNet.state == NET_IDLE || gNet.state == NET_DONE)
    return;
  float nx = gNet.x, ny = gNet.y, r = gNet.radius;
  float netA = (ny < WATER_TOP_Y - 5) ? 0.4f : 0.7f;

  glPushMatrix();
  glTranslatef(nx, ny, 0);
  glRotatef(gNet.angle, 0, 0, 1);

  glColor4f(0.9f, 0.8f, 0.6f, netA);
  glLineWidth(1.2f);
  int radials = 16;
  glBegin(GL_LINES);
  for (int i = 0; i < radials; ++i) {
    float ang = 2.f * PI * i / radials;
    glVertex2f(0, 0);
    glVertex2f(cosf(ang) * r, sinf(ang) * r);
  }
  glEnd();

  for (int ring = 1; ring <= 5; ++ring) {
    float rr = r * ring / 5.0f;
    glBegin(GL_LINE_LOOP);
    for (int j = 0; j < 32; ++j) {
      float ang = 2.f * PI * j / 32;
      glVertex2f(cosf(ang) * rr, sinf(ang) * rr);
    }
    glEnd();
  }

  glColor4f(.5f, .5f, .3f, netA);
  for (int i = 0; i < radials; ++i) {
    float ang = 2.f * PI * i / radials;
    drawCircle(cosf(ang) * r, sinf(ang) * r, 3.f, 8);
  }
  glPopMatrix();

  if (gNet.state == NET_FLYING || gNet.state == NET_EXPANDING ||
      gNet.state == NET_SINKING) {
    glColor4f(.8f, .8f, .8f, .25f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2f(FISHERMAN_X - 80, FISHERMAN_Y + 60);
    glVertex2f(nx, ny);
    glEnd();
  }
}

void drawSplash() {
  if (!gSplashActive)
    return;
  glLineWidth(2.0f);
  for (int i = 0; i < MAX_RIPPLES; ++i) {
    if (gRipples[i].r >= gRipples[i].maxR)
      continue;
    glColor4f(1.f, 1.f, 1.f, gRipples[i].alpha);
    drawCircleOutline(gRipples[i].x, gRipples[i].y, gRipples[i].r, 40);
  }
  glLineWidth(1.f);
  for (int i = 0; i < MAX_SPLASHES; ++i) {
    if (!gSplash[i].active)
      continue;
    glColor4f(1.f, 1.f, 1.f, gSplash[i].alpha);
    drawCircle(gSplash[i].x, gSplash[i].y, gSplash[i].r, 6);
  }
}

// ============================================================
//  DRAW VIGNETTE
// ============================================================
void drawVignette() {
  glBegin(GL_QUADS);
  glColor4f(0, 0, 0, 0.6f);
  glVertex2f(0, WORLD_H);
  glColor4f(0, 0, 0, 0.6f);
  glVertex2f(WORLD_W, WORLD_H);
  glColor4f(0, 0, 0, 0.f);
  glVertex2f(WORLD_W, WORLD_H - 180);
  glColor4f(0, 0, 0, 0.f);
  glVertex2f(0, WORLD_H - 180);

  glColor4f(0, 0, 0, 0.f);
  glVertex2f(0, 180);
  glColor4f(0, 0, 0, 0.f);
  glVertex2f(WORLD_W, 180);
  glColor4f(0, 0, 0, 0.8f);
  glVertex2f(WORLD_W, 0);
  glColor4f(0, 0, 0, 0.8f);
  glVertex2f(0, 0);

  glColor4f(0, 0, 0, 0.5f);
  glVertex2f(0, 0);
  glColor4f(0, 0, 0, 0.f);
  glVertex2f(180, 0);
  glColor4f(0, 0, 0, 0.f);
  glVertex2f(180, WORLD_H);
  glColor4f(0, 0, 0, 0.5f);
  glVertex2f(0, WORLD_H);

  glColor4f(0, 0, 0, 0.f);
  glVertex2f(WORLD_W - 180, 0);
  glColor4f(0, 0, 0, 0.5f);
  glVertex2f(WORLD_W, 0);
  glColor4f(0, 0, 0, 0.5f);
  glVertex2f(WORLD_W, WORLD_H);
  glColor4f(0, 0, 0, 0.f);
  glVertex2f(WORLD_W - 180, WORLD_H);
  glEnd();
}

// ============================================================
//  DRAW UI & END SCREEN
// ============================================================
void drawUI() {
  // Base HUD
  glColor4f(0.02f, 0.01f, 0.07f, 0.5f);
  drawRoundedRect(12, WORLD_H - 132, 256, WORLD_H - 12, 10, 8);
  glColor4f(0.9f, 0.7f, 0.3f, 0.4f);
  glBegin(GL_LINE_LOOP);
  glVertex2f(12, WORLD_H - 12);
  glVertex2f(256, WORLD_H - 12);
  glVertex2f(256, WORLD_H - 132);
  glVertex2f(12, WORLD_H - 132);
  glEnd();

  char buf[64];
  glColor4f(1.f, 0.95f, 0.7f, 1.f);
  snprintf(buf, sizeof(buf), "Score: %d", gGame.score);
  renderString(30, WORLD_H - 40, buf, GLUT_BITMAP_HELVETICA_18);
  snprintf(buf, sizeof(buf), "Caught: %d", gGame.fishCaught);
  renderString(30, WORLD_H - 64, buf, GLUT_BITMAP_HELVETICA_18);
  snprintf(buf, sizeof(buf), "Time: %ds", (int)gGame.timeLeft);
  renderString(30, WORLD_H - 88, buf, GLUT_BITMAP_HELVETICA_18);

  // Angle & Strength UI feedback
  glColor4f(1.f, 0.75f, 0.3f, 0.8f);
  int angleDeg =
      (int)fabsf(180.f - gGame.throwAngleDeg); // Relative to ground (0 to 80)
  int strengthPct = (int)(gGame.throwStrength * 100.f);
  snprintf(buf, sizeof(buf), "Angle: %d deg", angleDeg);
  renderString(30, WORLD_H - 112, buf, GLUT_BITMAP_HELVETICA_12);
  snprintf(buf, sizeof(buf), "Power: %d%%", strengthPct);
  renderString(140, WORLD_H - 112, buf, GLUT_BITMAP_HELVETICA_12);

  glColor4f(0, 0, 0, 0.4f);
  glBegin(GL_QUADS);
  glVertex2f(0, 0);
  glVertex2f(WORLD_W, 0);
  glVertex2f(WORLD_W, 30);
  glVertex2f(0, 30);
  glEnd();
  glColor4f(1.f, 0.9f, 0.7f, 0.8f);
  renderString(15, 10,
               "SPACE: Throw  |  L/R: Power  |  UP/DOWN: Angle  |  R: Reset  | "
               " ESC: Quit",
               GLUT_BITMAP_HELVETICA_12);

  // Redesigned Aiming Guide (Projectile Arc)
  if (gNet.state == NET_IDLE || gNet.state == NET_DONE) {
    float aimRad = degToRad(gGame.throwAngleDeg);
    float v = 150.f + gGame.throwStrength * 350.f; // Match throwNet logic
    float startX = FISHERMAN_X - 20.f;
    float startY = FISHERMAN_Y + 50.f;

    float tStep = 0.05f;
    for (int i = 1; i <= 25; ++i) {
      float t = i * tStep;
      float px = startX + cosf(aimRad) * v * t;
      float py = startY + sinf(aimRad) * v * t - 0.5f * 600.f * t * t; // Arc

      float alpha = 0.8f * (1.f - (float)i / 25.f); // Fade out
      glColor4f(1.f, 1.f, 1.f, alpha);
      drawCircle(px, py, 2.5f, 8);

      if (py < WATER_TOP_Y - 20.f)
        break; // Stop near water surface
    }
  }

  for (int i = 0; i < MAX_POPUPS; ++i) {
    if (!gPopups[i].active)
      continue;
    char p[16];
    snprintf(p, sizeof(p), "+%d", gPopups[i].value);
    glColor4f(1.f, 1.f, 0.3f, gPopups[i].alpha);
    renderString(gPopups[i].x, gPopups[i].y, p, GLUT_BITMAP_HELVETICA_18);
  }

  // Game Over Fade Overlay & Panel
  if (gGame.gameOverAlpha > 0.0f) {
    float a = gGame.gameOverAlpha;

    // Screen darkening
    glColor4f(0, 0, 0, a * 0.65f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);
    glVertex2f(WORLD_W, 0);
    glVertex2f(WORLD_W, WORLD_H);
    glVertex2f(0, WORLD_H);
    glEnd();

    // Panel Background
    glColor4f(0.08f, 0.02f, 0.12f, a * 0.9f);
    drawRoundedRect(350, 220, 850, 500, 15, 16);

    // Panel Border
    glColor4f(0.9f, 0.7f, 0.3f, a * 0.7f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(350, 220);
    glVertex2f(850, 220);
    glVertex2f(850, 500);
    glVertex2f(350, 500);
    glEnd();
    glLineWidth(1.0f);

    // Text
    glColor4f(1.f, 0.85f, 0.3f, a);
    renderString(470, 430, "Fishing Complete", GLUT_BITMAP_TIMES_ROMAN_24);

    char fo[64];
    glColor4f(1.f, 1.f, 1.f, a);
    snprintf(fo, sizeof(fo), "Final Score: %d", gGame.score);
    renderString(500, 360, fo, GLUT_BITMAP_HELVETICA_18);
    snprintf(fo, sizeof(fo), "Fish Caught: %d", gGame.fishCaught);
    renderString(500, 320, fo, GLUT_BITMAP_HELVETICA_18);

    glColor4f(0.7f, 0.9f, 0.6f, a * 0.9f);
    renderString(460, 260, "[R] Play Again    [ESC] Quit",
                 GLUT_BITMAP_HELVETICA_18);
  }
}

// ============================================================
//  LOGIC
// ============================================================
void spawnSplash(float cx, float cy) {
  gSplashActive = true;
  for (int i = 0; i < MAX_RIPPLES; ++i) {
    gRipples[i].x = cx;
    gRipples[i].y = cy;
    gRipples[i].r = 5.f + i * 5.f;
    gRipples[i].maxR = 30.f + i * 20.f;
    gRipples[i].alpha = 0.9f - i * 0.12f;
    gRipples[i].speed = 60.f + i * 20.f;
  }
  for (int i = 0; i < MAX_SPLASHES; ++i) {
    float ang = randF(0, 2.f * PI);
    float spd = randF(30.f, 150.f);
    gSplash[i].x = cx + randF(-10, 10);
    gSplash[i].y = cy;
    gSplash[i].vx = cosf(ang) * spd;
    gSplash[i].vy = fabsf(sinf(ang)) * spd + 60.f;
    gSplash[i].alpha = randF(.6f, 1.f);
    gSplash[i].r = randF(1.5f, 5.f);
    gSplash[i].active = true;
  }
}

void spawnPopup(float x, float y, int val) {
  for (int i = 0; i < MAX_POPUPS; ++i)
    if (!gPopups[i].active) {
      gPopups[i].x = x;
      gPopups[i].y = y;
      gPopups[i].vy = 50.f;
      gPopups[i].alpha = 1.f;
      gPopups[i].value = val;
      gPopups[i].active = true;
      return;
    }
}

void checkFishCollisions() {
  for (int i = 0; i < NUM_FISH; ++i) {
    if (gFish[i].caught)
      continue;
    float bodyY = gFish[i].y +
                  sinf(gTime * gFish[i].freq + gFish[i].phase) * gFish[i].amp;
    float dx = gFish[i].x - gNet.x, dy = bodyY - gNet.y;
    if (sqrtf(dx * dx + dy * dy) < gNet.radius * 0.8f) {
      gFish[i].caught = true;
      gFish[i].catchTimer = 0.7f;
      gFish[i].lerpX = gNet.x;
      gFish[i].lerpY = gNet.y;
      int pts = (gFish[i].type == FISH_GOLDEN)   ? 50
                : (gFish[i].type == FISH_MEDIUM) ? 20
                                                 : 10;
      gGame.score += pts;
      gGame.fishCaught++;
      spawnPopup(gFish[i].x, bodyY + 30, pts);
    }
  }
}

void throwNet() {
  if (gNet.state != NET_IDLE && gNet.state != NET_DONE)
    return;
  if (gGame.gameOver)
    return;
  gNet.state = NET_WINDUP;
  gNet.stateTimer = 0.f;
  gNet.startX = FISHERMAN_X - 20.f;
  gNet.startY = FISHERMAN_Y + 50.f;
  gNet.x = gNet.startX;
  gNet.y = gNet.startY;
  gNet.flyT = 0.f;
  gNet.angle = 0.f;
  gNet.radius = 5.f;

  float aimRad = degToRad(gGame.throwAngleDeg);
  float v = 150.f + gGame.throwStrength * 350.f;
  float hitX = gNet.startX;
  float tStep = 0.05f;
  for (int i = 1; i <= 40; ++i) {
    float t = i * tStep;
    hitX = gNet.startX + cosf(aimRad) * v * t;
    float hitY = gNet.startY + sinf(aimRad) * v * t - 0.5f * 600.f * t * t;
    if (hitY < WATER_TOP_Y - 20.f)
      break;
  }

  gNet.targetX = clampF(hitX, 50.f, WORLD_W - 50.f);
  gNet.targetY = WATER_TOP_Y - 20.f;
  gNet.maxRadius = 60.f + gGame.throwStrength * 60.f;
}

void resetGame() {
  gGame.score = 0;
  gGame.fishCaught = 0;
  gGame.timeLeft = 90.f;
  gGame.gameOver = false;
  gGame.gameOverAlpha = 0.0f;
  gGame.throwAngleDeg = 140.f;
  gGame.throwStrength = 0.6f;
  gNet.state = NET_IDLE;
  gNet.radius = 0.f;
  gSplashActive = false;
  for (int i = 0; i < MAX_POPUPS; ++i)
    gPopups[i].active = false;
  for (int i = 0; i < MAX_SPLASHES; ++i)
    gSplash[i].active = false;
  initFish();
  initBubbles();
}

void updateAnimation(int val) {
  auto now = std::chrono::high_resolution_clock::now();
  std::chrono::duration<float> elapsed = now - gLastTime;
  gDt = clampF(elapsed.count(), 0.0f, 0.05f);
  gLastTime = now;
  gTime += gDt;

  gCamX = sinf(gTime * 0.3f) * 2.f;
  gCamY = sinf(gTime * 0.2f + 1.f) * 1.5f;

  if (!gGame.gameOver) {
    gGame.timeLeft -= gDt;
    if (gGame.timeLeft <= 0.f) {
      gGame.timeLeft = 0.f;
      gGame.gameOver = true;
    }
  } else {
    // Fade in game over screen smoothly
    gGame.gameOverAlpha += gDt * 0.6f;
    if (gGame.gameOverAlpha > 1.0f)
      gGame.gameOverAlpha = 1.0f;
  }

  // Preserve background animations always
  for (int i = 0; i < NUM_CLOUDS; ++i) {
    gClouds[i].x += gClouds[i].speed * gDt;
    if (gClouds[i].x > WORLD_W + gClouds[i].w)
      gClouds[i].x = -gClouds[i].w;
  }
  for (int i = 0; i < NUM_BIRDS; ++i) {
    gBirds[i].x += gBirds[i].speed * gDt;
    if (gBirds[i].x > WORLD_W + 50)
      gBirds[i].x = -50.f;
  }
  for (int i = 0; i < NUM_BUBBLES; ++i) {
    gBubbles[i].y += gBubbles[i].speed * gDt;
    if (gBubbles[i].y > WATER_TOP_Y + 5) {
      gBubbles[i].y = SEABED_Y + randF(0, 20);
      gBubbles[i].x = randF(20.f, WORLD_W - 20.f);
    }
  }
  for (int i = 0; i < NUM_PLANKTON; ++i) {
    gPlankton[i].y += gPlankton[i].speed * gDt * 0.5f;
    if (gPlankton[i].y > WATER_TOP_Y)
      gPlankton[i].y = SEABED_Y;
  }

  for (int i = 0; i < NUM_FISH; ++i) {
    if (gFish[i].caught) {
      gFish[i].catchTimer -= gDt;
      if (gFish[i].catchTimer <= 0.f) {
        gFish[i].caught = false;
        gFish[i].catchTimer = 0.f;
        gFish[i].x = randF(50.f, WORLD_W - 50.f);
        gFish[i].y = randF(SEABED_Y + 20.f, WATER_TOP_Y - 30.f);
        gFish[i].phase = randF(0, 2.f * PI);
      }
      continue;
    }
    gFish[i].x += gFish[i].speed * gDt;
    if (gFish[i].x > WORLD_W - 50.f && gFish[i].speed > 0)
      gFish[i].speed = -fabsf(gFish[i].speed);
    if (gFish[i].x < 50.f && gFish[i].speed < 0)
      gFish[i].speed = fabsf(gFish[i].speed);

    if (gNet.state == NET_EXPANDING || gNet.state == NET_SINKING) {
      float bodyY = gFish[i].y +
                    sinf(gTime * gFish[i].freq + gFish[i].phase) * gFish[i].amp;
      float ddx = gFish[i].x - gNet.x, ddy = bodyY - gNet.y;
      float dist = sqrtf(ddx * ddx + ddy * ddy);
      if (dist < gNet.radius * 1.5f && !gFish[i].caught) {
        float nudge = (1.f - dist / (gNet.radius * 1.5f)) * 50.f *
                      gDt; // smoother evasion
        if (ddx >= 0)
          gFish[i].speed += nudge;
        else
          gFish[i].speed -= nudge;
      }
    }
  }

  gNet.stateTimer += gDt;
  switch (gNet.state) {
  case NET_IDLE:
  case NET_DONE:
    break;
  case NET_WINDUP:
    if (gNet.stateTimer >= 0.5f) {
      gNet.state = NET_FLYING;
      gNet.stateTimer = 0.f;
      gNet.flyT = 0.f;
    }
    break;
  case NET_FLYING: {
    gNet.flyT += gDt * 1.5f;
    if (gNet.flyT > 1.f)
      gNet.flyT = 1.f;
    float t = smoothStep(gNet.flyT);
    float cpX = (gNet.startX + gNet.targetX) * .5f;
    float cpY = fmaxf(gNet.startY, gNet.targetY) + 150.f;
    gNet.x = (1 - t) * (1 - t) * gNet.startX + 2 * (1 - t) * t * cpX +
             t * t * gNet.targetX;
    gNet.y = (1 - t) * (1 - t) * gNet.startY + 2 * (1 - t) * t * cpY +
             t * t * gNet.targetY;
    gNet.angle += 400.f * gDt;
    gNet.radius = 5.f + t * 20.f;
    if (gNet.flyT >= 1.f) {
      gNet.state = NET_EXPANDING;
      gNet.stateTimer = 0.f;
      spawnSplash(gNet.targetX, WATER_TOP_Y);
    }
    break;
  }
  case NET_EXPANDING: {
    float et = smoothStep(gNet.stateTimer / .6f);
    if (et > 1.f)
      et = 1.f;
    gNet.radius = 25.f + et * (gNet.maxRadius - 25.f);
    gNet.angle += 60.f * gDt;
    if (et >= 0.7f)
      checkFishCollisions();
    if (gNet.stateTimer >= .6f) {
      gNet.state = NET_SINKING;
      gNet.stateTimer = 0.f;
    }
    break;
  }
  case NET_SINKING:
    gNet.y -= 120.f * gDt;
    gNet.radius *= (1.f - gDt * .3f);
    if (gNet.stateTimer >= 1.5f) {
      gNet.state = NET_RETRACTING;
      gNet.stateTimer = 0.f;
    }
    break;
  case NET_RETRACTING: {
    float t = smoothStep(gNet.stateTimer / .7f);
    if (t > 1.f)
      t = 1.f;
    gNet.x = lerp(gNet.targetX, gNet.startX, t);
    gNet.y = lerp(gNet.y, gNet.startY, gDt * 3.5f);
    gNet.radius *= (1.f - gDt * 2.5f);
    if (gNet.radius < 0)
      gNet.radius = 0;
    if (gNet.stateTimer >= .7f) {
      gNet.state = NET_DONE;
      gNet.radius = 0.f;
    }
    break;
  }
  }

  for (int i = 0; i < MAX_RIPPLES; ++i)
    if (gRipples[i].r < gRipples[i].maxR) {
      gRipples[i].r += gRipples[i].speed * gDt;
      gRipples[i].alpha -= 0.6f * gDt;
      if (gRipples[i].alpha < 0)
        gRipples[i].alpha = 0;
    }

  bool any = false;
  for (int i = 0; i < MAX_SPLASHES; ++i) {
    if (!gSplash[i].active)
      continue;
    gSplash[i].x += gSplash[i].vx * gDt;
    gSplash[i].y += gSplash[i].vy * gDt;
    gSplash[i].vy -= 200.f * gDt;
    gSplash[i].alpha -= 1.2f * gDt;
    if (gSplash[i].alpha <= 0)
      gSplash[i].active = false;
    else
      any = true;
  }
  if (!any)
    gSplashActive = false;

  for (int i = 0; i < MAX_POPUPS; ++i) {
    if (!gPopups[i].active)
      continue;
    gPopups[i].y += gPopups[i].vy * gDt;
    gPopups[i].alpha -= 0.9f * gDt;
    if (gPopups[i].alpha <= 0)
      gPopups[i].active = false;
  }

  glutPostRedisplay();
  glutTimerFunc(16, updateAnimation, 0);
}

void handleKeyboard(unsigned char key, int x, int y) {
  switch (key) {
  case ' ':
    throwNet();
    break;
  case 'r':
  case 'R':
    resetGame();
    break;
  case 27:
    exit(0);
    break;
  }
}
void handleSpecial(int key, int x, int y) {
  // Controls swapped per requirements
  switch (key) {
  case GLUT_KEY_UP:
    gGame.throwAngleDeg = clampF(gGame.throwAngleDeg - 2.f, 100.f, 180.f);
    break;
  case GLUT_KEY_DOWN:
    gGame.throwAngleDeg = clampF(gGame.throwAngleDeg + 2.f, 100.f, 180.f);
    break;
  case GLUT_KEY_RIGHT:
    gGame.throwStrength = clampF(gGame.throwStrength - 0.02f, 0.2f, 1.0f);
    break;
  case GLUT_KEY_LEFT:
    gGame.throwStrength = clampF(gGame.throwStrength + 0.02f, 0.2f, 1.0f);
    break;
  }
}

// ============================================================
//  DISPLAY
// ============================================================
void display() {
  glClear(GL_COLOR_BUFFER_BIT);

  glLoadIdentity();
  glTranslatef(gCamX, gCamY, 0);

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  drawSky();
  drawSun();
  drawClouds();
  drawDistantSilhouettes();
  drawBirds();

  drawWater();

  drawUnderwater();
  drawLightRays();
  drawCaustics();
  drawSeabed();
  drawUnderwaterFraming();

  drawPlankton();
  drawBubbles();
  drawFish();

  drawLeftForegroundRock();
  drawRightForegroundRock();
  drawTopPalmLeaves();

  drawFisherman();
  drawSplash();
  drawNet();

  glLoadIdentity();
  drawVignette();
  drawUI();

  glutSwapBuffers();
}

void reshape(int w, int h) {
  glViewport(0, 0, w, h);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluOrtho2D(0, WORLD_W, 0, WORLD_H);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
}

int main(int argc, char **argv) {
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
  glutInitWindowSize(WIN_W, WIN_H);
  glutInitWindowPosition(70, 50);
  glutCreateWindow("Sunset Shore Fishing Adventure");
  glClearColor(0.0f, 0.0f, 0.0f, 1.f);

  initPalms();
  initSeaweed();
  initClouds();
  initBirds();
  initBubbles();
  initFish();
  initRays();
  initPlankton();
  initCaustics();

  resetGame();

  glutDisplayFunc(display);
  glutReshapeFunc(reshape);
  glutKeyboardFunc(handleKeyboard);
  glutSpecialFunc(handleSpecial);

  gLastTime = std::chrono::high_resolution_clock::now();
  glutTimerFunc(16, updateAnimation, 0);
  glutMainLoop();
  return 0;
}
