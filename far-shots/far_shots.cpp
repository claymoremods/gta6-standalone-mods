// FarShots.asi: people a long way off take damage (an add-on for the mod menu). Clare, 2026-12-23: "i still want them to fix things if they can you know?" (Rockstar's line: attacks did no damage from a long distance).
//   The game keeps people on the street in a simple state until it has a reason to make them real; simple people have no damage part, a hit on them is thrown away without a word (1AC9120, component 15h, states 2 to 4).
//   With a scoped gun in hand it asks, for everybody within 4 degrees of the view, "can one see him?" (4F92990), and then forgets the answer if he is past about 250 to 300 m x zoom (4F92773).
//   Cure: whoever the game itself found visible there is made real, by the game's own way (117BB0), with its own limits (8 a frame, how many people). No damage, range or gun is changed.
// What is changed: ONE jump inside 4F924C0 (4 bytes at 4F925F9) leads through a few lines of ours. The bytes are compared first and put back at the end. No file, no network. Log: mods\ViceHook.log. Bench: run.sh.
#define NOMINMAX
#include "kerosene_addon.h"

#include <windows.h>
#undef far

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace {

constexpr int32_t kBuild = 1794606036;                    // 1.0.2.1
constexpr uint32_t kStamp = 0x6AF783D4;                   // the exe's own time stamp
constexpr uint64_t kWord = 0x4F925F8;                     // 8 bytes on an 8-byte place; the jump's distance is bytes 1 to 4 of them
constexpr uint64_t kAfter = 0x4F925FD, kPlace = 0x4F9276F, kInRange = 0x4F92779, kNo = 0x4F9278E, kSeen = 0x4F92819;
constexpr uint32_t kMagic = 0x31524146;                   // "FAR1"

struct Data { uint32_t magic; volatile uint32_t on; volatile uint32_t count; volatile float far2; volatile uint64_t who; };  // in our page, away from the code
struct Bytes { uint64_t at; int n; uint8_t b[24]; };
const Bytes kThere[] = {
    {0x4F925F3, 5, {0x41, 0x80, 0xFC, 0x01, 0x0F}},       // cmp r12b,1 (does he stand in the picture?), je ...
    {0x4F925FD, 7, {0x41, 0xB7, 0x01, 0x44, 0x88, 0x7E, 0x1D}},
    {0x4F9276F, 24, {0xC6, 0x46, 0x1D, 0x00, 0x41, 0xF6, 0xC5, 0x01, 0x74, 0x15, 0x41, 0xB5, 0x01, 0x83, 0xF8, 0x03, 0x0F, 0x84, 0x78, 0xFE, 0xFF, 0xFF, 0x83, 0xF8}},
    {0x4F9278E, 8, {0x45, 0x31, 0xFF, 0xE9, 0x6E, 0xFE, 0xFF, 0xFF}},
    {0x4F92819, 8, {0x41, 0xB7, 0x02, 0xE9, 0xDF, 0xFD, 0xFF, 0xFF}},
};
const uint8_t kWas[8] = {0x84, 0x72, 0x01, 0x00, 0x00, 0x41, 0xB7, 0x01};  // je 4F9276F, then what follows

const KeroseneApiV1* g_api = nullptr;
bool g_on = true;
const char* g_wrong = nullptr;
uint64_t g_base = 0;
uint8_t* g_page = nullptr;
bool g_in = false;
struct Watch { uint64_t who; uint32_t number; double far_, due; };   // somebody the cure has let through: is he real a second later?
struct { double time = 0, most = 0; uint32_t seen = 0; int real = 0, not_ = 0, lines = 0; Watch w[8] = {}; } s;

void logf(const char* fmt, ...) {
    if (!g_api) return;
    char line[300];
    va_list a;
    va_start(a, fmt);
    vsnprintf(line, sizeof line, fmt, a);
    va_end(a);
    g_api->log(g_api->context, KEROSENE_LOG_INFO, line);
}
bool look(uint64_t at, void* out, size_t n) {
    SIZE_T got = 0;
    return at > 0xFFFF && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), out, n, &got) && got == n;
}
Data* data() { return reinterpret_cast<Data*>(g_page + 0x800); }

// ---- The jump ------------------------------------------------------------------------------------------------------

