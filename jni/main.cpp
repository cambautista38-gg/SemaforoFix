// (VERSION SOLO SEMAFOROS, faroles apagados) SemaforosFix 64 - (1) dibuja las luces roja/amarilla/verde de los semaforos de carros y (2) mejora la luz de los faroles
// de la calle: brillo mas grande + luz que llega al suelo. GTA SA Android 2.10 (arm64) con AML.
#include <mod/amlmod.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include <android/log.h>

#define TAG "SemaforosFix"
MYMOD(net.copamor.semaforosfix, SemaforosFix, 1.0, user)

// ---------------- Ajustes (cambialos y recompila) ----------------
static const float LIGHT_SIZE   = 2.0f;    // tamano del brillo (mas grande = numero mayor)
static const float LIGHT_FAR    = 90.0f;   // solo se dibujan semaforos a menos de esta distancia del jugador (metros)
// Faroles de la calle (de noche)
static const int   LAMPS_ENABLE        = 0;      // 1 = mejorar faroles, 0 = no tocar faroles
static const float LAMP_GLOW_SIZE      = 2.4f;   // brillo extra alrededor de la luz (mas grande = numero mayor)
static const int   LAMP_GLOW_ALPHA     = 110;    // fuerza del brillo extra (0..255)
static const float LAMP_LIGHT_RADIUS   = 13.0f;  // hasta donde llega la luz en el suelo (metros)
static const float LAMP_LIGHT_STRENGTH = 0.55f;  // que tan fuerte alumbra el suelo (0.3 suave, 0.8 fuerte)
static const float LAMP_MAX_DIST       = 70.0f;  // solo se mejoran los faroles a esta distancia del jugador
// -----------------------------------------------------------------

struct CVec3 { float x, y, z; };
struct Lamp { int cls; int r, g, b; float x, y, z; };          // cls: 0 verde, 1 amarillo, 2 rojo
struct ModelDef { const char* name; const Lamp* lamps; int n; int id; };

static const Lamp L_cj_traffic_light3[] = {
  {2,255,0,0,-0.26543f,-0.16578f,4.63760f},
  {1,255,142,0,-0.26543f,-0.16578f,4.38748f},
  {0,0,255,0,-0.26543f,-0.16578f,4.11343f},
};
static const Lamp L_cj_traffic_light4[] = {
  {2,255,0,0,-3.23850f,-0.05387f,5.62209f},
  {1,255,128,0,-3.23850f,-0.05387f,5.37197f},
  {0,0,255,0,-3.23850f,-0.05387f,5.09793f},
  {2,255,0,0,0.02552f,-0.16331f,3.00373f},
  {1,255,142,0,0.02552f,-0.16331f,2.75361f},
  {0,0,255,0,0.02552f,-0.16331f,2.47956f},
};
static const Lamp L_cj_traffic_light5[] = {
  {2,255,0,0,0.09092f,-0.25188f,2.98029f},
  {1,255,128,0,0.09092f,-0.25188f,2.73017f},
  {0,0,255,0,0.09092f,-0.25188f,2.45613f},
};
static const Lamp L_gay_traffic_light[] = {
  {2,255,0,0,-3.24006f,-0.18787f,5.62209f},
  {1,255,128,0,-3.24006f,-0.18787f,5.37197f},
  {0,0,255,0,-3.24006f,-0.18787f,5.09793f},
  {2,255,0,0,0.02396f,-0.24426f,3.00373f},
  {1,255,142,0,0.02396f,-0.24426f,2.75361f},
  {0,0,255,0,0.02396f,-0.24426f,2.47956f},
};
static const Lamp L_mtraffic1[] = {
  {2,255,0,0,-1.41561f,-0.43970f,2.58409f},
  {0,0,255,0,-7.29121f,0.45389f,2.58658f},
  {1,255,255,0,-1.00604f,-0.43060f,2.58409f},
  {1,255,255,0,-6.87646f,0.43388f,2.58658f},
  {0,0,255,0,-0.60269f,-0.45622f,2.59065f},
  {2,255,0,0,-6.47318f,0.42808f,2.58657f},
};
static const Lamp L_mtraffic2[] = {
  {2,255,0,0,1.10577f,-0.42346f,3.01380f},
  {1,255,128,0,1.12405f,-0.42362f,2.53931f},
  {0,0,255,0,1.15191f,-0.42386f,2.06151f},
  {2,255,0,0,-11.06183f,0.83595f,3.03880f},
  {1,255,128,0,-11.03915f,0.83575f,2.52023f},
  {0,0,255,0,-11.04311f,0.83578f,2.05581f},
};
static const Lamp L_mtraffic4[] = {
  {2,255,0,0,-0.05651f,0.28034f,0.53993f},
  {1,255,255,0,-0.03289f,0.29462f,0.02006f},
  {0,0,255,0,-0.06362f,0.28644f,-0.47418f},
};
static const Lamp L_trafficlight1[] = {
  {1,255,210,52,-3.01317f,0.78560f,2.82982f},
  {0,0,255,0,-3.03945f,0.78560f,2.48544f},
  {2,255,0,0,-3.04012f,-0.40237f,3.16317f},
  {1,255,210,52,-3.03861f,-0.40237f,2.82982f},
  {0,0,255,0,-3.03881f,-0.40237f,2.48544f},
  {2,255,0,0,-3.04018f,0.78560f,3.16317f},
};
static ModelDef MODELS[] = {
  {"cj_traffic_light3", L_cj_traffic_light3, (int)(sizeof(L_cj_traffic_light3)/sizeof(Lamp)), 0},
  {"cj_traffic_light4", L_cj_traffic_light4, (int)(sizeof(L_cj_traffic_light4)/sizeof(Lamp)), 0},
  {"cj_traffic_light5", L_cj_traffic_light5, (int)(sizeof(L_cj_traffic_light5)/sizeof(Lamp)), 0},
  {"gay_traffic_light", L_gay_traffic_light, (int)(sizeof(L_gay_traffic_light)/sizeof(Lamp)), 0},
  {"mtraffic1", L_mtraffic1, (int)(sizeof(L_mtraffic1)/sizeof(Lamp)), 0},
  {"mtraffic2", L_mtraffic2, (int)(sizeof(L_mtraffic2)/sizeof(Lamp)), 0},
  {"mtraffic4", L_mtraffic4, (int)(sizeof(L_mtraffic4)/sizeof(Lamp)), 0},
  {"trafficlight1", L_trafficlight1, (int)(sizeof(L_trafficlight1)/sizeof(Lamp)), 0},
};


