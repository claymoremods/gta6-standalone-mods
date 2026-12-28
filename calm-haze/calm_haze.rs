// CalmHaze.asi: a calmer heat haze (Clare, 2026-12-23: "its fine, i just need the fix"). The game reads data/effects/heathaze once as it starts and looks at those numbers for every picture; four of them are changed in memory:
// the false motion the haze writes for the upscaler (20 and 3) becomes 0, its strength goes from 0 to .5 instead of .1 to 1. Only when the numbers there are the game's own; put back when the add-on is unloaded. No game function is called.
#![allow(non_snake_case, non_camel_case_types)]
use std::ffi::{c_char, c_void, CString};
use std::sync::atomic::{AtomicU32, AtomicUsize, Ordering::Relaxed};
type HMODULE = *mut c_void;
#[link(name = "kernel32")]
extern "system" { fn GetModuleHandleA(n: *const c_char) -> HMODULE; fn GetProcAddress(h: HMODULE, n: *const c_char) -> *const c_void; }
struct VhApi { scriptRegister: extern "C" fn(HMODULE, extern "C" fn()), scriptUnregister: extern "C" fn(HMODULE), scriptWait: extern "C" fn(u32), getGameVersion: extern "C" fn() -> u32, getGameBase: extern "C" fn() -> *mut c_void, logLine: extern "C" fn(*const c_char) }
static mut VH: Option<VhApi> = None;
static HAZE: AtomicUsize = AtomicUsize::new(0); // where the settings are, once ours are in
const SETTINGS: usize = 0x7659CA0; // build 1.0.2.1
const WARMTH: usize = 0xAB46358; // what the strength follows, 20 to 26
/// Numbers next to ours that must be the game's: history, first layer's distances, the ramp.
const MARKS: [(usize, f32); 7] = [(0x0, 0.7), (0x8, 0.0), (0x10, 100.0), (0x14, 200.0), (0x18, 500.0), (0x160, 20.0), (0x164, 26.0)];
/// Place, the game's, ours.
const CHANGES: [(usize, f32, f32); 4] = [(0x4, 20.0, 0.0), (0xC, 3.0, 0.0), (0x168, 0.1, 0.0), (0x16C, 1.0, 0.5)];

unsafe fn resolve() -> Option<VhApi> {
    let h = GetModuleHandleA(c"ViceHook.dll".as_ptr());
    if h.is_null() { return None; }
    macro_rules! get { ($n:literal) => {{ let p = GetProcAddress(h, concat!($n, "\0").as_ptr() as *const c_char); if p.is_null() { return None } std::mem::transmute(p) }}; }
    Some(VhApi { scriptRegister: get!("scriptRegister"), scriptUnregister: get!("scriptUnregister"), scriptWait: get!("scriptWait"), getGameVersion: get!("getGameVersion"), getGameBase: get!("getGameBase"), logLine: get!("logLine") })
}
fn log(vh: &VhApi, m: &str) { if let Ok(c) = CString::new(format!("[CalmHaze] {m}")) { (vh.logLine)(c.as_ptr()); } }
unsafe fn cell(at: usize) -> &'static AtomicU32 { &*(at as *const AtomicU32) }
unsafe fn read(at: usize) -> f32 { f32::from_bits(cell(at).load(Relaxed)) }
unsafe fn all(s: usize, f: impl Fn(usize) -> (usize, f32), n: usize) -> bool { (0..n).all(|i| { let (o, v) = f(i); read(s + o).to_bits() == v.to_bits() }) }
unsafe fn marks(s: usize) -> bool { all(s, |i| MARKS[i], MARKS.len()) }
unsafe fn games(s: usize) -> bool { all(s, |i| (CHANGES[i].0, CHANGES[i].1), CHANGES.len()) }
unsafe fn ours(s: usize) -> bool { all(s, |i| (CHANGES[i].0, CHANGES[i].2), CHANGES.len()) }
unsafe fn numbers(s: usize) -> String { CHANGES.iter().map(|c| format!("{}", read(s + c.0))).collect::<Vec<_>>().join(" ") }

extern "C" fn script_main() {
    unsafe {
        let Some(vh) = (&raw const VH).as_ref().and_then(|o| o.as_ref()) else { return };
        if (vh.getGameVersion)() != 1_794_606_036 { log(vh, "this game build is not known: nothing changed"); return; } // 1.0.2.1
        let base = (vh.getGameBase)() as usize;
        if base == 0 { log(vh, "no game found: nothing changed"); return; }
        let s = base + SETTINGS;
        let (mut waited, mut strange, mut minutes) = (0u32, false, 0u32);
        loop {
            if marks(s) && games(s) {
                for c in CHANGES { cell(s + c.0).store(c.2.to_bits(), Relaxed); }
                HAZE.store(s, Relaxed); strange = false;
                log(vh, &format!("in: the four numbers are now {} (were 20 3 0.1 1)", numbers(s)));
            } else if marks(s) && ours(s) {
                HAZE.store(s, Relaxed);
                if waited % 60 == 0 && minutes < 30 { minutes += 1; log(vh, &format!("still in; warmth {:.1}", read(base + WARMTH))); }
            } else if waited >= 60 && !strange {
                strange = true; HAZE.store(0, Relaxed);
                log(vh, &format!("other numbers are there ({}): left alone", numbers(s)));
            }
            waited += 1;
            (vh.scriptWait)(1000);
        }
    }
}
#[no_mangle]
pub extern "system" fn DllMain(h: HMODULE, reason: u32, closing: *mut c_void) -> i32 {
    unsafe {
        if reason == 1 { if let Some(vh) = resolve() { let reg = vh.scriptRegister; VH = Some(vh); reg(h, script_main); } }
        else if reason == 0 && closing.is_null() { if let Some(vh) = (&raw const VH).as_ref().and_then(|o| o.as_ref()) {
            (vh.scriptUnregister)(h);
            let s = HAZE.swap(0, Relaxed);
            if s != 0 && marks(s) && ours(s) { for c in CHANGES { cell(s + c.0).store(c.1.to_bits(), Relaxed); } log(vh, "out: the game's own numbers are back"); }
        } }
    }
    1
}
