// WayOut.asi: a way out when the game keeps her stuck (an add-on for the mod menu, without a page in it). Clare, 2026-12-23, of Rockstar's list: "i still want them to fix things if they can".
//   a black screen: scripts book it under their own name (script + name) and it stays until the last booking is given back. If it has been black for 40 s with nothing going on that explains it, the bookings are cleared
//   stuck anywhere else (a store, a garage, a lift, thrown across the map): hold L3 + R3, or F5, for 3 s. She goes back to the last good place under the open sky, with what she sits in; within a minute of a sudden jump: to where she was before it
//   a jump across the map is only written down, never undone by itself: from here a fault and a teleport somebody wanted look the same
// Ours, not Rockstar's cure: that one is not known. No game file is changed, no game memory written; two functions of the game are called (its own "clear these bookings"), only on 1.0.2.1 and only if their first bytes are right.
// Switches: WayOut.ini beside this file. What it did: mods\ViceHook.log. Bench: run.sh.
#define NOMINMAX
#include "kerosene_addon.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

#include "main.h"
#include "natives.h"

namespace {

constexpr uint32_t kBuild = 1794606036;
constexpr uintptr_t kMgr = 0xA9EC928, kLoading = 0x98F84AA, kLock = 0xAAD44E0, kClear = 0x2B1D110, kTell = 0x2AFD0E0, kEnter = 0x4B40, kLeave = 0x4D9DAB0;
constexpr uint32_t kDark = 3, kGameItself = 0x28DC4BEA;   // the bookings' kind for a black screen; the name the game books under while it loads
struct Sig { uintptr_t at; uint8_t b[12]; };
constexpr Sig kSigs[] = {{kClear, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48}}, {kTell, {0x56, 0x48, 0x83, 0xEC, 0x40, 0x4C, 0x89, 0xCE, 0x49, 0x89, 0xC9, 0x48}},
                         {kEnter, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28}}, {kLeave, {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A, 0x49, 0xB8, 0x00, 0x00}}};

constexpr double kGoodFor = 2, kApart = 3;                   // a good place: s she was all right there, m between two of them
constexpr double kJump = 100, kPace = 400;                   // m, m/s: farther in one picture than anything of hers can move (her ships: 150 m/s)
constexpr double kRemember = 60, kAgain = 30;                // s after a jump in which the way out leads back before it; s in which a second hold goes farther back
constexpr double kBackM[] = {5, 40, 150};
constexpr size_t kPlaces = 400;

const KeroseneApiV1* g_api = nullptr;
double g_blackAfter = 40, g_hold = 3;
int g_key = VK_F5;
uintptr_t g_game = 0;
bool g_code = false;

struct Place { Vector3 p; float h; double t; };
struct State {
    double time = 0;
    Entity me{};
    bool has = false, held = false, done = false, saidBlack = false, saidHands = false, saidPlaces = false;
    Vector3 at{};
    double good = 0, black = 0, blackAll = 0, hold = 0, jumpAt = -999, askedAt = -999, liftAt = -999, iniAt = 3;
    int lifts = 0, level = 0, jumps = 0;
    std::vector<Place> places;
    struct { bool on = false, seen = false, rides = false; double t = 0; Vector3 from{}; Place to{}; } go;
} s;

void logf(const char* fmt, ...) {
    if (!g_api) return;
    char line[400];
    va_list a;
    va_start(a, fmt);
    vsnprintf(line, sizeof line, fmt, a);
    va_end(a);
    g_api->log(g_api->context, KEROSENE_LOG_INFO, line);
}
bool yes(BOOL b) { return (uint32_t(b) & 0xFF) != 0; }
bool same(const Entity& a, const Entity& b) { return !memcmp(&a, &b, sizeof a); }
double flat(const Vector3& a, const Vector3& b) { return std::hypot(double(a.x) - b.x, double(a.y) - b.y); }
bool sound(const Vector3& p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); }

