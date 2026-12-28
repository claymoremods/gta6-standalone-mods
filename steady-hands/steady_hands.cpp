// SteadyHands.asi: weapons that stay invisible, float, or do not come to hand (it runs through the mod menu, but has no page there). Clare, 2026-12-23, of Rockstar's list: "i still want them to fix things if they can".
//   found in the game's code (weapon-fixes\NOTES.md): in some poses the game hides the long gun on her back. To show it again it looks up which place holds a gun NOW,
//   not which one it hid. If she drew the gun meanwhile, that place stays hidden, and so does every gun that goes there later
//   cured: a gun on her body, or on the person she was before, that stays hidden while that person walks about
//   and, by what they look like, not by a known cause: a gun in hand that cannot be seen or has no model, one that floats away from her, a change of weapon that never ends
//   left alone: our own weapons in her hand (only their place is shown again if it is hidden), poses, vehicles, water, climbing, falling, carrying, the phone, a dark screen, a swap, the story's own hiding
// Only the game's own functions. No game file is changed, no memory is read or written, no network. No page in the menu and nothing on the screen (Clare: "so much clutter"): the switch is in SteadyHands.ini, what it did in mods\ViceHook.log. Bench: run.sh.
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

constexpr double kEvery = .1;                                  // s between two looks
constexpr double kWalks = .8;                                  // m/s: in a pose nobody gets anywhere
constexpr double kBodyFor = 3, kHandFor = 2, kNoneFor = 4, kFloatFor = 1, kChangeFor = 6;  // s it must last
constexpr double kFloats = 2.5;                                // m from her middle: no arm is that long
constexpr double kPause = .5;                                  // s between two tries
constexpr int kMost = 6;                                       // put right so often within kSpan, then a rest: something else is at work
constexpr double kSpan = 60, kRest = 120;
constexpr Hash kUnarmed = 0x5595784Fu;                         // as the game's own scripts call it
constexpr int kTold = 4;                                       // the last number the game's scripts give with a change of weapon
constexpr int kPlaces[] = {0, 2, 3, 9, 10};                    // hand, hips, back: those that hold a model
constexpr int kN = 5;
constexpr Hash kOurs[] = {0x9A605B86u, 0x7115D13Au, 0x73FB4E89u, 0xFB105D24u, 0x79BB44F9u, 0xA13BCF8Eu};  // gravity gun, portal gun, lightsaber, C7A2, E-11, laser rifle
constexpr Hash kStory[] = {0x69633ED5u, 0x6CC339F8u, 0x914402F9u, 0xA21D5243u, 0xC41C3DEFu, 0xF7CAB3C1u, 0x557D0EB1u, 0x774BF99Eu};  // the scripts that hide weapons on purpose; the last one swaps the two

const KeroseneApiV1* g_api = nullptr;
bool g_on = true;

struct Place { Entity thing; double hidden = 0; int tries = 0; bool left = false; };
struct Person { Entity e; Place at[kN]; };
struct State {
    double time = 0, since = 0, asked = 0, spanFrom = -999, restTill = -1;
    Person her, other;
    Hash have = 0, want = 0;                                   // as last seen
    double none = 0, floats = 0, change = 0;
    int noneTries = 0, floatTries = 0, changeTries = 0;
    Hash noModel[16] = {};                                     // weapons that simply have none
    int noModels = 0;
    Hash giveBack = 0;                                         // taken out of her hand for a moment
    double giveAt = 0, giveBy = 0;
    int right = 0, inSpan = 0, logged = 0;
    bool said = false, proved = false, storySaid = false;
} s;

void logf(const char* fmt, ...) {
    if (!g_api || s.logged > 80) return;
    ++s.logged;
    char line[300];
    va_list a;
    va_start(a, fmt);
    vsnprintf(line, sizeof line, fmt, a);
    va_end(a);
    g_api->log(g_api->context, KEROSENE_LOG_INFO, line);
}
bool same(const Entity& a, const Entity& b) { return !memcmp(&a, &b, sizeof a); }
bool yes(BOOL b) { return (uint32_t(b) & 0xFF) != 0; }
bool there(const Entity& e) { return e.valid() && yes(ENTITY::DOES_ENTITY_EXIST(e)); }
bool ours(Hash w) { return std::find(std::begin(kOurs), std::end(kOurs), w) != std::end(kOurs); }
const char* placeName(int p) { return p == 0 ? "in the hand" : p == 2 || p == 3 ? "on the hip" : "on the back"; }

