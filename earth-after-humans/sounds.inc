// sounds.inc (part of earth.cpp): the city's sounds. Clare, 2026-12-24: "empty world, all the human sound effects should leave, or like sounds made by humans, like a bibcycle ringing".
// They hang on ambient zones. SET_AMBIENT_ZONE_STATE(zone, on, at once) (4BF83D0 -> 4861E40, read): (zone, 0, 1) puts one out; the same script's (zone, 1, 1) puts it back as it was designed. Whom a mission
// has set is left alone; without a script behind the call nothing happens. Which zones there are is only READ: title+A9F3E78 number of groups, +A9F3E80 the groups, 144 bytes each: 16 marks (top bit: empty),
// then 16 times {zone, index}. +A9F3F1C: how many play now, for the log.
// The list of those put out lies in a piece of memory with a name, so that it outlives the add-ons being loaded anew (Insert): given() puts them back then.
// 0.7: with Maple 0.10 or newer single SOUNDS are left out instead (Clare: "hmm keep dogs and farm animals they would still exist out there"): the numbers go into its named memory, ON = 1, and every zone goes
// out and back once, because a sound that plays already is not touched. All zones stay on after that. Without that memory: whole zones, as in 0.6.
namespace sounds {
#include "nature.inc"
#include "quiet.inc"
constexpr uint64_t STATE = 0xAFF7A1B9425F81A6ull, kGroups = 0xA9F3E78, kTable = 0xA9F3E80, kPlaying = 0xA9F3F1C;
constexpr uint32_t kMost = 32768;
constexpr int kATick = 100;
struct List { uint32_t n, off, zone[kMost]; };
static List* g_list;
static std::unordered_set<uint32_t> g_have;
static double g_next, g_note, g_told;
enum Phase { Rest, Out, Back };
static Phase g_phase;  // of the once out and back
static volatile uint32_t* g_rules;
static volatile uint32_t* rules() {  // Maple's memory: 0 magic, 1 version, 2 on, 3 how many, 4 left out, 5 let through, 6 room, 8.. the numbers. Null: this Maple has none
    if (g_rules) return g_rules;
    char name[64];
    snprintf(name, sizeof name, "Local\\LarpQuietRules-%lu", GetCurrentProcessId());
    const HANDLE h = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, name);
    if (!h) return nullptr;
    auto* p = static_cast<volatile uint32_t*>(MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, 65536));
    CloseHandle(h);
    if (p && (p[0] != 0x4C524551u || p[1] != 1 || p[6] < std::size(kQuiet) || p[6] > 16376)) { UnmapViewOfFile(const_cast<uint32_t*>(p)); p = nullptr; }
    return g_rules = p;
}
static bool copy(void* to, uint64_t from, size_t n) { __try { memcpy(to, reinterpret_cast<const void*>(from), n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static bool known() { return getGameVersion() == 1794606036u; }
static int playing() { int n = -1; return known() && copy(&n, uint64_t(getGameBase()) + kPlaying, 4) ? n : -1; }
static bool list() {
    if (g_list) return true;
    char name[64];
    snprintf(name, sizeof name, "Local\\EarthAfterHumansZones-%lu", GetCurrentProcessId());
    const HANDLE h = CreateFileMappingA(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(List), name);  // never closed: it is to stay when this add-on goes
    if (h) g_list = static_cast<List*>(MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(List)));
    if (g_list) { if (g_list->n > kMost || g_list->off > g_list->n) g_list->n = g_list->off = 0; g_have.clear(); g_have.insert(g_list->zone, g_list->zone + g_list->n); }
    return g_list != nullptr;
}
static void look() {  // which zones are there now? Those not on the list yet are added
    const uint64_t base = uint64_t(getGameBase());
    uint32_t groups = 0; uint64_t table = 0;
    if (!copy(&groups, base + kGroups, 4) || !copy(&table, base + kTable, 8) || !groups || !table || groups > 8192 || (groups & (groups - 1))) return;
    for (uint32_t i = 0; i < groups; ++i) {
        uint8_t g[144];
        if (!copy(g, table + 144ull * i, sizeof g)) return;
        for (int k = 0; k < 16; ++k) {
            uint32_t zone; memcpy(&zone, g + 16 + 8 * k, 4);
            if (!(g[k] & 0x80) && zone && !std::binary_search(std::begin(kNature), std::end(kNature), zone) && g_list->n < kMost && g_have.insert(zone).second) g_list->zone[g_list->n++] = zone;
        }
    }
}
static void out(double now) {  // every tick while the world is empty: a hundred at a time, and every ten seconds a look for new ones
    if (!known() || !list()) return;
    if (now >= g_next) {
        const uint32_t had = g_list->n;
        const int plays = playing();
        g_next = now + 10; look();
        if (g_list->n != had) { logf("sounds: %u zones there, %u of them new; %d play now", g_list->n, g_list->n - had, plays); g_note = now + 9; }
    }
    for (int i = 0; i < kATick && g_list->off < g_list->n; ++i) vh::invoke<void>(STATE, g_list->zone[g_list->off++], FALSE, TRUE);
    if (g_note && now >= g_note) { g_note = 0; logf("sounds: %u zones put out; %d play now", g_list->off, playing()); }
}
static bool back(double now) {  // every tick while it is not: true while there is something to give back
    if (!known() || !list()) return false;
    if (g_list->off) {
        for (int i = 0; i < kATick && g_list->off; ++i) vh::invoke<void>(STATE, g_list->zone[--g_list->off], TRUE, TRUE);
        if (!g_list->off) { g_list->n = 0; g_have.clear(); g_next = 0; g_note = now + 9; logf("sounds: all zones given back"); }
        return true;
    }
    if (g_note && now >= g_note) { g_note = 0; logf("sounds: %d play again", playing()); }
    return false;
}
static void ask(bool on) {
    volatile uint32_t* const r = rules();
    r[2] = 0; r[3] = 0;
    MemoryBarrier();
    if (!on) return;
    for (size_t i = 0; i < std::size(kQuiet); ++i) r[8 + i] = kQuiet[i];
    r[3] = uint32_t(std::size(kQuiet));
    MemoryBarrier();
    r[2] = 1;
}
static bool round() {  // out and back once, a hundred a tick. True while it goes on
    if (g_phase == Rest || !known() || !list()) return false;
    if (g_phase == Out) {
        if (!g_list->off) { g_list->n = 0; g_have.clear(); look(); }
        for (int i = 0; i < kATick && g_list->off < g_list->n; ++i) vh::invoke<void>(STATE, g_list->zone[g_list->off++], FALSE, TRUE);
        if (g_list->off >= g_list->n) g_phase = Back;
        return true;
    }
    for (int i = 0; i < kATick && g_list->off; ++i) vh::invoke<void>(STATE, g_list->zone[--g_list->off], TRUE, TRUE);
    if (!g_list->off) g_phase = Rest;
    return true;
}
static void begin() {
    g_phase = Rest;
    if (!rules()) return logf("sounds: this Maple can't leave out single sounds: whole zones go quiet");
    ask(true);
    g_phase = Out;
    g_told = 0;
    logf("sounds: %u sounds of people and machines are to be left out; %d zones play now", unsigned(std::size(kQuiet)), playing());
}
static void tick(bool on, double now, double since) {
    if (on) {
        if (!rules()) return out(now);
        if (round()) return;
        if (now - since > 20 && now - g_told > 60) { g_told = now; logf("sounds: %u times one was left out, %u let through; %d zones play now", unsigned(g_rules[4]), unsigned(g_rules[5]), playing()); }
        return;
    }
    if (g_phase == Rest && rules() && g_rules[2]) { ask(false); g_phase = Out; logf("sounds: every sound may play again (%u times one was left out, %u let through)", unsigned(g_rules[4]), unsigned(g_rules[5])); }
    if (g_phase != Rest) { round(); return; }
    back(now);
}
static bool busy() { return g_phase != Rest || (rules() && g_rules[2]) || (list() && (g_list->off || g_note)); }  // while the world is not empty: is there something to give back?
}  // namespace sounds