bool peek(uintptr_t at, void* out, size_t n) {
    __try { memcpy(out, reinterpret_cast<const void*>(at), n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template <class R, class... A> R game(uintptr_t rva, A... a) {
#ifdef BENCH
    static const auto fn = reinterpret_cast<uintptr_t (*)(uintptr_t)>(GetProcAddress(GetModuleHandleA("ViceHook.dll"), "gameFn"));
    return reinterpret_cast<R (*)(A...)>(fn(rva))(a...);
#else
    return reinterpret_cast<R (*)(A...)>(g_game + rva)(a...);
#endif
}
bool rightGame() {
    g_game = reinterpret_cast<uintptr_t>(getGameBase());
    if (!g_game || getGameVersion() != kBuild) return false;
    uint8_t b[12];
    for (const Sig& k : kSigs) if (!peek(g_game + k.at, b, sizeof b) || memcmp(b, k.b, sizeof b)) { logf("the code at %llX is not as expected", static_cast<unsigned long long>(k.at)); return false; }
    return true;
}

// ---- the black screen ----
struct Book { uint32_t script, name; };
struct Books { bool known = false, loading = true, gameItself = false; int n = 0, kinds[7] = {}; Book first[8] = {}; int listed = 0; };
Books books() {   // who has it booked. Kind k lies at manager + 16 k: groups (u32), how many (u32), the groups: 16 marks (0x80 = empty), then 16 x {script, name, 16 bytes more}
    Books r;
    uint8_t loading = 1;
    uintptr_t m = 0, list = 0;
    uint32_t groups = 0;
    if (!g_code || !peek(g_game + kLoading, &loading, 1) || !peek(g_game + kMgr, &m, 8) || !m) return r;
    r.loading = loading != 0;
    for (int k = 0; k < 7; ++k) if (!peek(m + 16 * k + 4, &r.kinds[k], 4)) return r;
    r.n = r.kinds[kDark];
    if (!peek(m + 16 * kDark, &groups, 4) || !peek(m + 16 * kDark + 8, &list, 8) || r.n < 0 || r.n > 4096 || groups > 256) return r;
    for (uint32_t g = 0; g < groups && r.n; ++g) {
        uint8_t mark[16];
        if (!peek(list + 0x190 * g, mark, 16)) return r;
        for (int i = 0; i < 16; ++i) {
            Book b;
            if (mark[i] & 0x80) continue;
            if (!peek(list + 0x190 * g + 0x10 + 0x18 * i, &b, 8)) return r;
            if (b.name == kGameItself && !b.script) r.gameItself = true;
            if (r.listed < 8) r.first[r.listed++] = b;
        }
    }
    r.known = true;
    return r;
}
void tellBooks(const char* when, const Books& b) {
    char t[240] = "";
    for (int i = 0; i < b.listed; ++i) snprintf(t + strlen(t), sizeof t - strlen(t), " %08X/%08X", b.first[i].script, b.first[i].name);
    logf("%s: black for %.0f s, booked %d times%s%s%s", when, s.blackAll, b.n, b.listed ? " by (script/name)" : "", t, b.loading ? ", the game is loading" : "");
}
bool lift() {   // the game's own "clear all bookings of this kind"; it brings the picture back itself
    const Books b = books();
    uintptr_t m = 0;
    if (!b.known || b.loading || !peek(g_game + kMgr, &m, 8) || !m) return false;
    const uintptr_t lock = g_game + kLock;
    game<void>(kEnter, lock);   // as every script function of the game does it
    if (b.n) game<void>(kClear, m, kDark);
    else {                      // black and nobody has booked it: the "last one is gone" that got lost
        alignas(16) uint64_t none[2] = {};
        game<void>(kTell, m, kDark, uint32_t(0), static_cast<void*>(none));
    }
    game<void>(kLeave, lock);
    ++s.lifts;
    s.liftAt = s.time;
    return true;
}

// ---- the way out ----
bool below(const Vector3& p, double z, double* found) {   // the highest solid thing below z
    alignas(16) float hit[4] = {}, normal[4] = {};
    if (!yes(MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(Vector3{p.x, p.y, float(z), 0.f}, reinterpret_cast<Any>(hit), reinterpret_cast<Any>(normal))) || !std::isfinite(hit[0])) return false;
    *found = hit[0];
    return true;
}
bool wants() {
    struct Pad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; } p{};
    static const auto pad = reinterpret_cast<BOOL (*)(Pad*)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "getPadState"));
    if (pad && pad(&p) && (p.buttons & 0xC0) == 0xC0) return true;   // both sticks pressed in
#ifndef BENCH
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid == GetCurrentProcessId() && g_key > 0 && (GetAsyncKeyState(g_key) & 0x8000)) return true;
#endif
    return false;
}
const Place* choose(const Vector3& p) {
    if (s.time - s.askedAt < kAgain) s.level = std::min(s.level + 1, 2); else s.level = 0;
    const bool back = s.time - s.jumpAt < kRemember;
    for (int step = s.level; step >= 0; --step)    // nothing that far back: then nearer
        for (size_t i = s.places.size(); i-- > 0;) {
            const Place& c = s.places[i];
            if (back && c.t > s.jumpAt) continue;
            if (std::hypot(flat(c.p, p), double(c.p.z) - p.z) >= kBackM[step]) return &c;
        }
    return nullptr;
}
void ask(const Entity& me, const Entity& ride, bool rides, bool dark, bool teleports) {
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    const Books b = books();
    logf("you asked for the way out at %.1f %.1f %.1f: inside %d, black %d, in a vehicle %d, good places known %d, bookings %d %d %d %d %d %d %d", p.x, p.y, p.z, INTERIOR::GET_INTERIOR_FROM_ENTITY(me), int(dark), int(rides), int(s.places.size()),
         b.kinds[0], b.kinds[1], b.kinds[2], b.kinds[3], b.kinds[4], b.kinds[5], b.kinds[6]);
    if (yes(DLC::GET_IS_LOADING_SCREEN_ACTIVE()) || (b.known && b.loading)) { logf("the game is loading: nothing is done"); return; }
    if (dark) { tellBooks("now", b); logf(lift() ? "the bookings are cleared" : "the black screen could not be lifted"); }
    if (teleports) { logf("the game is already taking you somewhere (it gives up after 20 s by itself): not disturbed"); return; }
    if (!sound(p)) return;
    const Place* c = choose(p);
    s.askedAt = s.time;
    if (rides) ENTITY::FREEZE_ENTITY_POSITION(ride, FALSE);
    else TASK::CLEAR_PED_TASKS_IMMEDIATELY(me, FALSE, FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(me, FALSE);
    if (!c) { logf("no good place known yet: only let go of you"); return; }
    s.go = {true, false, rides, s.time, p, *c};
    PLAYER::START_PLAYER_TELEPORT(PLAYER::GET_PLAYER_INDEX(), c->p, c->h, rides ? TRUE : FALSE, TRUE, TRUE, FALSE, FALSE, TRUE);   // as the game's own scripts call it; it waits for the ground
    const Place to = *c;
    s.places.erase(s.places.begin() + (c - s.places.data()) + 1, s.places.end());   // where she was stuck, and the way there: never led back to
    s.good = 0;
    logf("back to %.1f %.1f %.1f, %.0f m from here, where you were %.0f s ago", to.p.x, to.p.y, to.p.z, flat(to.p, p), s.time - to.t);
}
void follow(const Entity& me, const Entity& ride, bool rides, bool teleports) {
    auto& g = s.go;
    const double t = s.time - g.t;
    if (teleports) {
        g.seen = true;
        if (t > 25) { PLAYER::STOP_PLAYER_TELEPORT(); logf("not there after 25 s: stopped"); g.on = false; }
        return;
    }
    if (flat(ENTITY::GET_ENTITY_COORDS(me, FALSE), g.to.p) < (g.seen ? 15 : 3)) { logf("there, after %.1f s", t); g.on = false; }
    else if (g.seen || t > 1) {   // the game may refuse a teleport and says nothing
        g.on = false;
        if (flat(g.from, g.to.p) > 150) { logf("the game did not take you there, and it is too far to be put there without its ground"); return; }
        ENTITY::SET_ENTITY_COORDS(g.rides && rides ? ride : me, g.to.p, FALSE, FALSE, FALSE, FALSE, -1.0f);
        logf("the game did not take you there: put there directly");
    }
    if (!g.on) s.has = false, s.good = 0;
}

void readIni();
void KEROSENE_CALL onTick(void*, double dt) {
    const double real = std::clamp(dt, 0.001, 2.0);
    dt = std::clamp(dt, 0.001, 0.1);            // a hitch or a pause does not count as waiting
    s.time += dt;
    if (s.time > s.iniAt) { s.iniAt = s.time + 3; readIni(); }   // the switches may be changed while playing
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!me.valid() || !yes(ENTITY::DOES_ENTITY_EXIST(me)) || yes(ENTITY::IS_ENTITY_DEAD(me)) || yes(STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())) {
        s.has = s.held = s.go.on = false;
        s.good = s.black = s.blackAll = s.hold = 0;
        s.lifts = 0;
        s.saidBlack = s.saidHands = false;
        return;
    }
    if (!same(s.me, me)) { s.me = me; s.has = false; s.good = 0; s.places.clear(); s.jumpAt = -999; }   // somebody else: the other one's places are not hers
    const bool dark = yes(CAM::IS_SCREEN_FADED_OUT()), teleports = yes(PLAYER::IS_PLAYER_TELEPORT_ACTIVE());
    const Entity ride = yes(PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) ? PED::GET_VEHICLE_PED_IS_USING(me, FALSE) : Entity{};
    const bool rides = ride.valid() && yes(ENTITY::DOES_ENTITY_EXIST(ride));

    // black for too long
    if (!dark) {
        if (s.lifts) logf("the picture is back, %.1f s after the bookings were cleared", s.time - s.liftAt);
        s.black = s.blackAll = 0;
        s.lifts = 0;
        s.saidBlack = s.saidHands = false;
    } else {
        s.blackAll += dt;
        if (!s.saidBlack && s.blackAll > 15) { s.saidBlack = true; tellBooks("only noted", books()); }   // so that a log shows who it was, even if it ends well
        uint8_t loading = 0;
        if (teleports || yes(DLC::GET_IS_LOADING_SCREEN_ACTIVE()) || (g_code && (!peek(g_game + kLoading, &loading, 1) || loading))) s.black = 0; else s.black += dt;
        if (g_blackAfter > 0 && s.black > g_blackAfter && s.lifts < 3) {
            const Books b = books();
            if (b.gameItself) {
                if (!s.saidHands) { s.saidHands = true; tellBooks("left alone, the game itself holds it (L3 + R3 or the key lifts it)", b); }
            } else {
                tellBooks("too long", b);
                logf(lift() ? "the bookings are cleared" : "the black screen could not be lifted");
                s.black = g_blackAfter - 5;     // again in 5 s if it did not help
            }
        }
    }

    // she asks
    if (s.go.on) follow(me, ride, rides, teleports);
    if (g_hold > 0 && wants()) {
        s.hold += dt;
        if (s.hold > g_hold && !s.held) { s.held = true; if (!s.go.on) ask(me, ride, rides, dark, teleports); }
    } else { s.hold = 0; s.held = false; }

    // where she was: jumps, and good places
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    if (!sound(p)) { s.has = false; s.good = 0; return; }
    if (s.has) {
        const double moved = std::hypot(flat(p, s.at), double(p.z) - s.at.z);
        if (moved > kJump + kPace * real) {
            s.jumpAt = s.time;
            s.good = 0;
            if (++s.jumps <= 60) logf("a jump of %.0f m: from %.1f %.1f %.1f to %.1f %.1f %.1f (the game's own teleport %d, black %d, in a vehicle %d)", moved, s.at.x, s.at.y, s.at.z, p.x, p.y, p.z, int(teleports), int(dark), int(rides));
        }
    }
    s.at = p;
    s.has = true;
    double g = 0;
    const bool fine = !s.go.on && !dark && !teleports && !yes(ENTITY::IS_ENTITY_IN_WATER(me)) && INTERIOR::GET_INTERIOR_FROM_ENTITY(me) <= 0 && below(p, p.z, &g) && p.z - g < (rides ? 3 : 1.6);
    s.good = fine ? s.good + dt : 0;
    if (s.good > kGoodFor && (s.places.empty() || std::hypot(flat(s.places.back().p, p), double(s.places.back().p.z) - p.z) > kApart)) {
        if (s.places.size() >= kPlaces) s.places.erase(s.places.begin());
        s.places.push_back({p, ENTITY::GET_ENTITY_HEADING(me), s.time});
    }
    if (!s.saidPlaces && s.time > 60) { s.saidPlaces = true; logf("after a minute: %d good places known, inside says %d, black screen watched %s", int(s.places.size()), INTERIOR::GET_INTERIOR_FROM_ENTITY(me), g_code ? "yes" : "no"); }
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
    const int black = int(GetPrivateProfileIntA("WayOut", "BlackAfter", 40, f)), hold = int(GetPrivateProfileIntA("WayOut", "Hold", 3, f));
    g_blackAfter = black <= 0 ? 0 : std::clamp(black, 25, 600);   // never below the 20 s the game gives its own teleport
    g_hold = hold <= 0 ? 0 : std::clamp(hold, 1, 20);
    g_key = int(GetPrivateProfileIntA("WayOut", "Key", VK_F5, f));
    logf("switches: black lifted after %.0f s, hold %.0f s, key %d (0 = off)", g_blackAfter, g_hold, g_key);
}

}  // namespace

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 1;
    snprintf(out->id, sizeof out->id, "local.way-out");
    snprintf(out->name, sizeof out->name, "Way Out");
    snprintf(out->version, sizeof out->version, "0.3");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!KEROSENE_API_HAS(api, log)) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    s = State{};
    const struct { uint64_t id; const char* what; } needed[] = {{0x9CE61954D5D63565ull, "asking for the ground"}, {0xF9F5FD94F97BC258ull, "putting somebody somewhere"}, {0xA12259A42077DD3Aull, "the game's own teleport"}, {0x787C014AF7A11514ull, "whether it is at work"}, {0xB99FE417F7A7479Eull, "stopping it"},
        {0x20D007B80AB8D37Full, "a black screen"}, {0xAD6886E212DF34E0ull, "a change of person"}, {0xA89B909E4BE89767ull, "being inside"}, {0x6F9A64F38E2B40A7ull, "a loading screen"}, {0x834CDF67555CB075ull, "letting go of her"}};
    for (const auto& n : needed) if (!nativeExists(n.id)) { logf("the game has no function for %s (%016llX): nothing is done", n.what, static_cast<unsigned long long>(n.id)); return KEROSENE_OK; }
    readIni();
    g_code = rightGame();
    if (g_code) logf("the game's code is as expected: a stuck black screen is watched for");
    if (!g_code) logf("not the game this was made for: the black screen is left alone, the way out works");
    api->register_tick(api->context, onTick, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {
    s = State{};
    g_api = nullptr;
}
}