uint8_t* pageNear(uint64_t at) {                          // within 2 GB, so that a short jump reaches it. Goes from block to block, down and then up
    for (int up = 0; up < 2; ++up)
        for (uint64_t a = at & ~0xFFFFull; a > 0x20000 && (up ? a - at : at - a) < 0x70000000ull + 0x10000;) {
            MEMORY_BASIC_INFORMATION mi;
            if (!VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi)) break;
            uint32_t m = 0;
            if (mi.State == MEM_COMMIT && mi.Protect == PAGE_EXECUTE_READWRITE && mi.RegionSize == 0x1000 && look(a + 0x800, &m, 4) && m == kMagic) return reinterpret_cast<uint8_t*>(a);  // ours, from before the add-ons were loaded anew
            if (mi.State == MEM_FREE)
                if (void* p = VirtualAlloc(reinterpret_cast<void*>(a), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) return static_cast<uint8_t*>(p);
            const uint64_t from = reinterpret_cast<uint64_t>(mi.State == MEM_FREE ? mi.BaseAddress : mi.AllocationBase), to = reinterpret_cast<uint64_t>(mi.BaseAddress) + mi.RegionSize;
            a = mi.State == MEM_FREE ? (up ? a + 0x10000 : a - 0x10000) : up ? (to + 0xFFFF) & ~0xFFFFull : (from - 1) & ~0xFFFFull;
        }
    return nullptr;
}
bool rel(uint8_t* at, uint64_t to) {                      // the 4 bytes at "at" are the last of their instruction
    const int64_t d = int64_t(to) - int64_t(reinterpret_cast<uint64_t>(at) + 4);
    if (d < INT32_MIN || d > INT32_MAX) return false;
    const int32_t v = int32_t(d);
    memcpy(at, &v, 4);
    return true;
}
bool write() {                                            // our lines. On entry: rsi his record, eax 1 not known yet, 2 seen, 3 hidden, r13b in range; rcx is free
    uint8_t* p = g_page;
    bool ok = true;
    const auto put = [&](std::initializer_list<int> b) { for (int x : b) *p++ = uint8_t(x); };
    const auto to = [&](uint64_t t) { ok = rel(p, t) && ok; p += 4; };
    const uint64_t d = reinterpret_cast<uint64_t>(data());
    put({0xC6, 0x46, 0x1D, 0x00});                        // mov byte [rsi+1Dh],0       the game's own line
    put({0x41, 0xF6, 0xC5, 0x01, 0x0F, 0x85}); to(g_base + kInRange);  // in range: on as always
    put({0x83, 0xF8, 0x02, 0x0F, 0x85}); to(g_base + kNo);             // not seen: as always
    put({0x83, 0x3D}); ok = rel(p, d + offsetof(Data, on) - 1) && ok; p += 4; put({0x01, 0x0F, 0x85}); to(g_base + kNo);  // switched off: as always
    put({0x48, 0x8B, 0x0E, 0x48, 0x89, 0x0D}); to(d + offsetof(Data, who));                                             // who and how far, for the log
    put({0x8B, 0x4E, 0x18, 0x89, 0x0D}); to(d + offsetof(Data, far2));
    put({0xF0, 0xFF, 0x05}); to(d + offsetof(Data, count));
    put({0x41, 0xB5, 0x01, 0xE9}); to(g_base + kSeen);                 // the answer counts
    return ok;
}
bool swap(const uint8_t* from, const uint8_t* to) {       // all 8 bytes at once: another thread sees the old jump or the new one, never half of one
    auto* at = reinterpret_cast<volatile LONG64*>(g_base + kWord);
    LONG64 a, b;
    memcpy(&a, from, 8);
    memcpy(&b, to, 8);
    DWORD old = 0, no = 0;
    if (!VirtualProtect(const_cast<LONG64*>(at), 8, PAGE_EXECUTE_READWRITE, &old)) return false;
    const bool done = InterlockedCompareExchange64(at, b, a) == a;
    VirtualProtect(const_cast<LONG64*>(at), 8, old, &no);
    FlushInstructionCache(GetCurrentProcess(), const_cast<LONG64*>(at), 8);
    return done;
}
void ours(uint8_t* w) { memcpy(w, kWas, 8); const int32_t d = int32_t(int64_t(reinterpret_cast<uint64_t>(g_page)) - int64_t(g_base + kAfter)); memcpy(w + 1, &d, 4); }

