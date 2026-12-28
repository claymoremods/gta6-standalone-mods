// LetGo.asi: lets go of two things the game sometimes forgets to let go of (an add-on for the mod menu, without a page in it). Clare, 2026-12-23, of Rockstar's list: "i still want them to fix things if they can".
//   sweat: a script (the gym above all) pins how sweaty she is; until a script unpins it the game neither adds to it nor dries it. Pinned shows as an amount that stays exactly the same. After a minute of that it is unpinned, and the game dries her itself
//   the clock: four scripts change how fast time runs. If it still races (faster than 2500 ms a minute: the game itself uses 2500 for a while) after she has been on the move for two minutes, it is set back with the game's own function; if somebody sets it again each time, it is left alone
// Left alone: weather and clothes (one she chose and one that got stuck look the same), a stopped clock (the menu's Freeze Clock), the time itself.
// Why and where: stuck-looks\NOTES.md. Only script functions of the game are called; no game file and no game memory is written.
// Switches: LetGo.ini beside this file. What it did: mods\ViceHook.log. Bench: run.sh.
#define NOMINMAX
#include "kerosene_addon.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "main.h"
#include "natives.h"

namespace {

constexpr uint32_t kBuild = 1794606036;
constexpr int kNormal = 5000;            // ms for a minute of the game's clock (3CDEFE0 sets this one back)
constexpr int kRacing = 2500;            // below this it races; 2500 itself is the game's own doing (her log 2026-12-23: for exactly 60 s, then back by itself), slower hurts nobody
constexpr float kDry = 0.01f;            // less than this is no sweat worth a word
constexpr double kMoving = 3;            // m/s: she is up and about, not sitting through a time lapse
constexpr int kTries = 3;                // then it is left alone until it moves by itself

const KeroseneApiV1* g_api = nullptr;
double g_sweatAfter = 60, g_clockAfter = 120;

struct State {
    double time = 0, iniAt = 3;
    Entity me{};
    float sweat = -1;
    double still = 0, letAt = 0;
    int tries = 0, clockTries = 0, rate = kNormal;
    bool waiting = false, saidStart = false;
    double odd = 0, backAt = -999;
} s;

void logf(const char* fmt, ...) {
    if (!g_api) return;
    char line[300];
    va_list a;
    va_start(a, fmt);
    vsnprintf(line, sizeof line, fmt, a);
    va_end(a);
    g_api->log(g_api->context, KEROSENE_LOG_INFO, line);
}
bool yes(BOOL b) { return (uint32_t(b) & 0xFF) != 0; }
bool same(const Entity& a, const Entity& b) { return !memcmp(&a, &b, sizeof a); }

void sweat(const Entity& me, double dt) {
    const float now = PED::_0x3EBFABE9D5A7677E(me);
    if (!std::isfinite(now)) return;
    if (now != s.sweat) {                       // it moves: nothing holds it (or an exercise is raising it)
        if (s.waiting && now < s.sweat) logf("sweat: it was held; it dries now (%.3f after %.1f s)", now, s.time - s.letAt);
        s.sweat = now;
        s.still = 0;
        s.tries = 0;
        s.waiting = false;
        return;
    }
    if (now < kDry) { s.still = 0; return; }
    s.still += dt;
    if (g_sweatAfter <= 0 || s.still < g_sweatAfter || s.tries >= kTries) return;
    PED::SET_PED_SWEAT(me, -1.0f);              // less than nothing = "no script holds it any more"; the amount stays and dries from there
    ++s.tries;
    s.still = 0;
    s.waiting = true;
    s.letAt = s.time;
    logf("sweat: exactly %.3f for %.0f s, let go (%d of %d)", now, g_sweatAfter, s.tries, kTries);
}

void clock(const Entity& me, double dt) {
    const int rate = CLOCK::GET_MILLISECONDS_PER_GAME_MINUTE();
    if (rate != s.rate) {
        logf("clock: a game minute takes %d ms now (before %d, normal %d)", rate, s.rate, kNormal);
        s.rate = rate;
        s.odd = 0;
        if (rate == kNormal && s.time - s.backAt > 1) s.clockTries = 0;   // it ended by itself: a new one gets new tries
    }
    if (rate >= kRacing || rate <= 0) return;
    const float v = ENTITY::GET_ENTITY_SPEED(me);
    if (std::isfinite(v) && v > kMoving) s.odd += dt;
    if (g_clockAfter <= 0 || s.odd < g_clockAfter || s.clockTries >= kTries) return;
    CAM::_0xD20E6BAF34F4CF18();                 // (filed under CAM in our list, wrongly) the game's own "normal speed again"
    ++s.clockTries;
    s.backAt = s.time;
    s.odd = 0;
    logf("clock: still %d ms after %.0f s on the move, set back to normal (%d of %d)", rate, g_clockAfter, s.clockTries, kTries);
}

void readIni();
void KEROSENE_CALL onTick(void*, double dt) {
    dt = std::clamp(dt, 0.001, 0.1);            // a hitch is no waiting
    s.time += dt;
    if (s.time > s.iniAt) { s.iniAt = s.time + 3; readIni(); }
    const Entity me = PLAYER::PLAYER_PED_ID();
    if (!me.valid() || !yes(ENTITY::DOES_ENTITY_EXIST(me)) || yes(ENTITY::IS_ENTITY_DEAD(me))) { s.still = s.odd = 0; s.waiting = false; return; }
    if (!same(s.me, me)) { s.me = me; s.sweat = -1; s.still = 0; s.tries = 0; s.waiting = false; }   // somebody else: another skin
    sweat(me, dt);
    clock(me, dt);
    if (!s.saidStart && s.time > 60) { s.saidStart = true; logf("after a minute: sweat %.3f, a game minute takes %d ms", s.sweat, s.rate); }
}

void readIni() {
    char f[MAX_PATH] = "";
    HMODULE me = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&g_api), &me);
    GetModuleFileNameA(me, f, MAX_PATH);
    char* dot = strrchr(f, '.');
    if (!dot || dot - f > MAX_PATH - 5) return;
    strcpy(dot, ".ini");
    WIN32_FILE_ATTRIBUTE_DATA d{};              // no file: all zero
    GetFileAttributesExA(f, GetFileExInfoStandard, &d);
    static FILETIME last{1, 1};
    if (!CompareFileTime(&last, &d.ftLastWriteTime)) return;
    last = d.ftLastWriteTime;
    const int sw = int(GetPrivateProfileIntA("LetGo", "SweatAfter", 60, f)), cl = int(GetPrivateProfileIntA("LetGo", "ClockAfter", 120, f));
    g_sweatAfter = sw <= 0 ? 0 : std::clamp(sw, 10, 3600);
    g_clockAfter = cl <= 0 ? 0 : std::clamp(cl, 30, 3600);
    logf("switches: sweat let go after %.0f s, clock after %.0f s (0 = off)", g_sweatAfter, g_clockAfter);
}

}  // namespace

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 1;
    snprintf(out->id, sizeof out->id, "local.let-go");
    snprintf(out->name, sizeof out->name, "Let Go");
    snprintf(out->version, sizeof out->version, "0.2");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!KEROSENE_API_HAS(api, log)) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    s = State{};
    if (getGameVersion() != kBuild) { logf("not the game this was made for: nothing is done"); return KEROSENE_OK; }
    for (uint64_t id : {0xA69C82E0D84FBFA0ull, 0x3EBFABE9D5A7677Eull, 0x9AFE13AD1B3472EDull, 0xD20E6BAF34F4CF18ull, 0x5ACC207E04945AEFull})
        if (!nativeExists(id)) { logf("the game has no function %016llX: nothing is done", static_cast<unsigned long long>(id)); return KEROSENE_OK; }
    readIni();
    api->register_tick(api->context, onTick, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {
    s = State{};
    g_api = nullptr;
}
}