struct LampModel { const char* name; float x, y, z; int r, g, b; int id; };
static LampModel LAMP_MODELS[] = {
  {"lamppost1",     -0.43525f, 0.04841f,  3.20200f, 249,145, 34, -2},
  {"lamppost2",      2.98354f, 0.01045f,  5.32081f, 255,168, 17, -2},
  {"lamppost2",     -2.98885f, 0.01045f,  5.32275f, 255,168, 17, -2},
  {"lamppost3",     -1.39513f, 0.22023f,  3.67026f, 255,148, 52, -2},
  {"mlamppost",     -1.40101f, 0.01039f,  4.10035f, 255,148, 52, -2},
  {"streetlamp1",   -0.02707f, 0.02482f,  2.74136f, 255,235,200, -2},
  {"streetlamp2",   -0.33411f, 0.02510f,  2.64761f, 255,235,200, -2},
  {"streetlamp2",    0.54370f, 0.02510f,  2.64761f, 255,235,200, -2},
  {"vegaslampost",   0.00745f, 1.54810f,  3.58964f, 225,185,149, -2},
  {"gay_lamppost",  -1.30091f, 0.17199f,  3.60125f, 254,117,134, -2},
};

typedef void  (*DisplayActualLight_t)(void*);
typedef int   (*IntFn_t)();
typedef int   (*FindType_t)(void*);
typedef void* (*GetModelInfo_t)(const char*, uint16_t*);
typedef void  (*RegisterCorona_t)(uint64_t, void*, uint8_t, uint8_t, uint8_t, uint8_t, const CVec3&, float, float,
                                  uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, float, bool, float, bool, float, bool, bool);

typedef void  (*AddLight_t)(uint8_t, CVec3, CVec3, float, float, float, float, uint8_t, bool, void*);
typedef CVec3 (*FindPlayerCoors_t)(int);
typedef void  (*ProcessLights_t)(void*);

static void* hGTASA = nullptr;
static AddLight_t AddLight = nullptr;
static FindPlayerCoors_t FindPlayerCoors = nullptr;
static ProcessLights_t ProcessLights_orig = nullptr;
static uint8_t* pHours = nullptr;
static uint8_t* pMinutes = nullptr;
static DisplayActualLight_t DisplayActualLight_orig = nullptr;
static IntFn_t       LightForCars1 = nullptr, LightForCars2 = nullptr;
static FindType_t    FindTrafficLightType = nullptr;
static GetModelInfo_t GetModelInfo = nullptr;
static RegisterCorona_t RegisterCorona = nullptr;
static bool idsReady = false;

static void* Sym(const char* n) { return (void*)aml->GetSym(hGTASA, n); }
static void Log(const char* fmt, ...)
{
    char buf[256]; va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
    __android_log_print(ANDROID_LOG_INFO, TAG, "%s", buf);
}

