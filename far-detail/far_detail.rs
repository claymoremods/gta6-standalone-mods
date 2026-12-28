// FarDetail.asi (2026-12-23): plants, rocks and tagged objects keep their detail farther out. The game fills a table of detail distances once, as it starts (game+5EFEEE0): one column for a Series S, one for the bigger
// consoles. Vodka is a Series S to the game. This moves the twelve cut numbers from the Series S column towards the Series X one: `strength` in FarDetail.ini, 0 to 100, read again every 5 s while she plays.
// It moves slowly (all the way takes 10 s), steps back by itself while the game's streaming memory is nearly full, and puts the Series S column back when it is unloaded. No game code is changed, no game function called.
#![allow(non_snake_case, non_camel_case_types)]
use std::ffi::{c_char, c_void, CString};
use std::sync::atomic::{AtomicBool, AtomicU32, AtomicU64, AtomicUsize, Ordering::Relaxed};
type HMODULE = *mut c_void;
#[link(name = "kernel32")]
extern "system" { fn GetModuleHandleA(n: *const c_char) -> HMODULE; fn GetProcAddress(h: HMODULE, n: *const c_char) -> *const c_void; fn GetModuleFileNameW(h: HMODULE, p: *mut u16, n: u32) -> u32; }
struct VhApi { scriptRegister: extern "C" fn(HMODULE, extern "C" fn()), scriptUnregister: extern "C" fn(HMODULE), scriptWait: extern "C" fn(u32), getGameVersion: extern "C" fn() -> u32, getGameBase: extern "C" fn() -> *mut c_void, logLine: extern "C" fn(*const c_char) }
static mut VH: Option<VhApi> = None;
static ME: AtomicUsize = AtomicUsize::new(0);
static TABLE: AtomicUsize = AtomicUsize::new(0); // where the table is, once ours is in
static NOW: AtomicU32 = AtomicU32::new(0); // thousandths of the way to the Series X column that stand in the table
static STOP: AtomicBool = AtomicBool::new(false);
const T: usize = 0xA15E080; // build 1.0.2.1
const USED: usize = 0x98D26D8; // the game's streaming memory: in use, and its limit (bytes)
const LIMIT: usize = 0x9C3E060;
/// Place in the table, Series S, Series X. As the game writes them (table.py reads both columns out of its code).
const CUT: [(usize, f32, f32); 12] = [
    (0x10, 0.5, 0.8), // batches of one thing: plants, rocks
    (0x48, 0.3, 0.5), (0x4C, 0.6, 0.8), (0x50, 0.4, 0.8), (0x54, 0.4, 0.8), (0x58, 0.4, 0.8), (0x5C, 0.8, 0.9), // objects of class 4: full model, simple one, far ones
    (0x64, 0.7, 0.8), (0x68, 0.5, 0.6), (0x70, 0.4, 0.5), (0x74, 0.4, 0.85), (0x78, 0.7, 0.8), // class 5
];
/// Neighbours that are the same for every console.
const SAME: [(usize, f32); 8] = [(0x0, 1.0), (0x8, 1.0), (0x14, 1.0), (0x20, 1.0), (0x44, 1.0), (0x60, 1.0), (0x6C, 0.5), (0x7C, 1.0)];
const STEP: u32 = 25; // thousandths a tick of a quarter second
const TICK: u32 = 250;

unsafe fn resolve() -> Option<VhApi> {
    let h = GetModuleHandleA(c"ViceHook.dll".as_ptr());
    if h.is_null() { return None; }
    macro_rules! get { ($n:literal) => {{ let p = GetProcAddress(h, concat!($n, "\0").as_ptr() as *const c_char); if p.is_null() { return None } std::mem::transmute(p) }}; }
    Some(VhApi { scriptRegister: get!("scriptRegister"), scriptUnregister: get!("scriptUnregister"), scriptWait: get!("scriptWait"), getGameVersion: get!("getGameVersion"), getGameBase: get!("getGameBase"), logLine: get!("logLine") })
}
fn log(vh: &VhApi, m: &str) { if let Ok(c) = CString::new(format!("[FarDetail] {m}")) { (vh.logLine)(c.as_ptr()); } }
unsafe fn cell(at: usize) -> &'static AtomicU32 { &*(at as *const AtomicU32) }
unsafe fn bytes(at: usize) -> u64 { (*(at as *const AtomicU64)).load(Relaxed) }
fn mix(c: &(usize, f32, f32), k: u32) -> f32 { if k == 0 { c.1 } else if k >= 1000 { c.2 } else { c.1 + (c.2 - c.1) * k as f32 / 1000.0 } }
unsafe fn stands(t: usize, k: u32) -> bool { CUT.iter().all(|c| cell(t + c.0).load(Relaxed) == mix(c, k).to_bits()) && SAME.iter().all(|c| cell(t + c.0).load(Relaxed) == c.1.to_bits()) }
unsafe fn put(t: usize, k: u32) { for c in &CUT { cell(t + c.0).store(mix(c, k).to_bits(), Relaxed); } NOW.store(k, Relaxed); }
/// `strength` in the file beside the add-on, in thousandths. None: no file, or no number in it.
fn strength() -> Option<u32> {
    let mut b = [0u16; 1024];
    let n = unsafe { GetModuleFileNameW(ME.load(Relaxed) as HMODULE, b.as_mut_ptr(), 1024) } as usize;
    if n == 0 || n >= 1024 { return None; }
    let text = std::fs::read_to_string(std::path::PathBuf::from(String::from_utf16_lossy(&b[..n])).with_extension("ini")).ok()?;
    text.lines().filter_map(|l| l.split_once('=')).find(|(k, _)| k.trim().eq_ignore_ascii_case("strength")).and_then(|(_, v)| v.trim().trim_end_matches('%').trim().parse::<f32>().ok()).filter(|v| v.is_finite()).map(|v| (v.clamp(0.0, 100.0) * 10.0) as u32)
}