Hash weaponAt(const Ped& p, int place, bool wanted) {
    alignas(16) uint32_t out[4] = {};
    WEAPON::GET_CURRENT_PED_WEAPON(p, reinterpret_cast<Any>(out), place, wanted);
    return out[0];
}
bool armed(Hash w) { return w && w != kUnarmed && yes(WEAPON::IS_WEAPON_VALID(w)); }
void take(const Ped& p, Hash w) { WEAPON::SET_CURRENT_PED_WEAPON(p, w, TRUE, 0, FALSE, FALSE, kTold); }
bool storyHides(char* names = nullptr, size_t cap = 0) {       // asked only when something is about to be done. names: some of them, for the log
    int n = 0;
    size_t at = 0;
    SCRIPT::SCRIPT_THREAD_ITERATOR_RESET();
    for (int k = 0; k < 4096; ++k) {
        const int id = SCRIPT::SCRIPT_THREAD_ITERATOR_GET_NEXT_THREAD_ID();
        if (!id) break;
        const Hash h = SCRIPT::_GET_HASH_OF_THREAD(id);
        if (names && n++ % 12 == 0 && at + 10 < cap) at += snprintf(names + at, cap - at, " %08X", h);
        if (std::find(std::begin(kStory), std::end(kStory), h) != std::end(kStory)) return true;
    }
    return false;
}
// True: this person stands or walks and does nothing that has a say over weapons.
bool calm(const Ped& p) {
    return yes(ENTITY::IS_ENTITY_VISIBLE(p)) && !yes(PED::IS_PED_IN_ANY_VEHICLE(p, TRUE, FALSE, FALSE)) && !yes(PED::IS_PED_GETTING_INTO_A_VEHICLE(p)) && !yes(PED::IS_PED_SWIMMING(p)) && !yes(PED::IS_PED_CLIMBING(p)) &&
           !yes(PED::_IS_PED_CLIMBING_LADDER(p)) && !yes(PED::IS_PED_RAGDOLL(p)) && !yes(TASK::IS_PED_GETTING_UP(p)) && !yes(ENTITY::IS_ENTITY_ATTACHED(p)) && !there(PED::_GET_FIRST_ENTITY_PED_IS_CARRYING(p)) &&
           !yes(TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(p, FALSE)) && !yes(PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(p, FALSE));
}
bool may() {                                                   // not more than kMost times in kSpan
    if (s.time < s.restTill) return false;
    if (s.time - s.spanFrom > kSpan) { s.spanFrom = s.time; s.inSpan = 0; }
    if (s.inSpan >= kMost) {
        s.restTill = s.time + kRest;
        logf("put right %d times in %.0f s and it does not hold: left alone for %.0f s", s.inSpan, s.time - s.spanFrom, kRest);
        return false;
    }
    ++s.inSpan;
    return true;
}
void forget(Person& p) { for (Place& a : p.at) a.hidden = 0; }
void forgetHand() { s.none = s.floats = s.change = 0; s.noneTries = s.floatTries = s.changeTries = 0; }
void retake(Hash w) {
    take(s.her.e, kUnarmed);
    s.giveBack = w;
    s.giveAt = s.time + .4;
    s.giveBy = s.time + 5;
}

