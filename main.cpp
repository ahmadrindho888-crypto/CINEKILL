// Cinematic Kill + Counter, plugin AML untuk GTA SA Android 32-bit
#include <mod/amlmod.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

MYMOD(net.gw.cinekill, CineKill, 0.1, gw)

struct CRect { float left, top, right, bottom; };
struct CRGBA { uint8_t r, g, b, a; };
struct RsGlobalT { const char* name; int w, h; };

static void (*DrawRect)(const CRect&, const CRGBA&);
static void* (*FindPlayerPed)(int);
static float* timeScale;
static RsGlobalT* rs;

static double cineEnd = 0, counterEnd = 0, lastFrame = 0;
static float stamina = 100.0f;
static int btnFinger = -1;

static double Now() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static CRect Button() {
    float s = rs->h * 0.14f;
    float x = rs->w * 0.62f, y = rs->h * 0.55f;
    return { x, y, x + s, y + s };
}

static void Box(float l, float t, float r, float b, CRGBA c) {
    CRect rc = { l, t, r, b };
    DrawRect(rc, c);
}

DECL_HOOKv(RegisterKill, const void* ped, int weapon, bool headshot, int player) {
    RegisterKill(ped, weapon, headshot, player);
    cineEnd = Now() + (headshot ? 1.6 : 0.8);
}

// selama counter aktif, damage ke player dibatalkan
DECL_HOOKv(DamageResponse, void* self, void* ped, void* response, bool speak) {
    if (ped == FindPlayerPed(-1) && Now() < counterEnd) return;
    DamageResponse(self, ped, response, speak);
}

DECL_HOOKv(HudDraw) {
    HudDraw();
    double now = Now();
    float dt = lastFrame > 0 ? (float)(now - lastFrame) : 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    lastFrame = now;

    stamina += 12.0f * dt;
    if (stamina > 100.0f) stamina = 100.0f;

    static bool slowed = false;
    bool cine = now < cineEnd, counter = now < counterEnd;
    if (cine || counter) {
        *timeScale = cine ? 0.25f : 0.5f;
        slowed = true;
    } else if (slowed) {
        *timeScale = 1.0f;
        slowed = false;
    }

    float w = (float)rs->w, h = (float)rs->h;
    if (cine) {
        Box(0, 0, w, h * 0.11f, { 0, 0, 0, 255 });
        Box(0, h * 0.89f, w, h, { 0, 0, 0, 255 });
    }

    CRect b = Button();
    CRGBA col = counter ? CRGBA{ 255, 255, 255, 220 }
              : stamina >= 30.0f ? CRGBA{ 200, 40, 40, 180 }
                                 : CRGBA{ 90, 90, 90, 150 };
    DrawRect(b, col);
    Box(b.left, b.bottom + 6, b.right, b.bottom + 16, { 0, 0, 0, 180 });
    Box(b.left, b.bottom + 6, b.left + (b.right - b.left) * stamina / 100.0f,
        b.bottom + 16, { 60, 220, 90, 230 });
}

DECL_HOOKv(TouchEvent, int type, int finger, int x, int y) {
    // 1 = lepas, 2 = tekan, 3 = geser
    if (type == 2) {
        CRect b = Button();
        if (x >= b.left && x <= b.right && y >= b.top && y <= b.bottom) {
            btnFinger = finger;
            if (stamina >= 30.0f && Now() >= counterEnd) {
                stamina -= 30.0f;
                counterEnd = Now() + 1.0;
            }
            return;
        }
    } else if (finger == btnFinger) {
        if (type == 1) btnFinger = -1;
        return;
    }
    TouchEvent(type, finger, x, y);
}

extern "C" void OnModLoad() {
    void* lib = aml->GetLibHandle("libGTASA.so");
    if (!lib) return;

    void* draw   = (void*)aml->GetSym(lib, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
    void* find   = (void*)aml->GetSym(lib, "_Z13FindPlayerPedi");
    void* scale  = (void*)aml->GetSym(lib, "_ZN6CTimer13ms_fTimeScaleE");
    void* screen = (void*)aml->GetSym(lib, "RsGlobal");
    void* kill   = (void*)aml->GetSym(lib, "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi");
    void* dmg    = (void*)aml->GetSym(lib, "_ZN26CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
    void* hud    = (void*)aml->GetSym(lib, "_ZN4CHud4DrawEv");
    void* touch  = (void*)aml->GetSym(lib, "_Z14AND_TouchEventiiii");

    FILE* f = fopen("/sdcard/Android/data/com.rockstargames.gtasa/files/cinekill.txt", "w");
    if (f) {
        fprintf(f, "draw=%d find=%d scale=%d screen=%d kill=%d dmg=%d hud=%d touch=%d\n",
                !!draw, !!find, !!scale, !!screen, !!kill, !!dmg, !!hud, !!touch);
        fclose(f);
    }

    if (!draw || !find || !scale || !screen || !kill || !dmg || !hud || !touch) return;

    DrawRect = (void (*)(const CRect&, const CRGBA&))draw;
    FindPlayerPed = (void* (*)(int))find;
    timeScale = (float*)scale;
    rs = (RsGlobalT*)screen;

    HOOK(RegisterKill, kill);
    HOOK(DamageResponse, dmg);
    HOOK(HudDraw, hud);
    HOOK(TouchEvent, touch);
}