const char* start() {
    const HMODULE h = GetModuleHandleW(L"ViceHook.dll");
    const auto where = reinterpret_cast<uint64_t (*)()>(GetProcAddress(h, "getGameBase"));
    const auto version = reinterpret_cast<int32_t (*)()>(GetProcAddress(h, "getGameVersion"));
    if (!where || !version || version() != kBuild) return "another version of the game";
    g_base = where();
    uint32_t pe = 0, stamp = 0;
    if (!look(g_base + 0x3C, &pe, 4) || pe > 0x1000 || !look(g_base + pe + 8, &stamp, 4) || stamp != kStamp) return "another version of the game";
    for (const Bytes& t : kThere) {
        uint8_t b[24];
        if (!look(g_base + t.at, b, t.n) || memcmp(b, t.b, t.n)) return "the game's code is not what I know";
    }
    uint8_t now[8];
    if (!look(g_base + kWord, now, 8)) return "the game's code is not what I know";
    if (memcmp(now, kWas, 8)) {                           // is it our own jump, left from before?
        int32_t d;
        memcpy(&d, now + 1, 4);
        const uint64_t page = g_base + kAfter + int64_t(d);
        uint32_t m = 0;
        if (now[0] != kWas[0] || memcmp(now + 5, kWas + 5, 3) || (page & 0xFFF) || !look(page + 0x800, &m, 4) || m != kMagic) return "another mod has changed this place";
        g_page = reinterpret_cast<uint8_t*>(page);
        data()->on = g_on;
        g_in = true;
        return nullptr;
    }
    g_page = pageNear(g_base + kWord);
    if (!g_page) return "no room near the game";
    Data* d = data();
    d->magic = kMagic;
    d->on = g_on;
    d->count = 0;
    d->who = 0;
    if (!write()) return "no room near the game";
    FlushInstructionCache(GetCurrentProcess(), g_page, 0x100);
    uint8_t w[8];
    ours(w);
    if (!swap(kWas, w)) return "the game's code cannot be changed";
    g_in = true;
    return nullptr;
}
void stop() {                                             // the page stays: a thread of the game may just be in it
    if (!g_in) return;
    uint8_t w[8];
    ours(w);
    data()->on = 0;
    if (!swap(w, kWas)) logf("the jump could not be put back; it does nothing now");
    g_in = false;
}

// ---- What it says --------------------------------------------------------------------------------------------------

void KEROSENE_CALL onTick(void*, double dt) {
    if (!g_in) return;
    s.time += dt > 0 && dt < 1 ? dt : 0;
    for (Watch& w : s.w) {
        if (!w.who || s.time < w.due) continue;
        uint32_t number = 0;
        uint16_t state = 0;
        if (look(w.who + 0x9C, &number, 4) && number == w.number && look(w.who + 0xC0, &state, 2)) {
            const bool real = state == 1 || state == 5;
            ++(real ? s.real : s.not_);
            if (real && w.far_ > s.most) s.most = w.far_;
            if (s.lines < 60) { ++s.lines; logf("a person %.0f m away, seen through a scope: %s (state %d after 1 s)", w.far_, real ? "made real, can be hurt now" : "still simple", state); }
        }
        w.who = 0;
    }
    Data* d = data();
    const uint32_t c = d->count;
    if (c == s.seen) return;
    s.seen = c;
    const uint64_t who = d->who;
    const float f = d->far2;
    Watch* room = nullptr;
    for (Watch& w : s.w) { if (w.who == who) return; if (!w.who) room = &w; }
    uint32_t number = 0;
    if (room && look(who + 0x9C, &number, 4)) *room = {who, number, std::isfinite(f) && f > 0 ? sqrt(double(f)) : 0, s.time + 1};
}

void onOn(void*, int32_t v) { g_on = v != 0; if (g_in) data()->on = g_on; logf("%s", g_on ? "on" : "off: as the game came"); }
void showState(void*, char* out, uint32_t cap) { snprintf(out, cap, "%s", g_wrong ? g_wrong : g_on ? "working" : "off"); }
void showCount(void*, char* out, uint32_t cap) { if (s.real) snprintf(out, cap, "%d, the farthest %.0f m", s.real, s.most); else snprintf(out, cap, "none yet"); }

}  // namespace

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 1;
    snprintf(out->id, sizeof out->id, "local.far-shots");
    snprintf(out->name, sizeof out->name, "Far Shots");
    snprintf(out->version, sizeof out->version, "0.2");
    return KEROSENE_OK;
}

KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!KEROSENE_API_HAS(api, item_set_saved)) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    s = {};
    g_in = false;
    g_page = nullptr;
    void* c = api->context;
#ifdef WITH_PAGE  // only for the bench. Clare, 2026-12-23: no menu pages for the fixes ("it just makes so much clutter for me in my mod menu")
    const KeroMenu page = api->menu_create(c, "Far Shots");
    const KeroItem on = api->add_toggle(c, page, "Far People Can Be Hurt", "With a scoped gun: people you see through it, farther than about 250 m, take damage. Off: as the game came.", 1, onOn, nullptr);
    api->item_set_saved(c, on, 1);
    api->add_header(c, page, "Status");
    api->add_info(c, page, "Fix", "Whether it is at work.", showState, nullptr);
    api->add_info(c, page, "People Made Real", "Since the add-on was loaded.", showCount, nullptr);
#endif
    g_wrong = start();
    if (g_wrong) logf("not at work: %s. Nothing changed.", g_wrong); else { s.seen = data()->count; logf("at work%s", g_on ? "" : ", switched off"); }
    api->register_tick(c, onTick, nullptr);
    return KEROSENE_OK;
}

KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {
    if (g_in && s.real + s.not_) logf("%d people made real, %d were not, the farthest %.0f m", s.real, s.not_, s.most);
    stop();
    g_api = nullptr;
}
}
