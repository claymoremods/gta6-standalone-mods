// CameraBack.asi: first person that stays on after the phone (it runs through the mod menu, but has no page there). Clare, 2026-12-23, of Rockstar's list: "i still want them to fix things if they can".
//   found in the game's code (camera\NOTES.md): the game borrows first person for the phone's camera and the like and remembers the view before. It gives that view back in one single frame.
//   A camera button in that frame, and it is never given back; the view button while it is borrowed, or first person being forbidden for one frame, and it remembers "first person" as the view before
//   cured: the memory is put right while first person is borrowed; if it stays all the same, third person is asked for through the game's own switch, once
//   left alone: first person she chose herself, the mod menu's and Vodka's own first person, cutscenes and script cameras, a dark screen, every camera of our ships
// Writes three small fields of the game's view memory, nothing else: no code, no file, no network. No page and nothing on the screen; the switch is in CameraBack.ini, what it did in mods\ViceHook.log. Bench: run.sh.
#define NOMINMAX
#include "kerosene_addon.h"

#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "main.h"
#include "natives.h"

namespace {

constexpr uint32_t kBuild = 1794606036u;
constexpr uint64_t kTableN = 0xAB83CB8, kTableAt = 0xAB83CC0, kTableMark = 0x6159634, kVtable = 0x65B7D70;  // where the game keeps its one view memory
constexpr uint32_t kKey = 0x2B95EA5E;
constexpr double kStays = .3;                                  // s first person may outlive the borrowing: the hand-back takes one or two frames
constexpr double kAsks = 1;                                    // s our wish for third person stands at the most
struct Sig { uint64_t rva; uint8_t n, b[16]; };
constexpr Sig kSigs[] = {                                      // the code this was read from; anything else: hands off
    {0xAA00F0, 14, {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xCE, 0x8B, 0x89, 0xA4, 0x00}},
    {0x5711080, 11, {0x8B, 0x81, 0x98, 0x00, 0x00, 0x00, 0x39, 0xD0, 0x75, 0x01, 0xC3}},
    {0x4224860, 6, {0x8B, 0x91, 0x9C, 0x00, 0x00, 0x00}},
    {0x41F8DC0, 13, {0x89, 0x91, 0xA8, 0x00, 0x00, 0x00, 0xC6, 0x81, 0xEC, 0x00, 0x00, 0x00, 0x01}},
};

struct View { int32_t now, before, once, wish; uint8_t forbidden, later, switching, switched, forbidden2, button, lasting, task; };
const KeroseneApiV1* g_api = nullptr;
bool g_on = true;
struct State {
    double time = 0, asked = 0, stays = 0, wishTill = 0;
    uint8_t* at = nullptr;                                     // the view memory
    bool known = false, borrowed = false, ours = false, said = false, failed = false;
    int32_t own = 0;                                           // her view before the borrowing
    int mended = 0, back = 0, logged = 0;
} s;

void logf(const char* fmt, ...) {
    if (!g_api || s.logged > 60) return;
    ++s.logged;
    char line[300];
    va_list a;
    va_start(a, fmt);
    vsnprintf(line, sizeof line, fmt, a);
    va_end(a);
    g_api->log(g_api->context, KEROSENE_LOG_INFO, line);
}
bool yes(BOOL b) { return (uint32_t(b) & 0xFF) != 0; }

// The only places that touch the game's memory. A fault ends it for this session.
bool knownCode(const uint8_t* g) {
    __try {
        for (const Sig& k : kSigs) if (memcmp(g + k.rva, k.b, k.n)) return false;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
uint8_t* find(const uint8_t* g) {                              // as the game's own 510C780 looks it up, but it gives up when it is not there
    __try {
        const uint32_t n = *reinterpret_cast<const uint32_t*>(g + kTableN);
        uint8_t* t = *reinterpret_cast<uint8_t* const*>(g + kTableAt);
        const uint8_t mark = g[kTableMark];
        if (!t || !n || n & (n - 1) || n > 1u << 20) return nullptr;
        for (uint32_t k = 0, i = 0x572BD4 & (n - 1); k < n && k < 4096; ++k, i = (i + 1) & (n - 1)) {
            uint8_t* group = t + uint64_t(i) * 0x110;
            for (int j = 0; j < 16; ++j) {
                if (group[j] != mark || *reinterpret_cast<uint32_t*>(group + 0x10 + j * 16) != kKey) continue;
                uint8_t* v = *reinterpret_cast<uint8_t**>(group + 0x18 + j * 16);
                return v && *reinterpret_cast<const uint8_t**>(v) == g + kVtable ? v : nullptr;
            }
        }
        return nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
bool look(const uint8_t* v, View& o) {
    __try {
        const auto d = [&](int k) { return *reinterpret_cast<const volatile int32_t*>(v + k); };
        o = {d(0x98), d(0x9C), d(0xA4), d(0xA8), v[0xD3], v[0xD4], v[0xD6], v[0xD7], v[0xDE], v[0xDF], v[0xEC], v[0xED]};
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool put(uint8_t* v, int k, int32_t is, int32_t to) {          // only if it still says what we saw
    __try { return InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(v + k), to, is) == is; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void notLater(uint8_t* v) { __try { v[0xD4] = 0; } __except (EXCEPTION_EXECUTE_HANDLER) {} }

void letGo() {                                                 // our wish never outlives us
    if (s.ours && s.at) put(s.at, 0xA8, 0, -1);
    s.ours = false;
}
void forget() { letGo(); s.known = s.borrowed = false; s.stays = 0; }
bool switchedOn() {                                            // CameraBack.ini beside the add-on; without it: on
    HMODULE me = nullptr;
    wchar_t path[MAX_PATH] = {};
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&switchedOn), &me);
    const DWORD n = GetModuleFileNameW(me, path, MAX_PATH);
    if (n < 4 || n >= MAX_PATH) return true;
    wcscpy(path + n - 3, L"ini");
    return GetPrivateProfileIntW(L"CameraBack", L"on", 1, path) != 0;
}

void KEROSENE_CALL onTick(void*, double real) {
    real = std::clamp(real, 0.001, 0.25);
    s.time += real;
    if (s.failed) return;
    if (s.time - s.asked >= 5) {                               // the switch can be turned while playing
        s.asked = s.time;
        const bool on = switchedOn();
        if (on != g_on) { g_on = on; logf(on ? "switched on in CameraBack.ini" : "switched off in CameraBack.ini"); }
    }
    if (!g_on) { forget(); return; }
    const uint8_t* g = static_cast<const uint8_t*>(getGameBase());
    uint8_t* at = g ? find(g) : nullptr;
    if (at != s.at) { s.at = nullptr; forget(); s.at = at; }   // a new one: what we knew was of the old one
    if (!at) return;
    View v;
    if (!look(at, v)) { s.failed = true; logf("the view memory cannot be read: nothing more is done"); return; }
    if (!s.said && s.time > 10) { s.said = true; logf("watching: view %d, before %d, wish %d", v.now, v.before, v.wish); }

    if (s.ours) {                                              // third person was asked for
        if (v.wish != 0) { s.ours = false; s.borrowed = false; return; }   // somebody else asks for something now
        if (v.now != 2 || s.time >= s.wishTill) {
            const bool ok = v.now != 2;
            letGo();
            s.borrowed = false;
            s.own = ok ? 0 : 2;                                // it stays: then somebody wants it so
            s.back += ok;
            logf(ok ? "first person had stayed on after the game borrowed it: third person again" : "first person stays although third person was asked for: left alone");
        }
        return;
    }
    if (v.wish == 2 && !v.lasting) { s.borrowed = false; s.known = true; s.own = 2; return; }   // the mod menu's own First Person
    const bool lends = v.wish == 2 || v.task || (v.wish == -1 && v.switched);   // the last: borrowed for this one frame
    if (s.borrowed && v.later) notLater(at);                    // "first person again as soon as it is allowed": the game only notes that once the hand-back was missed
    if (lends) {
        if (!s.borrowed && s.known && s.own == 0) { s.borrowed = true; s.stays = 0; }
        if (s.borrowed && v.before == 2 && put(at, 0x9C, 2, 0) && ++s.mended <= 20) logf("while first person was borrowed the game took it for her own view: put right");
        s.stays = 0;
        return;
    }
    if (!s.borrowed) { s.known = v.wish == -1; s.own = v.now; return; }
    if (v.now != 2) {                                          // given back, as it should be
        s.borrowed = false;
        s.own = v.now;
        return;
    }
    if (v.wish != -1 || v.switching || v.forbidden || v.forbidden2 || !yes(CAM::IS_SCREEN_FADED_IN()) || !yes(CAM::IS_GAMEPLAY_CAM_RENDERING())) return;
    s.stays += real;
    if (s.stays < kStays) return;
    if (put(at, 0xA8, -1, 0)) { s.ours = true; s.wishTill = s.time + kAsks; }
}

}  // namespace

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 1;
    snprintf(out->id, sizeof out->id, "local.camera-back");
    snprintf(out->name, sizeof out->name, "Camera Back");
    snprintf(out->version, sizeof out->version, "0.1");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!KEROSENE_API_HAS(api, register_tick)) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    s = State{};
    g_on = switchedOn();
    if (!g_on) logf("switched off in CameraBack.ini");
    const uint8_t* g = static_cast<const uint8_t*>(getGameBase());
    if (getGameVersion() != kBuild || !g || !knownCode(g)) { logf("another build of the game, or its camera code was changed: nothing is done"); return KEROSENE_OK; }
    api->register_tick(api->context, onTick, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {
    letGo();
    s = State{};
    g_api = nullptr;
}
}
