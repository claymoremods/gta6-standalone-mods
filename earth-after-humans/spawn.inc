// spawn.inc: making a person and giving him a gun. Taken from Occupied (canadian_army.cpp, "the game, async calls"), tried in the game there.
namespace id { constexpr uint64_t CREATE_PED = 0x84FAC91ED5FE7B56ull, GIVE_ITEM = 0xF6B90B9A3B4F8493ull; }
namespace spawn {
constexpr uint32_t kBuild = 1794606036u;
constexpr uint64_t kPin = 0x381A110, kUnpin = 0x205D410;
constexpr uint64_t kVehicleTask = 0xB160382E3F59FF92ull, kPedTask = 0x50C400F33D4A0D55ull;
constexpr int kCreateFrames = 300, kGiveFrames = 90;

uint64_t g_lo = 0, g_hi = 0;
int g_slot = -1;

uint64_t g_block[64][2];
int g_blocks = 0;
long g_asked = 0;  // questions to Windows
bool g_survey = false;
bool readable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    // Each question to Windows takes about a tenth of a millisecond in the game's huge blocks of memory (log of 2026-12-24: a look at 37 pieces of clothing took 11 to 20 ms). So
    // one answer counts for the whole block, and while a Survey lasts (never over a wait) it is remembered.
    for (uint64_t q = p; q < p + n;) {
        uint64_t end = 0;
        for (int i = 0; i < g_blocks && !end; ++i) if (q >= g_block[i][0] && q < g_block[i][1]) end = g_block[i][1];
        if (!end) {
            MEMORY_BASIC_INFORMATION mi;
            ++g_asked;
            if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE)) return false;
            end = reinterpret_cast<uint64_t>(mi.BaseAddress) + mi.RegionSize;
            if (end <= q) return false;
            if (g_survey && g_blocks < int(std::size(g_block))) { g_block[g_blocks][0] = reinterpret_cast<uint64_t>(mi.BaseAddress); g_block[g_blocks++][1] = end; }
        }
        q = end;
    }
    return true;
}
struct Survey { Survey() { g_survey = true; g_blocks = 0; } ~Survey() { g_survey = false; g_blocks = 0; } };
uint64_t rd64(uint64_t p) { return readable(p, 8) ? *reinterpret_cast<uint64_t*>(p) : 0; }
uint32_t rd32(uint64_t p) { return readable(p, 4) ? *reinterpret_cast<uint32_t*>(p) : 0; }
bool inImage(uint64_t p) { return p >= g_lo && p < g_hi; }

bool ready() {
    if (g_hi) return true;
    if (getGameVersion() != kBuild) return false;
    const uint64_t base = reinterpret_cast<uint64_t>(getGameBase());
    if (!readable(base, 0x400)) return false;
    const uint32_t size = rd32(base + rd32(base + 0x3C) + 0x18 + 0x38);
    if (!size) return false;
    g_lo = base;
    g_hi = base + size;
    return true;
}
uint64_t blockAt(int slot) { return rd64(__readgsqword(0x58) + uint64_t(slot) * 8); }  // asked each time: fibers may change thread at a wait
uint64_t programVia(int slot) {
    const uint64_t blk = blockAt(slot), ctx = blk ? rd64(blk + 0x1478) : 0, vt = ctx ? rd64(ctx) : 0;
    const uint64_t f = vt && inImage(vt) ? rd64(vt + 0x20) : 0;
    if (!f || !inImage(f)) return 0;
    const uint64_t prog = reinterpret_cast<uint64_t (*)(uint64_t)>(f)(ctx);
    const uint32_t count = prog ? rd32(prog + 0x144) : 0;
    return count > 0 && count <= 64 && readable(rd64(prog + 0x148), 24) ? prog : 0;
}
uint64_t program() {
    if (g_slot >= 0)
        if (const uint64_t p = programVia(g_slot)) return p;
    for (int k = 0; k < 128; ++k)
        if (const uint64_t p = programVia(k)) { g_slot = k; return p; }
    return 0;
}
// Found once, then only checked: the search through all records took 30 to 60 ms, for every soldier made and every gun given (her test of 2026-12-24 11:41: "job part 57.4 ms", no call to the game in it)
struct Known { uint64_t prog = 0, type = 0, entry = 0, recs = 0, at = 0; uint32_t base = 0, token = 0; } g_token[4];
int g_nextToken = 0;
long g_searches = 0;
uint32_t tokenFor(uint64_t prog, uint64_t type) {
    for (const Known& k : g_token)
        if (k.token && k.prog == prog && k.type == type && rd64(rd64(k.entry) + 0x30) == k.recs && rd32(k.entry + 0x10) == k.base && rd64(k.at) == type) return k.token;
    ++g_searches;
    const uint64_t tab = rd64(prog + 0x148);
    const uint32_t count = rd32(prog + 0x144);
    for (uint32_t i = 0; i < count && i < 64; ++i) {
        const uint64_t e = tab + i * 24ull;
        if (!readable(e, 24)) break;
        const uint64_t recs = rd64(rd64(e) + 0x30);
        const uint32_t base = rd32(e + 0x10), end = rd32(e + 0x14);
        if (!recs || end <= base || end - base > 200000) continue;
        for (uint32_t first = base; first < end; first += 1024) {
            const uint32_t n = std::min<uint32_t>(1024, end - first);
            const uint64_t blk = recs + uint64_t(first - base) * 136;
            if (!readable(blk, size_t(n) * 136)) break;
            for (uint32_t t = 0; t < n; ++t)
                if (const uint64_t at = blk + uint64_t(t) * 136 + 0x10; *reinterpret_cast<uint64_t*>(at) == type) {
                    for (Known& k : g_token) if (k.type == type) k = {};
                    g_token[g_nextToken++ % 4] = {prog, type, e, recs, at, base, first + t};
                    return first + t;
                }
        }
    }
    return 0;
}
uint64_t whereIs(uint32_t handle) {  // the game moves its objects: ask each time
    const uint64_t blk = blockAt(g_slot), heap = blk ? rd64(blk + 0x1470) : 0, slots = heap ? rd64(heap + 0x1610) : 0;
    const uint32_t stride = heap ? rd32(heap + 0x161C) : 0;
    return slots && stride ? rd64(slots + uint64_t((handle >> 4) & 0xFFFFFF) * stride) & 0x00FFFFFFFFFFFFFFull : 0;
}