static void ResolveIds()
{
    idsReady = true;
    for (auto& m : MODELS) {
        uint16_t id = 0xFFFF;
        void* mi = GetModelInfo(m.name, &id);
        m.id = mi ? (int)id : -1;
        Log("modelo %s -> id %d", m.name, m.id);
    }
    for (auto& l : LAMP_MODELS) {
        uint16_t id = 0xFFFF;
        void* mi = GetModelInfo(l.name, &id);
        l.id = mi ? (int)id : -1;
    }
}

// Saca la posicion y los ejes de la entidad. Devuelve 12 floats: right, forward, up, pos
static void GetFrame(void* ent, float* o)
{
    uint8_t* mat = *(uint8_t**)((uint8_t*)ent + 0x18);
    if (mat) {
        float* m = (float*)mat;
        o[0]=m[0]; o[1]=m[1]; o[2]=m[2];
        o[3]=m[4]; o[4]=m[5]; o[5]=m[6];
        o[6]=m[8]; o[7]=m[9]; o[8]=m[10];
        o[9]=m[12]; o[10]=m[13]; o[11]=m[14];
    } else {
        float* p = (float*)((uint8_t*)ent + 0x8);
        float h = *(float*)((uint8_t*)ent + 0x14);
        float c = cosf(h), s = sinf(h);
        o[0]=c; o[1]=s; o[2]=0; o[3]=-s; o[4]=c; o[5]=0; o[6]=0; o[7]=0; o[8]=1;
        o[9]=p[0]; o[10]=p[1]; o[11]=p[2];
    }
}

// 0 = dia, 1 = noche completa; rampa entre 19-20 y 6-7
static float NightFactor()
{
    if (!pHours || !pMinutes) return 1.0f;
    float t = (float)*pHours + (float)*pMinutes / 60.0f;
    if (t >= 20.0f || t < 6.0f) return 1.0f;
    if (t >= 19.0f) return t - 19.0f;
    if (t >= 6.0f && t < 7.0f) return 7.0f - t;
    return 0.0f;
}

// Entidad: +0x8 posicion simple, +0x14 rumbo, +0x18 puntero a matriz (right +0x0, forward +0x10, up +0x20, pos +0x30), +0x32 id del modelo
static void DisplayActualLight_hook(void* ent)
{
    DisplayActualLight_orig(ent);          // el juego dibuja lo suyo
    if (!ent) return;
    if (!idsReady) ResolveIds();

    int16_t mid = *(int16_t*)((uint8_t*)ent + 0x32);
    static int nCalls = 0;
    if (nCalls < 12) { nCalls++; Log("DisplayActualLight llamado, modelo id=%d", (int)mid); }
    const ModelDef* md = nullptr;
    for (auto& m : MODELS) if (m.id == (int)mid) { md = &m; break; }
    if (!md) return;

    // No gastar "espacios" de brillos con semaforos lejanos (si no, se apagan las luces del 2dfx desde el Hidra)
    {
        float fr[12]; GetFrame(ent, fr);
        if (FindPlayerCoors) {
            CVec3 pl = FindPlayerCoors(-1);
            float dx = pl.x - fr[9], dy = pl.y - fr[10], dz = pl.z - fr[11];
            if (dx * dx + dy * dy + dz * dz > LIGHT_FAR * LIGHT_FAR) return;
        }
    }

    // Estado actual (0 verde, 1 amarillo, 2 rojo) segun la orientacion del semaforo
    int type  = FindTrafficLightType(ent);
    int state = (type == 1) ? LightForCars1() : LightForCars2();
    static int nDraw = 0;
    if (nDraw < 12) { nDraw++; Log("semaforo %s tipo=%d estado=%d", md->name, type, state); }
    if (state < 0 || state > 2) return;

    float f[12]; GetFrame(ent, f);
    float rx=f[0], ry=f[1], rz=f[2], fx=f[3], fy=f[4], fz=f[5], ux=f[6], uy=f[7], uz=f[8], px=f[9], py=f[10], pz=f[11];

    for (int i = 0; i < md->n; i++) {
        const Lamp& L = md->lamps[i];
        if (L.cls != state) continue;
        CVec3 pos = { px + rx * L.x + fx * L.y + ux * L.z,
                      py + ry * L.x + fy * L.y + uy * L.z,
                      pz + rz * L.x + fz * L.y + uz * L.z };
        uint64_t id = (uint64_t)(uintptr_t)ent + 0x5000 + (uint64_t)i * 3;
        RegisterCorona(id, nullptr, (uint8_t)L.r, (uint8_t)L.g, (uint8_t)L.b, 255, pos,
                       LIGHT_SIZE, LIGHT_FAR, 0, 0, 1, 0, 0, 0.0f, false, 1.5f, false, 15.0f, false, false);
    }
}


