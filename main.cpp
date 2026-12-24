#include <mod/amlmod.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

MYMOD(net.gw.cinekill, CineKill, 0.3, gw)

struct CVector { float x, y, z; };
struct CRect { float left, top, right, bottom; };
struct CRGBA { uint8_t r, g, b, a; };
struct RsGlobalT { const char* name; int w, h; };

static void (*DrawRect)(const CRect&, const CRGBA&);
static void* (*FindPlayerPed)(int);
static void (*SetFixedCam)(void*, const CVector&, const CVector&);
static void (*TakeControl)(void*, const CVector&, short, int);
static void (*RestoreCam)(void*);
static void* camera;
static float* timeScale;
static RsGlobalT* rs;

static double cineStart = 0, cineEnd = 0;
static float baseAngle = 0;
static CVector victim;
static bool active = false, camTaken = false;

static double Now() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static void Log(const char* text, const char* mode) {
    FILE* f = fopen("/sdcard/Android/data/com.rockstargames.gtasa/files/cinekill.txt", mode);
    if (f) { fprintf(f, "%s\n", text); fclose(f); }
}

// posisi entity (layout GTA SA 32-bit)
static CVector Position(const void* e) {
    const uint8_t* base = (const uint8_t*)e;
    const uint8_t* matrix = *(const uint8_t* const*)(base + 0x14);
    return matrix ? *(const CVector*)(matrix + 0x30) : *(const CVector*)(base + 0x04);
}

DECL_HOOKv(RegisterKill, const void* ped, int weapon, bool headshot, int player) {
    RegisterKill(ped, weapon, headshot, player);
    void* me = FindPlayerPed(-1);
    if (!ped || !me) return;

    victim = Position(ped);
    CVector p = Position(me);
    // kamera di sisi korban yang menghadap player, biar jarang tembus tembok
    baseAngle = atan2f(p.y - victim.y, p.x - victim.x) + 0.6f;
    cineStart = Now();
    cineEnd = cineStart + (headshot ? 2.2 : 1.5);
}

DECL_HOOKv(HudDraw) {
    HudDraw();
    double now = Now();

    if (now < cineEnd) {
        *timeScale = 0.25f;
        active = true;

        float t = (float)(now - cineStart);
        float angle = baseAngle + t * 0.5f;   // muter pelan
        float dist = 3.8f - t * 0.6f;         // zoom masuk
        CVector source = { victim.x + cosf(angle) * dist,
                           victim.y + sinf(angle) * dist,
                           victim.z + 0.8f };
        CVector upOffset = { 0, 0, 0 };
        SetFixedCam(camera, source, upOffset);
        TakeControl(camera, victim, 2, 1);    // 2 = jump cut
        camTaken = true;

        float w = (float)rs->w, h = (float)rs->h;
        CRect top = { 0, 0, w, h * 0.12f };
        CRect bottom = { 0, h * 0.88f, w, h };
        CRGBA black = { 0, 0, 0, 255 };
        DrawRect(top, black);
        DrawRect(bottom, black);
        return;
    }

    if (camTaken) { RestoreCam(camera); camTaken = false; }
    if (active) { *timeScale = 1.0f; active = false; }
}

extern "C" void OnModLoad() {
    Log("loaded 0.3", "w");
    void* lib = aml->GetLibHandle("libGTASA.so");
    if (!lib) { Log("lib tidak ketemu", "a"); return; }

    DrawRect = (void (*)(const CRect&, const CRGBA&))
        aml->GetSym(lib, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
    FindPlayerPed = (void* (*)(int))aml->GetSym(lib, "_Z13FindPlayerPedi");
    SetFixedCam = (void (*)(void*, const CVector&, const CVector&))
        aml->GetSym(lib, "_ZN7CCamera26SetCamPositionForFixedModeERK7CVectorS2_");
    TakeControl = (void (*)(void*, const CVector&, short, int))
        aml->GetSym(lib, "_ZN7CCamera19TakeControlNoEntityERK7CVectorsi");
    RestoreCam = (void (*)(void*))aml->GetSym(lib, "_ZN7CCamera18RestoreWithJumpCutEv");
    camera = (void*)aml->GetSym(lib, "TheCamera");
    rs = (RsGlobalT*)aml->GetSym(lib, "RsGlobal");
    timeScale = (float*)aml->GetSym(lib, "_ZN6CTimer13ms_fTimeScaleE");
    void* kill = (void*)aml->GetSym(lib, "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi");
    void* hud = (void*)aml->GetSym(lib, "_ZN4CHud4DrawEv");

    if (!DrawRect || !FindPlayerPed || !SetFixedCam || !TakeControl || !RestoreCam ||
        !camera || !rs || !timeScale || !kill || !hud) {
        Log("fungsi tidak ketemu", "a");
        return;
    }
    HOOK(RegisterKill, kill);
    HOOK(HudDraw, hud);
    Log("hook terpasang", "a");
}