// Waits for a task: 5 done, above 5 the game said no, 0 still running when the time was up. A task that isn't done stays pinned:
// letting go of a running one damaged the game's memory in ViceHook's tests.
struct Pinned { uint64_t holder[4] = {}; };  // never moved while the game knows it
bool begin(Pinned& p, uint64_t task) {
    if (!readable(task, 0x40)) return false;
    reinterpret_cast<void (*)(void*, void*)>(g_lo + kPin)(p.holder, reinterpret_cast<void*>(task));
    return uint32_t(p.holder[0]) != 0;
}
int poll(Pinned& p, Entity* out) {
    const uint64_t at = whereIs(uint32_t(p.holder[0]));
    if (!at || !readable(at, 0x40)) return 0;
    const uint64_t* q = reinterpret_cast<const uint64_t*>(at);
    const int st = int((q[2] >> 16) & 0xFF);
    if (st != 5) return st > 5 ? st : 0;
    const uint64_t err = q[4];
    const Entity e{q[5], q[6]};
    reinterpret_cast<void (*)(void*, void*)>(g_lo + kUnpin)(p.holder, nullptr);
    if (out) *out = err ? Entity{} : e;
    return 5;
}
int finish(uint64_t task, int frames, Entity* out) {
    Pinned* const p = new Pinned;  // not on the stack, and never given back while the game may still write to it
    if (!begin(*p, task)) { delete p; return -1; }
    for (int f = 0; f < frames; ++f) {
        if (const int st = poll(*p, out)) { if (st == 5) delete p; return st; }
        WAIT(0);
    }
    return 0;
}


Entity ped(uint64_t model, Vector3 pos, float heading, int* status) {
    *status = -1;
    room::wait(room::plenty, 300);
    if (!g_api || !ready()) return {};
    if (!room::any()) { *status = -4; return {}; }
    if (room::people() <= room::kForTheGame) { *status = -3; return {}; }  // no place left: the game would not answer. And with all 150 taken it ended itself (test of 2026-12-24 12:37, 145 of ours)
    const uint64_t prog = program();
    const uint32_t token = prog ? tokenFor(prog, kPedTask) : 0;
    if (!token) return {};
    uint64_t cells[14] = {model, 0, 0, 0, 1, 0, 1, 0, 0, uint32_t(-15793149), 1, 0, 0, token};
    memcpy(&cells[1], &pos, 16);
    memcpy(&cells[3], &heading, 4);
    nativeInit(id::CREATE_PED);
    for (const uint64_t c : cells) nativePush64(c);
    Entity e;
    *status = finish(room::call(id::CREATE_PED)[0], kCreateFrames, &e);
    return e;
}

// replace: false only where there is a free place, else also take the place of one of that kind (removed, not dropped).
uint64_t ask(const Entity& p, uint32_t weapon, bool replace) {  // the task; 0: it can't be asked
    if (!ready()) return 0;
    const uint64_t prog = program();
    const uint32_t token = prog ? tokenFor(prog, kVehicleTask) : 0;
    if (!token) return 0;
    const uint64_t item[6] = {0, 0, weapon, 1ull | (0xFFFFFFFFull << 32), 0xE4DF46D5ull << 32, replace ? 1ull | (2ull << 32) : 0ull};
    nativeInit(id::GIVE_ITEM);
    nativePush64(p.a);
    nativePush64(p.b);
    for (const uint64_t c : item) nativePush64(c);
    nativePush64(0);
    nativePush64(token);
    return room::call(id::GIVE_ITEM)[0];
}
int give(const Entity& p, uint32_t weapon, bool replace) {
    const uint64_t task = ask(p, weapon, replace);
    return task ? finish(task, kGiveFrames, nullptr) : -1;
}
}  // namespace spawn