static void ProcessLights_hook(void* ent)
{
    ProcessLights_orig(ent);
    if (!LAMPS_ENABLE || !ent) return;
    if (!idsReady) ResolveIds();
    int16_t mid = *(int16_t*)((uint8_t*)ent + 0x32);
    bool isLamp = false;
    for (auto& l : LAMP_MODELS) if (l.id == (int)mid) { isLamp = true; break; }
    if (!isLamp) return;

    float night = NightFactor();
    if (night <= 0.01f) return;

    float f[12]; GetFrame(ent, f);
    if (FindPlayerCoors) {
        CVec3 pl = FindPlayerCoors(-1);
        float dx = pl.x - f[9], dy = pl.y - f[10];
        if (dx * dx + dy * dy > LAMP_MAX_DIST * LAMP_MAX_DIST) return;
    }
    int k = 0;
    for (auto& l : LAMP_MODELS) {
        if (l.id != (int)mid) continue;
        CVec3 pos = { f[9]  + f[0] * l.x + f[3] * l.y + f[6] * l.z,
                      f[10] + f[1] * l.x + f[4] * l.y + f[7] * l.z,
                      f[11] + f[2] * l.x + f[5] * l.y + f[8] * l.z };
        // brillo mas grande (suave)
        uint64_t id = (uint64_t)(uintptr_t)ent + 0x6000 + (uint64_t)k * 3;
        RegisterCorona(id, nullptr, (uint8_t)l.r, (uint8_t)l.g, (uint8_t)l.b, (uint8_t)(LAMP_GLOW_ALPHA * night), pos,
                       LAMP_GLOW_SIZE, LIGHT_FAR, 0, 0, 1, 0, 0, 0.0f, false, 1.5f, false, 15.0f, false, false);
        // luz real que cae al suelo y sobre los carros
        if (AddLight) {
            CVec3 dir = {0.f, 0.f, 0.f};
            float s = LAMP_LIGHT_STRENGTH * night / 255.0f;
            AddLight(0, pos, dir, LAMP_LIGHT_RADIUS, l.r * s, l.g * s, l.b * s, 0, false, nullptr);
        }
        k++;
    }
}

extern "C" void OnModLoad()
{
    hGTASA = aml->GetLibHandle("libGTASA.so");
    if (!hGTASA) { Log("libGTASA no encontrada"); return; }
    void* sDisp   = Sym("_ZN14CTrafficLights18DisplayActualLightEP7CEntity");
    LightForCars1 = (IntFn_t)Sym("_ZN14CTrafficLights13LightForCars1Ev");
    LightForCars2 = (IntFn_t)Sym("_ZN14CTrafficLights13LightForCars2Ev");
    FindTrafficLightType = (FindType_t)Sym("_ZN14CTrafficLights20FindTrafficLightTypeEP7CEntity");
    GetModelInfo  = (GetModelInfo_t)Sym("_ZN10CModelInfo18GetModelInfoUInt16EPKcPt");
    RegisterCorona = (RegisterCorona_t)Sym("_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb");
    AddLight        = (AddLight_t)Sym("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
    FindPlayerCoors = (FindPlayerCoors_t)Sym("_Z15FindPlayerCoorsi");
    pHours   = (uint8_t*)Sym("_ZN6CClock18ms_nGameClockHoursE");
    pMinutes = (uint8_t*)Sym("_ZN6CClock20ms_nGameClockMinutesE");
    void* sPL = Sym("_ZN7CEntity22ProcessLightsForEntityEv");
    Log("syms: disp=%p l1=%p l2=%p type=%p mi=%p corona=%p", sDisp, (void*)LightForCars1, (void*)LightForCars2,
        (void*)FindTrafficLightType, (void*)GetModelInfo, (void*)RegisterCorona);
    if (!sDisp || !LightForCars1 || !LightForCars2 || !FindTrafficLightType || !GetModelInfo || !RegisterCorona) {
        Log("faltan simbolos, no se activa"); return;
    }
    aml->Hook(sDisp, (void*)DisplayActualLight_hook, (void**)&DisplayActualLight_orig);
    if (LAMPS_ENABLE && sPL) aml->Hook(sPL, (void*)ProcessLights_hook, (void**)&ProcessLights_orig);
    Log("lamps: addlight=%p pl=%p hours=%p", (void*)AddLight, sPL, (void*)pHours);
    Log("SemaforosFix cargado");
}
