// earth.cpp: EarthAfterHumans.asi 0.2. Clare, 2026-12-24: "could we go into game code and find a turn off everything mode?", "just... earth?", "that should also be a mod in my menu. earth after humans", "just an empty world".
// One switch. On: nobody is made any more (people, traffic, parked cars, trains, boats, police), and who is there is gone within a second or two. Off: the game fills the world again by itself.
// 0.2, after her first try: "theres still like 2 people", "i want the entire world off": people whom the game's own scripts made (kind 7: shopkeepers and the like) go too.
// Stays: she, her partner, her vehicle and the one she used last, vehicles of scripts, animals, whom our own mods and the menu made, everybody while a mission runs or a battle of Occupied is on. Buildings, trees and things stay: the game has no switch for them.
#define NOMINMAX
#include "kerosene_addon.h"
#include <intrin.h>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <unordered_set>
#include <vector>
#include "nativecaller.h"
namespace room {
template <typename R, typename... A> R invoke(uint64_t id, A... a) { return vh::invoke<R>(id, a...); }  // Occupied's own goes through here too
inline uint64_t* call(uint64_t) { return nativeCall(); }
// The game's full stores (Occupied, room.inc): no person is asked for while they are nearly full, else the game hangs or ends
static int left(uint64_t at) {  // 999: not known
    __try {
        const uint64_t p = getGameVersion() == 1794606036u ? *reinterpret_cast<const uint64_t*>(reinterpret_cast<uint64_t>(getGameBase()) + at) : 0;
        if (p < 0x10000) return 999;
        const uint32_t cap = *reinterpret_cast<const uint32_t*>(p + 0xC), used = *reinterpret_cast<const volatile uint32_t*>(p + 0x10);
        return cap && cap <= 1000000 && used <= cap ? int(cap - used) : 999;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 999; }
}
static bool any() { return left(0xAB5D008) > 150 && left(0xAB56668) > 150; }  // events, tasks
static int people() { return std::min({left(0x99AB090), left(0x99AB0A0), left(0x99AB120), left(0x99AB220)}); }
constexpr int kForTheGame = 6;
static bool plenty() { return any(); }
static void wait(bool (*enough)(), int frames) { for (int i = 0; i < frames && !enough(); ++i) WAIT(0); }
}
#include "still.inc"

#include "ids.inc"

static const KeroseneApiV1* g_api;
static KeroItem g_row;
static bool g_on;
static double g_now, g_since, g_look, g_cops;
static int g_stars, g_men, g_cars, g_stay, g_most, g_scripted, g_lines;
static stillworld::Hold g_hold;
static const char* const kStars = "EARTH_MOD_STARS";