extern "C" fn script_main() {
    unsafe {
        let Some(vh) = (&raw const VH).as_ref().and_then(|o| o.as_ref()) else { return };
        if (vh.getGameVersion)() != 1_794_606_036 { log(vh, "this game build is not known: nothing changed"); return; } // 1.0.2.1
        let base = (vh.getGameBase)() as usize;
        if base == 0 { log(vh, "no game found: nothing changed"); return; }
        let t = base + T;
        let (mut n, mut asked, mut ease, mut calm, mut full, mut lines, mut most) = (0u32, strength().unwrap_or(500), 1000u32, 0u32, 0u32, 0u32, 0u64);
        // The game fills the table before any add-on runs; wait a minute all the same.
        while !stands(t, 0) {
            if n >= 240 || STOP.load(Relaxed) { log(vh, "the Series S numbers are not there: left alone"); return; }
            n += 1; (vh.scriptWait)(TICK);
        }
        TABLE.store(t, Relaxed);
        log(vh, &format!("in: strength {}, the game's Series S distances were there", asked / 10));
        n = 0;
        loop {
            let k = NOW.load(Relaxed);
            if !stands(t, k) { TABLE.store(0, Relaxed); log(vh, "somebody else changed the table: left alone from now on"); return; }
            if n % 20 == 19 { if let Some(s) = strength() { if s != asked { asked = s; log(vh, &format!("strength {} now", s / 10)); } } }
            let (used, limit) = (bytes(base + USED), bytes(base + LIMIT));
            most = most.max(used);
            // Above 93% of the game's own limit: back, a step a tick. Forward again only after a minute under 86%.
            if limit != 0 && used > limit / 100 * 93 {
                if ease == 1000 { full += 1; if full <= 20 { log(vh, &format!("streaming memory {} of {} MB: stepping back", used >> 20, limit >> 20)); } }
                ease = ease.saturating_sub(STEP); calm = 0;
            } else if limit == 0 || used < limit / 100 * 86 { calm += 1; if calm > 240 { ease = (ease + STEP).min(1000); } } else { calm = 0; }
            let want = asked * ease / 1000;
            let next = if want > k { (k + STEP).min(want) } else { k.saturating_sub(STEP).max(want) };
            if next != k { put(t, next); }
            if n % 240 == 40 && lines < 90 { lines += 1; log(vh, &format!("now {}% of the way; streaming memory {} of {} MB, most so far {}; stepped back {} times", next / 10, used >> 20, limit >> 20, most >> 20, full)); }
            n = n.wrapping_add(1);
            (vh.scriptWait)(TICK);
        }
    }
}
#[no_mangle]
pub extern "system" fn DllMain(h: HMODULE, reason: u32, closing: *mut c_void) -> i32 {
    unsafe {
        if reason == 1 { ME.store(h as usize, Relaxed); if let Some(vh) = resolve() { let reg = vh.scriptRegister; VH = Some(vh); reg(h, script_main); } }
        else if reason == 0 && closing.is_null() { if let Some(vh) = (&raw const VH).as_ref().and_then(|o| o.as_ref()) {
            STOP.store(true, Relaxed);
            (vh.scriptUnregister)(h);
            let t = TABLE.swap(0, Relaxed);
            if t != 0 && stands(t, NOW.load(Relaxed)) { put(t, 0); log(vh, "out: the Series S distances are back"); }
        } }
    }
    1
}
