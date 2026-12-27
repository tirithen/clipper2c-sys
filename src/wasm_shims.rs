use core::ffi::c_void;
use core::ptr;
use std::alloc::{Layout, alloc, dealloc};

#[repr(C)]
struct Header {
    base: *mut u8,
    total_size: usize,
    payload_size: usize,
    align: usize,
}

const MIN_ALIGN: usize = 16;

// Compile-time check: header always fits inside the minimum padding.
const _: () = assert!(core::mem::size_of::<Header>() <= MIN_ALIGN);

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_alloc(size: usize, align: usize) -> *mut c_void {
    let align = align.max(MIN_ALIGN);
    if !align.is_power_of_two() {
        return ptr::null_mut();
    }
    let header_pad = align;
    let Some(total_size) = size.checked_add(header_pad) else {
        return ptr::null_mut();
    };
    let Ok(layout) = Layout::from_size_align(total_size, align) else {
        return ptr::null_mut();
    };
    // SAFETY: `total_size >= header_pad >= 16 > 0` and `layout` is valid.
    let base = unsafe { alloc(layout) };
    if base.is_null() {
        return ptr::null_mut();
    }
    // SAFETY: `base` owns at least `header_pad + size` bytes, `header_pad >=
    // size_of::<Header>()`, and `header_pad` is a multiple of `align_of::<Header>()`
    // because `align >= MIN_ALIGN >= align_of::<Header>()` is a power of two.
    unsafe {
        let user_ptr = base.add(header_pad);
        let header_ptr = user_ptr.cast::<Header>().sub(1);
        header_ptr.write(Header {
            base,
            total_size,
            payload_size: size,
            align,
        });
        user_ptr.cast()
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_dealloc(ptr: *mut c_void) {
    if ptr.is_null() {
        return;
    }
    // SAFETY: `ptr` was returned by `clipper2c_wasm_alloc`, so a valid `Header`
    // initialized with the exact allocation `Layout` sits immediately before it.
    unsafe {
        let header = ptr.cast::<Header>().sub(1).read();
        let layout = Layout::from_size_align_unchecked(header.total_size, header.align);
        dealloc(header.base, layout);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_calloc(nmemb: usize, size: usize) -> *mut c_void {
    let Some(total) = nmemb.checked_mul(size) else {
        return ptr::null_mut();
    };
    let ptr = clipper2c_wasm_alloc(total, MIN_ALIGN);
    if !ptr.is_null() && total > 0 {
        // SAFETY: `ptr` is uniquely owned and valid for `total` bytes.
        unsafe {
            ptr::write_bytes(ptr.cast::<u8>(), 0, total);
        }
    }
    ptr
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_realloc(ptr: *mut c_void, new_size: usize) -> *mut c_void {
    if ptr.is_null() {
        return clipper2c_wasm_alloc(new_size, MIN_ALIGN);
    }
    if new_size == 0 {
        clipper2c_wasm_dealloc(ptr);
        return ptr::null_mut();
    }
    // SAFETY: `ptr` was returned by `clipper2c_wasm_alloc`, so reading the
    // preceding `Header` yields its exact payload size and alignment.
    let old = unsafe { ptr.cast::<Header>().sub(1).read() };
    let new_ptr = clipper2c_wasm_alloc(new_size, old.align);
    if new_ptr.is_null() {
        return ptr::null_mut();
    }
    let copy_len = old.payload_size.min(new_size);
    if copy_len > 0 {
        // SAFETY: `ptr` and `new_ptr` are distinct valid allocations of at least
        // `copy_len` bytes each.
        unsafe {
            ptr::copy_nonoverlapping(ptr.cast::<u8>(), new_ptr.cast::<u8>(), copy_len);
        }
    }
    clipper2c_wasm_dealloc(ptr);
    new_ptr
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_acos(x: f64) -> f64 {
    libm::acos(x)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_asin(x: f64) -> f64 {
    libm::asin(x)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_atan2(y: f64, x: f64) -> f64 {
    libm::atan2(y, x)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_cos(x: f64) -> f64 {
    libm::cos(x)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_fmod(x: f64, y: f64) -> f64 {
    libm::fmod(x, y)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_hypot(x: f64, y: f64) -> f64 {
    libm::hypot(x, y)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_ilogb(x: f64) -> i32 {
    libm::ilogb(x)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_ldexp(x: f64, exp: i32) -> f64 {
    libm::ldexp(x, exp)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_pow(x: f64, y: f64) -> f64 {
    libm::pow(x, y)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_round(x: f64) -> f64 {
    libm::round(x)
}

#[unsafe(no_mangle)]
pub extern "C" fn clipper2c_wasm_sin(x: f64) -> f64 {
    libm::sin(x)
}