static void logf(const char* f, ...) { char s[300]; va_list a; va_start(a, f); vsnprintf(s, sizeof s, f, a); va_end(a); g_api->log(g_api->context, 0, s); }
#include "sounds.inc"
#include "spawn.inc"
static bool yes(uint64_t n, const Entity& e) { return (vh::invoke<uint64_t>(n, e) & 0xFF) != 0; }
static bool exists(const Entity& e) { return e.valid() && yes(ids::EXISTS, e); }
static bool strewn(const Entity& e) { const uint32_t k = vh::invoke<uint32_t>(ids::KIND_OF, e); return k >= 1 && k <= 6; }  // the game made him by itself
static Entity seat(const Entity& car, int s) { return vh::invoke<Entity>(ids::SEAT, car, s); }
static uint32_t scriptOf(const Entity& e) { return vh::invoke<uint32_t>(ids::SCRIPT_OF, e); }
static void take(uint64_t n, const Entity& e) { vh::invoke<void>(ids::MINE, e, TRUE, TRUE); Entity ref = e; vh::invoke<void>(n, reinterpret_cast<uint64_t>(&ref)); }
static std::vector<Entity> about(const Vector3& p, int kind) {
    std::vector<Entity> out;
    const int set = vh::invoke<int>(ids::SET_MAKE, TRUE);
    if (!set) return out;
    const int n = std::clamp(vh::invoke<int>(ids::ROUND, p, 900.f, set, kind), 0, 1024);
    for (int i = 0; i < n; ++i) if (const int item = vh::invoke<int>(ids::SET_ITEM, i, set)) if (const Entity e = vh::invoke<Entity>(ids::ITEM_IS, item); e.valid()) out.push_back(e);
    vh::invoke<void>(ids::SET_END, set);
    return out;
}
static bool missionOn() {  // the byte SET_MISSION_FLAG writes (3E95DD0); only read
    if (getGameVersion() != 1794606036u) return true;  // not known: as if one were on
    __try { return *(reinterpret_cast<const volatile uint8_t*>(getGameBase()) + 0x98F84A8) != 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return true; }
}
static bool partner(const Entity& e) {  // Jason and Lucia, whichever of them she is not
    for (const uint32_t who : {0x072B3FF4u, 0xD058819Fu}) if (vh::invoke<Entity>(ids::CHARACTER_IS, vh::invoke<Entity>(ids::CHARACTER, who)) == e) return true;
    return false;
}
// Animals. Clare, 2026-12-24: "they would still exist out there". The first crowd number (6DD5880) may count for them too, nobody knows (maple fixes read the code). So: if after a minute and a half there are
// hardly any, it is left alone from then on and only the people's own (6DD5888) stays at 0; who comes all the same is taken away at the next look, which then is every half second.
static bool g_wild;
static int g_animals;
static double g_count;  // when the animals are counted again, for the log: do new ones still come while no people do?
static int g_counts;
// 0.9, Clare 2026-12-26: "remove every human from the game except the war participants" and "control every single one". The kind and the script do not tell: police patrols and other people of the game's
// own scripts are kind 8 like the menu's men. So: every person goes who is not on our own list. Only during a mission or a battle of Occupied are the scripts' people let be.
static std::vector<Entity> g_mine;  // the people we put there ourselves; empty until the adding is built
static bool mine(const Entity& e) { return std::find(g_mine.begin(), g_mine.end(), e) != g_mine.end(); }
static std::vector<uint64_t> g_named;  // the log names each kind of person once
static std::vector<uint64_t> g_namedVeh;  // and each kind of script-placed vehicle once
static int g_persistent;
// one of the game's persistent characters (a schedule of his own) is put away by its own command first, else it may bring him back
static void shelve(const Entity& e) { const Entity who = vh::invoke<Entity>(ids::PERSCHAR_OF, e); if (who.valid()) { vh::invoke<void>(ids::PERSCHAR_AWAY, who); ++g_persistent; } }
static void clear(const Entity& her) {
    char war[8];
    const bool scripts = !GetEnvironmentVariableA("WAR_MOD_STARS", war, sizeof war) && !missionOn();
    const Vector3 p = vh::invoke<Vector3>(ids::WHERE, her, FALSE);
    const Entity ride = vh::invoke<Entity>(ids::HER_VEHICLE, her, FALSE), last = vh::invoke<Entity>(ids::LAST_VEHICLE);
    int men = 0, cars = 0, animals = 0;
    std::vector<Entity> kept, theirs;
    for (const Entity& e : about(p, 1)) {
        if (e == her || !exists(e) || !yes(ids::IS_A_PED, e) || yes(ids::IS_A_PLAYER, e)) continue;
        if (mine(e)) { kept.push_back(e); continue; }
        if (!strewn(e) && !yes(ids::IS_ANIMAL, e)) {  // a script made him
            const bool goes = scripts && !partner(e);
            const uint64_t model = vh::invoke<uint64_t>(ids::MODEL, e), key = model * 2 + goes;
            if (g_lines < 40 && std::find(g_named.begin(), g_named.end(), key) == g_named.end()) { const Vector3 q = vh::invoke<Vector3>(ids::WHERE, e, FALSE); ++g_lines; g_named.push_back(key); logf("somebody a script made %s: model %016llX, kind %u, script %08X, %.0f m off", goes ? "goes" : "stays", (unsigned long long)model, vh::invoke<uint32_t>(ids::KIND_OF, e), scriptOf(e), std::hypot(q.x - p.x, q.y - p.y)); }
            if (goes) { const Entity in = vh::invoke<Entity>(ids::HER_VEHICLE, e, FALSE); if (exists(in) && !(in == ride) && !(in == last) && std::find(theirs.begin(), theirs.end(), in) == theirs.end()) theirs.push_back(in); shelve(e); take(ids::DELETE_PED, e); ++men; ++g_scripted; continue; }
        }
        animals += yes(ids::IS_ANIMAL, e);
        if (!strewn(e) || yes(ids::IS_ANIMAL, e) || (exists(ride) && vh::invoke<Entity>(ids::HER_VEHICLE, e, FALSE) == ride)) { kept.push_back(e); continue; }  // her driver, if she rides in a taxi, stays
        shelve(e);
        take(ids::DELETE_PED, e);
        ++men;
    }
    for (const Entity& e : theirs) if (exists(e)) { bool held = false; for (int s = -1; s < 7 && !held; ++s) held = seat(e, s) == her; if (!held) { take(ids::DELETE_VEHICLE, e); ++cars; } }
    g_animals = animals;
    if (!g_wild && g_now - g_since > 90) { g_wild = animals < 3; if (g_wild) logf("animals: only %d after a minute and a half: their number is let go, the people's stays at 0", animals); }
    if (g_now >= g_count && g_counts < 40) { g_count = g_now + 30; ++g_counts; logf("animals within 900 m: %d, %.0f s after it was turned on", animals, g_now - g_since); }
    for (const Entity& e : about(p, 2)) {
        if (!exists(e) || e == ride || e == last || !yes(ids::IS_A_VEHICLE, e) || (vh::invoke<uint64_t>(ids::IS_TRAIN, vh::invoke<uint64_t>(ids::MODEL, e)) & 0xFF)) continue;
        bool held = false;
        for (int s = -1; s < 7 && !held && !kept.empty(); ++s) { const Entity in = seat(e, s); held = in.valid() && (in == her || std::find(kept.begin(), kept.end(), in) != kept.end()); }
        if (held) continue;
        if (!strewn(e)) {
            const uint64_t model = vh::invoke<uint64_t>(ids::MODEL, e), key = model * 2 + scripts;
            if (g_lines < 40 && std::find(g_namedVeh.begin(), g_namedVeh.end(), key) == g_namedVeh.end()) { const Vector3 q = vh::invoke<Vector3>(ids::WHERE, e, FALSE); ++g_lines; g_namedVeh.push_back(key); logf("a vehicle a script made %s: model %016llX, kind %u, script %08X, %.0f m off", scripts ? "goes" : "stays", (unsigned long long)model, vh::invoke<uint32_t>(ids::KIND_OF, e), scriptOf(e), std::hypot(q.x - p.x, q.y - p.y)); }
            if (!scripts) continue;
        }
        take(ids::DELETE_VEHICLE, e);
        ++cars;
    }
    g_men += men; g_cars += cars; g_stay = int(kept.size()); g_most = std::max(g_most, men + cars);
}
#include "people.inc"
static void police(bool back) {  // the most stars there can be. Occupied does the same in a battle: who ends last gives them back
    char s[8] = "";
    if (!back) {
        g_stars = vh::invoke<int>(ids::MOST_WANTED);
        snprintf(s, sizeof s, "%d", g_stars > 0 ? g_stars : 5);
        SetEnvironmentVariableA(kStars, s);
        return;
    }
    if (!GetEnvironmentVariableA(kStars, s, sizeof s)) return;
    SetEnvironmentVariableA(kStars, nullptr);
    char war[8];
    if (GetEnvironmentVariableA("WAR_MOD_STARS", war, sizeof war)) return;  // a battle is on: it keeps them away, and gives them back
    vh::invoke<void>(ids::SET_MOST_WANTED, std::clamp(atoi(s), 1, 5));
    vh::invoke<void>(ids::RANDOM_COPS, TRUE);
}
// DISABLE_FAR_ARTIFICIAL_LIGHTS (3C07380, read): one switch, 1 = the city's far lights off. The game may light them again when a district loads, so it is said again every five seconds
static double g_dark;
static void dark(bool on) { vh::invoke<void>(0x953D811632D7B1D0ull, on ? TRUE : FALSE); }
static void set(bool on) {
    void* c = g_api->context;
    if (on == g_on) return;
    if (on) {
        const Entity her = vh::invoke<Entity>(ids::PLAYER);
        if (!exists(her)) { g_api->item_set_toggle(c, g_row, 0); g_api->notify(c, "Start playing first"); return; }
        g_men = g_cars = g_stay = g_most = g_scripted = g_lines = g_persistent = 0;
        g_since = g_now; g_look = g_cops = g_dark = g_count = 0; g_counts = 0; g_hold = {};
        police(false);
        vh::invoke<void>(ids::NOT_WANTED, her);
        if (!exists(vh::invoke<Entity>(ids::HER_VEHICLE, her, FALSE))) vh::invoke<void>(stillworld::NO_TRAINS_LEFT);  // she may be sitting in one
        g_on = true;
        g_wild = false; g_animals = 0; g_named.clear(); g_namedVeh.clear();
        sounds::begin();
        logf("Earth After Humans: on");
    } else {
        g_on = false;
        const int refused = g_hold.refused;
        stillworld::release(g_hold);
        dark(false);
        police(true);
        logf("Earth After Humans: off after %.0f s; %d people (%d of them of the game's scripts) and %d vehicles gone (at most %d at once), %d stayed at the last look; %d persistent characters put away; places for parked cars shut %s", g_now - g_since, g_men, g_scripted, g_cars, g_most, g_stay, g_persistent, refused ? "not everywhere" : "all the way");
    }
    g_api->item_set_toggle(c, g_row, on ? 1 : 0);
}
static void KEROSENE_CALL onRow(void*, int32_t on) { set(on != 0); }
static void KEROSENE_CALL onOff(void*, const KeroEventV1*) { set(false); }
static void given();
static void KEROSENE_CALL onTick(void*, double dt) {
    g_now += std::clamp(dt, 0.0, 0.5);
    who::tick(g_now);
    if (!g_on) { if (sounds::busy() && exists(vh::invoke<Entity>(ids::PLAYER))) sounds::tick(false, g_now, 0); return given(); }
    const Entity her = vh::invoke<Entity>(ids::PLAYER);
    if (!exists(her)) return;  // loading: ask nothing
    for (const uint64_t n : {ids::CARS, ids::RANDOM_CARS, ids::PARKED_CARS, ids::PEOPLE, ids::SCENARIO_PEOPLE, ids::AMBIENT_PEOPLE}) if (!g_wild || n != ids::PEOPLE) vh::invoke<void>(n, 0.f);  // these count for one frame
    stillworld::hold(g_hold, vh::invoke<Vector3>(ids::WHERE, her, FALSE), g_now);
    if (g_now >= g_cops) { g_cops = g_now + .75; vh::invoke<void>(ids::RANDOM_COPS, FALSE); vh::invoke<void>(ids::SET_MOST_WANTED, 0); }
    sounds::tick(true, g_now, g_since);
    if (g_now >= g_dark) { g_dark = g_now + 5; dark(true); }
    if (g_now >= g_look) { g_look = g_now + (g_now - g_since < 5 ? .25 : g_wild ? .5 : 1.5); clear(her); }
}
static void given() {  // the add-ons were loaded anew while it was on: the world is given back
    char s[8];
    if (GetEnvironmentVariableA(kStars, s, sizeof s) && exists(vh::invoke<Entity>(ids::PLAYER))) { police(true); stillworld::Hold h; h.on = true; stillworld::release(h); dark(false); }
}

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = KEROSENE_ADDON_ABI_MINOR;
    snprintf(out->id, sizeof out->id, "local.earth");
    snprintf(out->name, sizeof out->name, "Earth After Humans");
    snprintf(out->version, sizeof out->version, "0.12");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (api->abi_major != KEROSENE_ADDON_ABI_MAJOR) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    g_on = false;
    g_now = 0;
    g_hold = {};
    sounds::g_list = nullptr; sounds::g_rules = nullptr; sounds::g_phase = sounds::Rest; sounds::g_next = sounds::g_note = sounds::g_told = 0;
    void* c = api->context;
    const KeroMenu page = api->menu_create(c, "Earth After Humans");
    g_row = api->add_toggle(c, page, "Empty World", "", 0, onRow, nullptr);
    api->item_set_saved(c, g_row, 0);  // every start with the world as it is
    who::g_men.clear(); who::g_chosen = -1; who::g_count = 0; who::g_busy = false; g_mine.clear();
    who::menu(api, page);
    api->register_tick(c, onTick, nullptr);
    api->subscribe(c, KEROSENE_EVENT_EFFECTS_OFF, onOff, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) { g_on = false; }  // nothing is asked of the game here: it may be closing. given() does it at the next start of the add-ons
}
