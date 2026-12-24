#include <mod/amlmod.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

MYMOD(net.gw.cinekill, CineKill, 0.2, gw)

struct CRect { float left, top, right, bottom; };
struct CRGBA { uint8_t r, g, b, a; };
struct RsGlobalT { const char* name; int w, h; };

static void (*DrawRect)(const CRect&, const CRGBA&);
static float* timeScale;
static RsGlobalT* rs;
static double cineEnd = 0;
static bool active = false;

static double Now() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static void Log(const char* text, const char* mode) {
    FILE* f = fopen("/sdcard/Android/data/com.rockstargames.gtasa/files/cinekill.txt", mode);
    if (f) { fprintf(f, "%s\n", text); fclose(f); }
}

DECL_HOOKv(RegisterKill, const void* ped, int weapon, bool headshot, int player) {
    RegisterKill(ped, weapon, headshot, player);
    cineEnd = Now() + (headshot ? 2.0 : 1.2);
    Log("kill", "a");
}

DECL_HOOKv(HudDraw) {
    HudDraw();
    if (Now() < cineEnd) {
        *timeScale = 0.25f;
        active = true;
        if (DrawRect && rs) {
            float w = (float)rs->w, h = (float)rs->h;
            CRect top = { 0, 0, w, h * 0.12f };
            CRect bottom = { 0, h * 0.88f, w, h };
            CRGBA black = { 0, 0, 0, 255 };
            DrawRect(top, black);
            DrawRect(bottom, black);
        }
    } else if (active) {
        *timeScale = 1.0f;
        active = false;
    }
}

extern "C" void OnModLoad() {
    Log("loaded", "w");
    void* lib = aml->GetLibHandle("libGTASA.so");
    if (!lib) { Log("lib tidak ketemu", "a"); return; }

    DrawRect = (void (*)(const CRect&, const CRGBA&))
        aml->GetSym(lib, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
    rs = (RsGlobalT*)aml->GetSym(lib, "RsGlobal");
    timeScale = (float*)aml->GetSym(lib, "_ZN6CTimer13ms_fTimeScaleE");
    void* kill = (void*)aml->GetSym(lib, "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi");
    void* hud = (void*)aml->GetSym(lib, "_ZN4CHud4DrawEv");

    if (!timeScale || !kill || !hud) { Log("fungsi tidak ketemu", "a"); return; }
    HOOK(RegisterKill, kill);
    HOOK(HudDraw, hud);
    Log("hook terpasang", "a");
}
