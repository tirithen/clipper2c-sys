#include <clipper2/clipper.h>

#include "clipper2/clipper.core.h"
#include "conv.h"
#include "guards.h"
#include "types.h"
#include <clipper2c.h>
#include <climits>
#include <cmath>
#include <stdint.h>

using namespace Clipper2Lib;

namespace {
inline bool rect64_scale_safe(const Rect64 &r, double scale) {
  using clipper2c_guards::double_fits_i64;
  return std::isfinite(scale) &&
         double_fits_i64(static_cast<double>(r.left) * scale) &&
         double_fits_i64(static_cast<double>(r.top) * scale) &&
         double_fits_i64(static_cast<double>(r.right) * scale) &&
         double_fits_i64(static_cast<double>(r.bottom) * scale);
}

inline int64_t saturating_sub_i64(int64_t a, int64_t b) {
  if (b < 0 && a > INT64_MAX + b) {
    return INT64_MAX;
  }
  if (b > 0 && a < INT64_MIN + b) {
    return INT64_MIN;
  }
  return a - b;
}

inline int64_t midpoint_i64(int64_t a, int64_t b) {
  if ((a < 0) != (b < 0)) {
    return (a + b) / 2;
  }
  return (a / 2) + (b / 2) + ((a % 2) + (b % 2)) / 2;
}
} // namespace

#ifdef __cplusplus
extern "C" {
#endif

// Constructors

ClipperRect64 *clipper_rect64(void *mem, int64_t left, int64_t top,
                              int64_t right, int64_t bottom) {
  return emplace_c<Rect64>(mem, left, top, right, bottom);
}

ClipperRectD *clipper_rectd(void *mem, double left, double top, double right,
                            double bottom) {
  return emplace_c<RectD>(mem, left, top, right, bottom);
}

// Rect64 methods

int64_t clipper_rect64_width(ClipperRect64 *r) {
  return saturating_sub_i64(from_c(r)->right, from_c(r)->left);
}

int64_t clipper_rect64_height(ClipperRect64 *r) {
  return saturating_sub_i64(from_c(r)->bottom, from_c(r)->top);
}

ClipperPoint64 clipper_rect64_midpoint(ClipperRect64 *r) {
  const auto &rect = *from_c(r);
  return {midpoint_i64(rect.left, rect.right),
          midpoint_i64(rect.top, rect.bottom)};
}

ClipperPath64 *clipper_rect64_as_path(void *mem, ClipperRect64 *r) {
  return emplace_c_with<Path64>(mem, [&] { return from_c(r)->AsPath(); });
}

int clipper_rect64_contains_pt(ClipperRect64 *r, ClipperPoint64 pt) {
  return from_c(r)->Contains(from_c(pt));
}

int clipper_rect64_contains_rect(ClipperRect64 *a, ClipperRect64 *b) {
  return from_c(a)->Contains(*from_c(b));
}

void clipper_rect64_scale_mut(ClipperRect64 *r, double scale) {
  if (!rect64_scale_safe(*from_c(r), scale)) {
    return;
  }
  from_c(r)->Scale(scale);
}

ClipperRect64 *clipper_rect64_scale(void *mem, ClipperRect64 *r, double scale) {
  return emplace_c_with<Rect64>(mem, [&] {
    Rect64 scaled(*from_c(r));
    if (rect64_scale_safe(scaled, scale)) {
      scaled.Scale(scale);
    }
    return scaled;
  });
}

int clipper_rect64_is_empty(ClipperRect64 *r) { return from_c(r)->IsEmpty(); }

int clipper_rect64_intersects(ClipperRect64 *a, ClipperRect64 *b) {
  return from_c(a)->Intersects(*from_c(b));
}

// RectD methods

double clipper_rectd_width(ClipperRectD *r) { return from_c(r)->Width(); }

double clipper_rectd_height(ClipperRectD *r) { return from_c(r)->Height(); }

ClipperPointD clipper_rectd_midpoint(ClipperRectD *r) {
  return to_c(PointD(from_c(r)->MidPoint()));
}

ClipperPathD *clipper_rectd_as_path(void *mem, ClipperRectD *r) {
  return emplace_c_with<PathD>(mem, [&] { return from_c(r)->AsPath(); });
}

int clipper_rectd_contains_pt(ClipperRectD *r, ClipperPointD pt) {
  return from_c(r)->Contains(from_c(pt));
}

int clipper_rectd_contains_rect(ClipperRectD *a, ClipperRectD *b) {
  return from_c(a)->Contains(*from_c(b));
}

void clipper_rectd_scale_mut(ClipperRectD *r, double scale) {
  from_c(r)->Scale(scale);
}

ClipperRectD *clipper_rectd_scale(void *mem, ClipperRectD *r, double scale) {
  return emplace_c_with<RectD>(mem, [&] {
    RectD scaled(*from_c(r));
    scaled.Scale(scale);
    return scaled;
  });
}

int clipper_rectd_is_empty(ClipperRectD *r) { return from_c(r)->IsEmpty(); }

int clipper_rectd_intersects(ClipperRectD *a, ClipperRectD *b) {
  return from_c(a)->Intersects(*from_c(b));
}

// Conversion (to C)

struct ClipperRect64 clipper_rect64_to_struct(ClipperRect64 *rect) {
  const auto &r = *from_c(rect);
  return {r.left, r.top, r.right, r.bottom};
}

struct ClipperRectD clipper_rectd_to_struct(ClipperRectD *rect) {
  const auto &r = *from_c(rect);
  return {r.left, r.top, r.right, r.bottom};
}

#ifdef __cplusplus
}
#endif
