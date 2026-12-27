// Weak C++ and C runtime shims for `wasm32-unknown-unknown`.
//
// Clipper2 C++ is compiled with `-fno-exceptions -fno-rtti` against WASI SDK
// libc++ headers, and only requires a small set of allocation, abort, and libm
// symbols at link time. Routing them through Rust's global allocator and `libm`
// lets standard `cargo build --target wasm32-unknown-unknown` produce a single
// self-contained `.wasm` module with zero `wasi_snapshot_preview1` imports.
//
// Every definition is weak so downstream crates that link another C/C++ runtime
// override these transparently without duplicate-symbol errors.

#include <cstddef>
#include <new>

#if __has_include(<__verbose_abort>)
#include <__verbose_abort>
#endif

extern "C" {
void *clipper2c_wasm_alloc(std::size_t size, std::size_t align);
void *clipper2c_wasm_calloc(std::size_t nmemb, std::size_t size);
void *clipper2c_wasm_realloc(void *ptr, std::size_t new_size);
void clipper2c_wasm_dealloc(void *ptr);

double clipper2c_wasm_acos(double x);
double clipper2c_wasm_asin(double x);
double clipper2c_wasm_atan2(double y, double x);
double clipper2c_wasm_cos(double x);
double clipper2c_wasm_fmod(double x, double y);
double clipper2c_wasm_hypot(double x, double y);
int clipper2c_wasm_ilogb(double x);
double clipper2c_wasm_ldexp(double x, int exp);
double clipper2c_wasm_pow(double x, double y);
double clipper2c_wasm_round(double x);
double clipper2c_wasm_sin(double x);
}

namespace std {
__attribute__((weak)) const nothrow_t nothrow{};
}

#ifdef _LIBCPP_BEGIN_NAMESPACE_STD
_LIBCPP_BEGIN_NAMESPACE_STD
_LIBCPP_NORETURN __attribute__((weak)) void
__libcpp_verbose_abort(const char *, ...) {
  __builtin_trap();
}
_LIBCPP_END_NAMESPACE_STD
#endif

__attribute__((weak)) void *operator new(std::size_t size) {
  void *ptr = clipper2c_wasm_alloc(size, alignof(std::max_align_t));
  if (ptr == nullptr) {
    __builtin_trap();
  }
  return ptr;
}

__attribute__((weak)) void *operator new(std::size_t size,
                                         const std::nothrow_t &) noexcept {
  return clipper2c_wasm_alloc(size, alignof(std::max_align_t));
}

__attribute__((weak)) void *operator new[](std::size_t size) {
  void *ptr = clipper2c_wasm_alloc(size, alignof(std::max_align_t));
  if (ptr == nullptr) {
    __builtin_trap();
  }
  return ptr;
}

__attribute__((weak)) void *operator new[](std::size_t size,
                                           const std::nothrow_t &) noexcept {
  return clipper2c_wasm_alloc(size, alignof(std::max_align_t));
}

__attribute__((weak)) void operator delete(void *ptr) noexcept {
  clipper2c_wasm_dealloc(ptr);
}

__attribute__((weak)) void operator delete(void *ptr, std::size_t) noexcept {
  clipper2c_wasm_dealloc(ptr);
}

__attribute__((weak)) void operator delete[](void *ptr) noexcept {
  clipper2c_wasm_dealloc(ptr);
}

__attribute__((weak)) void operator delete[](void *ptr, std::size_t) noexcept {
  clipper2c_wasm_dealloc(ptr);
}

__attribute__((weak)) void *operator new(std::size_t size,
                                         std::align_val_t align) {
  void *ptr = clipper2c_wasm_alloc(size, static_cast<std::size_t>(align));
  if (ptr == nullptr) {
    __builtin_trap();
  }
  return ptr;
}

__attribute__((weak)) void *operator new(std::size_t size,
                                         std::align_val_t align,
                                         const std::nothrow_t &) noexcept {
  return clipper2c_wasm_alloc(size, static_cast<std::size_t>(align));
}

__attribute__((weak)) void *operator new[](std::size_t size,
                                           std::align_val_t align) {
  void *ptr = clipper2c_wasm_alloc(size, static_cast<std::size_t>(align));
  if (ptr == nullptr) {
    __builtin_trap();
  }
  return ptr;
}

__attribute__((weak)) void *operator new[](std::size_t size,
                                           std::align_val_t align,
                                           const std::nothrow_t &) noexcept {
  return clipper2c_wasm_alloc(size, static_cast<std::size_t>(align));
}

__attribute__((weak)) void operator delete(void *ptr,
                                           std::align_val_t) noexcept {
  clipper2c_wasm_dealloc(ptr);
}

__attribute__((weak)) void operator delete(void *ptr, std::size_t,
                                           std::align_val_t) noexcept {
  clipper2c_wasm_dealloc(ptr);
}

__attribute__((weak)) void operator delete[](void *ptr,
                                             std::align_val_t) noexcept {
  clipper2c_wasm_dealloc(ptr);
}

__attribute__((weak)) void operator delete[](void *ptr, std::size_t,
                                             std::align_val_t) noexcept {
  clipper2c_wasm_dealloc(ptr);
}

extern "C" {
__attribute__((weak, noreturn)) void abort(void) { __builtin_trap(); }

__attribute__((weak, noreturn)) void __cxa_pure_virtual(void) {
  __builtin_trap();
}

__attribute__((weak)) void *malloc(std::size_t size) {
  return clipper2c_wasm_alloc(size, alignof(std::max_align_t));
}

__attribute__((weak)) void *calloc(std::size_t nmemb, std::size_t size) {
  return clipper2c_wasm_calloc(nmemb, size);
}

__attribute__((weak)) void *realloc(void *ptr, std::size_t new_size) {
  return clipper2c_wasm_realloc(ptr, new_size);
}

__attribute__((weak)) void free(void *ptr) { clipper2c_wasm_dealloc(ptr); }

__attribute__((weak)) double acos(double x) { return clipper2c_wasm_acos(x); }
__attribute__((weak)) double asin(double x) { return clipper2c_wasm_asin(x); }
__attribute__((weak)) double atan2(double y, double x) {
  return clipper2c_wasm_atan2(y, x);
}
__attribute__((weak)) double cos(double x) { return clipper2c_wasm_cos(x); }
__attribute__((weak)) double fmod(double x, double y) {
  return clipper2c_wasm_fmod(x, y);
}
__attribute__((weak)) double hypot(double x, double y) {
  return clipper2c_wasm_hypot(x, y);
}
__attribute__((weak)) int ilogb(double x) { return clipper2c_wasm_ilogb(x); }
__attribute__((weak)) double ldexp(double x, int exp) {
  return clipper2c_wasm_ldexp(x, exp);
}
__attribute__((weak)) double pow(double x, double y) {
  return clipper2c_wasm_pow(x, y);
}
__attribute__((weak)) double round(double x) { return clipper2c_wasm_round(x); }
__attribute__((weak)) double sin(double x) { return clipper2c_wasm_sin(x); }
}