// The guns one can see on somebody. True: something was done.
bool body(Person& who, const char* whose, bool walks, bool aims, bool hand, double dt) {
    for (int k = 0; k < kN; ++k) {
        const int p = kPlaces[k];
        Place& a = who.at[k];
        if (p == 0 && !hand) { a.hidden = 0; continue; }
        const Entity g = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(who.e, p);
        if (!there(g)) { a = Place{}; continue; }
        if (!same(g, a.thing)) { a = Place{}; a.thing = g; }
        if (yes(ENTITY::IS_ENTITY_VISIBLE(g))) { a.hidden = 0; a.tries = 0; a.left = false; continue; }
        if (a.left || (p == 0 ? aims : !walks)) continue;      // through a scope the gun is hidden on purpose
        a.hidden += dt;
        if (a.hidden < (p == 0 ? kHandFor : kBodyFor)) continue;
        if (storyHides()) {
            if (!s.storySaid) { s.storySaid = true; logf("a gun %s is hidden, and a script that does so on purpose is running: left alone", placeName(p)); }
            a.hidden = 0;
            continue;
        }
        if (!a.tries && !may()) { a.hidden = 0; continue; }
        const Hash w = weaponAt(who.e, p, false);
        if (++a.tries == 1) WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY(who.e, p, TRUE);
        else if (p == 0 && ours(w)) { a.left = true; logf("%08X in the hand stays hidden: one of ours, left alone", w); continue; }
        else if (p == 0 && a.tries == 2) WEAPON::SET_PED_CURRENT_WEAPON_VISIBLE(who.e, TRUE, TRUE, FALSE);
        else if (p == 0 && a.tries == 3) { logf("%08X in the hand stays hidden: put away and taken again", w); a.hidden = kHandFor - 1.5; retake(w); return true; }
        else { a.left = true; logf("%08X %s of %s stays hidden for some other reason: left alone", w, placeName(p), whose); continue; }
        if (yes(ENTITY::IS_ENTITY_VISIBLE(g))) {
            logf("%08X %s of %s was hidden for %.1f s: shown again (try %d)", w, placeName(p), whose, a.hidden, a.tries);
            a.hidden = 0;
            a.tries = 0;
            ++s.right;
        } else a.hidden -= kPause;
        return true;
    }
    return false;
}
void hands(const Vector3& at, bool walks, double dt) {
    const Ped me = s.her.e;
    const Hash have = weaponAt(me, 0, false), want = weaponAt(me, 0, true);
    if (have != s.have || want != s.want) { forgetHand(); s.have = have; s.want = want; }
    if (ours(have) || ours(want)) { forgetHand(); return; }

    // a change that never ends
    if (have != want) {
        if (walks) s.change += dt;
        if (s.change >= kChangeFor && s.changeTries < 2 && (want == kUnarmed || yes(WEAPON::IS_PED_CARRYING_WEAPON(me, want))) && may()) {
            logf("the change from %08X to %08X did not end in %.1f s: made at once", have, want, s.change);
            ++s.changeTries;
            s.change = 0;
            take(me, want ? want : kUnarmed);
            ++s.right;
        }
        return;
    }
    s.change = 0;
    if (!armed(have) || yes(WEAPON::_IS_WEAPON_THROWABLE(have)) || yes(WEAPON::_IS_PED_CURRENT_WEAPON_HOLSTERED(me))) { s.none = s.floats = 0; return; }

    const Entity g = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(me, 0);
    if (!there(g)) {                                           // in the hand, but nothing there
        s.floats = 0;
        if (std::find(s.noModel, s.noModel + s.noModels, have) != s.noModel + s.noModels) return;
        if (walks) s.none += dt;
        if (s.none < kNoneFor) return;
        if (s.noneTries >= 2) {
            logf("%08X still has no model: left alone from now on", have);
            if (s.noModels < 16) s.noModel[s.noModels++] = have;
            s.none = 0;
            return;
        }
        if (!may()) { s.none = 0; return; }
        logf("%08X is in her hand but has no model for %.1f s: asked for again", have, s.none);
        ++s.noneTries;
        s.none = 0;
        WEAPON::SET_PED_CURRENT_WEAPON_VISIBLE(me, TRUE, TRUE, FALSE);
        return;
    }
    if (s.noneTries) { s.noneTries = 0; ++s.right; logf("%08X has its model again", have); }
    s.none = 0;
    if (!yes(WEAPON::IS_WEAPON_A_GUN(have))) { s.floats = 0; return; }   // whatever is thrown leaves her on purpose
    const Vector3 b = ENTITY::GET_ENTITY_COORDS(g, FALSE);
    const double x = b.x - at.x, y = b.y - at.y, z = b.z - at.z, away = std::sqrt(x * x + y * y + z * z);
    if (!(away > kFloats)) { s.floats = 0; return; }
    s.floats += dt;
    if (s.floats < kFloatFor || s.floatTries >= 2 || !may()) return;
    logf("%08X is said to be in her hand but is %.1f m away: put away and taken again", have, away);
    const int tries = s.floatTries + 1;
    retake(have);
    s.floats = 0;
    s.floatTries = tries;
    ++s.right;
}
bool switchedOn() {                                            // SteadyHands.ini beside the add-on; without it: on
    HMODULE me = nullptr;
    wchar_t path[MAX_PATH] = {};
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&switchedOn), &me);
    const DWORD n = GetModuleFileNameW(me, path, MAX_PATH);
    if (n < 4 || n >= MAX_PATH) return true;
    wcscpy(path + n - 3, L"ini");
    return GetPrivateProfileIntW(L"SteadyHands", L"on", 1, path) != 0;
}

void prove() {                                                 // once, within one tick, so nobody sees it: does the switch for a weapon place do what its code says?
    for (int p : {2, 3, 9, 10}) {
        const Entity g = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(s.her.e, p);
        if (!there(g) || !yes(ENTITY::IS_ENTITY_VISIBLE(g))) continue;
        s.proved = true;
        WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY(s.her.e, p, FALSE);
        const bool off = !yes(ENTITY::IS_ENTITY_VISIBLE(g));
        WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY(s.her.e, p, TRUE);
        const bool on = yes(ENTITY::IS_ENTITY_VISIBLE(g));
        logf("test, place %d: hidden %s, shown again %s", p, off ? "yes" : "NO", on ? "yes" : "NO");
        return;
    }
}

void KEROSENE_CALL onTick(void*, double real) {
    real = std::clamp(real, 0.001, 0.25);
    s.time += real;
    s.since += real;
    if (s.since < kEvery) return;
    const double dt = s.since;
    s.since = 0;
    if (s.time - s.asked >= 5) {                               // the switch can be turned while playing
        s.asked = s.time;
        const bool on = switchedOn();
        if (on != g_on) { g_on = on; logf(on ? "switched on in SteadyHands.ini" : "switched off in SteadyHands.ini"); }
    }
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!there(me) || yes(ENTITY::IS_ENTITY_DEAD(me)) || !yes(CAM::IS_SCREEN_FADED_IN()) || yes(STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())) {
        forget(s.her); forget(s.other); forgetHand();
        s.giveBack = 0;
        return;
    }
    if (!same(me, s.her.e)) {                                  // she is somebody else now
        if (s.her.e.valid()) { s.other = Person{}; s.other.e = s.her.e; }
        s.her = Person{};
        s.her.e = me;
        s.giveBack = 0;
        forgetHand();
    }
    const bool quiet = calm(me);
    if (s.giveBack) {                                          // never forgotten: what was taken comes back
        if (s.time < s.giveAt || (!quiet && s.time < s.giveBy)) return;
        const Hash w = s.giveBack, want = weaponAt(me, 0, true);
        s.giveBack = 0;
        if ((!want || want == kUnarmed) && yes(WEAPON::IS_PED_CARRYING_WEAPON(me, w))) take(me, w);   // or she chose something else meanwhile
        return;
    }
    if (!g_on) { forget(s.her); forget(s.other); forgetHand(); return; }
    if (!quiet) { forget(s.her); forgetHand(); }
    else {
        const bool walks = ENTITY::GET_ENTITY_SPEED(me) > kWalks, aims = yes(PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX()));
        if (!s.said && s.time > 10) {                          // once: whether the game answers as it should
            s.said = true;
            int seen = 0, held = 0;
            for (int p : kPlaces) { const Entity g = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(me, p); if (there(g)) { ++held; seen += yes(ENTITY::IS_ENTITY_VISIBLE(g)); } }
            char names[80] = {};
            const bool hides = storyHides(names, sizeof names);
            logf("watching: in hand %08X, wanted %08X; %d weapons on her, %d of them seen; a script that hides them runs: %d", weaponAt(me, 0, false), weaponAt(me, 0, true), held, seen, int(hides));
            logf("some of the scripts that run:%s", names);
        }
        if (!s.proved && s.said) prove();
        const Hash w = weaponAt(me, 0, false);
        if (body(s.her, "hers", walks, aims, armed(w) && w == weaponAt(me, 0, true), dt)) return;
        hands(ENTITY::GET_ENTITY_COORDS(me, FALSE), walks, dt);
    }
    if (s.other.e.valid()) {
        if (!there(s.other.e)) s.other = Person{};
        else if (yes(ENTITY::IS_ENTITY_DEAD(s.other.e)) || !calm(s.other.e)) forget(s.other);
        else body(s.other, "the other one", ENTITY::GET_ENTITY_SPEED(s.other.e) > kWalks, true, true, dt);   // in the hand of a computer person: not ours to judge
    }
}

}  // namespace

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 1;
    snprintf(out->id, sizeof out->id, "local.steady-hands");
    snprintf(out->name, sizeof out->name, "Steady Hands");
    snprintf(out->version, sizeof out->version, "0.1");
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!KEROSENE_API_HAS(api, register_tick)) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    s = State{};
    g_on = switchedOn();
    if (!g_on) logf("switched off in SteadyHands.ini");
    const struct { uint64_t id; const char* what; } needed[] = {{0x465FE2ABC5781BB4ull, "the weapon in hand"}, {0x650F4A03C4C6F56Cull, "a weapon's model"}, {0x805BFB3500369134ull, "whether a thing is seen"}, {0xA3F368F3981DE533ull, "showing a weapon place"},
        {0x0212658FF8DA5B33ull, "showing the weapon in hand"}, {0xAB6883F352096D4Dull, "taking a weapon"}, {0x2BD74AAD0D65E791ull, "what she has with her"}, {0xB0D3D66927F932D5ull, "what she carries"},
        {0x0742F4121381B7F0ull, "things in use"}, {0x7D0DA88AD501AD08ull, "the phone"}, {0x817C8283C31C04E9ull, "which scripts run"}, {0xCA4D7C2F8DB34762ull, "a script's name"}, {0x272EFAD142263DCAull, "whether the weapon is put away"}};
    for (const auto& n : needed) if (!nativeExists(n.id)) { logf("the game has no function for %s (%016llX): nothing is done", n.what, static_cast<unsigned long long>(n.id)); return KEROSENE_OK; }
    api->register_tick(api->context, onTick, nullptr);
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {
    if (s.giveBack && g_api) {                                 // reloaded in the very moment her gun was away
        const Ped me = PLAYER::PLAYER_PED_ID();
        if (there(me) && same(me, s.her.e) && !yes(ENTITY::IS_ENTITY_DEAD(me))) take(me, s.giveBack);
    }
    s = State{};
    g_api = nullptr;
}
}
