#include <clipper2/clipper.h>

#include "clipper2/clipper.core.h"
#include "conv.h"
#include "guards.h"
#include "types.h"
#include <algorithm>
#include <clipper2c.h>
#include <cmath>
#include <stdint.h>

using namespace Clipper2Lib;

namespace {
inline void track_group(ClipperOffsetHandle &h, ClipperJoinType jt,
                        ClipperEndType et, int64_t path_max_abs) {
  if (path_max_abs > h.max_abs_coord) {
    h.max_abs_coord = path_max_abs;
  }
  const double mult = clipper2c_guards::inflate_reach_mult(jt, et);
  if (mult > h.worst_reach_mult) {
    h.worst_reach_mult = mult;
  }
  if (jt == ROUND_JOIN || et == ROUND_END) {
    h.has_round = true;
  }
}
} // namespace

#ifdef __cplusplus
extern "C" {
#endif

// Constructors

ClipperClipperOffset *clipper_clipperoffset(void *mem, double miter_limit,
                                            double arc_tolerance,
                                            int preserve_collinear,
                                            int reverse_solution) {
  return emplace_c<ClipperOffsetHandle>(mem, miter_limit, arc_tolerance,
                                        preserve_collinear, reverse_solution);
}

// Setters / Getters

void clipper_clipperoffset_set_miter_limit(ClipperClipperOffset *c, double l) {
  from_c(c)->inner.MiterLimit(l);
}

void clipper_clipperoffset_set_arc_tolerance(ClipperClipperOffset *c,
                                             double t) {
  from_c(c)->inner.ArcTolerance(t);
}

void clipper_clipperoffset_set_preserve_collinear(ClipperClipperOffset *c,
                                                  int t) {
  from_c(c)->inner.PreserveCollinear(t);
}

void clipper_clipperoffset_set_reverse_solution(ClipperClipperOffset *c,
                                                int t) {
  from_c(c)->inner.ReverseSolution(t);
}

double clipper_clipperoffset_get_miter_limit(ClipperClipperOffset *c) {
  return from_c(c)->inner.MiterLimit();
}

double clipper_clipperoffset_get_arc_tolerance(ClipperClipperOffset *c) {
  return from_c(c)->inner.ArcTolerance();
}

int clipper_clipperoffset_get_preserve_collinear(ClipperClipperOffset *c) {
  return from_c(c)->inner.PreserveCollinear();
}

int clipper_clipperoffset_get_reverse_solution(ClipperClipperOffset *c) {
  return from_c(c)->inner.ReverseSolution();
}

int clipper_clipperoffset_error_code(ClipperClipperOffset *c) {
  return from_c(c)->inner.ErrorCode();
}

void clipper_clipperoffset_clear(ClipperClipperOffset *c) {
  auto *h = from_c(c);
  h->inner.Clear();
  h->max_abs_coord = 0;
  h->worst_reach_mult = 1.0;
  h->has_round = false;
}

// Methods

void clipper_clipperoffset_add_path64(ClipperClipperOffset *c, ClipperPath64 *p,
                                      ClipperJoinType jt, ClipperEndType et) {
  auto *h = from_c(c);
  const auto &path = *from_c(p);
  int64_t path_max_abs = 0;
  if (!clipper2c_guards::path64_in_range_max_abs(path, path_max_abs)) {
    return;
  }
  track_group(*h, jt, et, path_max_abs);
  h->inner.AddPath(path, from_c(jt), from_c(et));
}

void clipper_clipperoffset_add_paths64(ClipperClipperOffset *c,
                                       ClipperPaths64 *p, ClipperJoinType jt,
                                       ClipperEndType et) {
  auto *h = from_c(c);
  const auto &src = *from_c(p);
  int64_t batch_max_abs = 0;
  if (clipper2c_guards::paths64_in_range_max_abs(src, batch_max_abs)) {
    track_group(*h, jt, et, batch_max_abs);
    h->inner.AddPaths(src, from_c(jt), from_c(et));
    return;
  }
  Paths64 valid;
  valid.reserve(src.size());
  batch_max_abs = 0;
  for (const auto &path : src) {
    int64_t path_max_abs = batch_max_abs;
    if (clipper2c_guards::path64_in_range_max_abs(path, path_max_abs)) {
      batch_max_abs = path_max_abs;
      valid.push_back(path);
    }
  }
  if (!valid.empty()) {
    track_group(*h, jt, et, batch_max_abs);
    h->inner.AddPaths(valid, from_c(jt), from_c(et));
  }
}

ClipperPaths64 *clipper_clipperoffset_execute(void *mem,
                                              ClipperClipperOffset *c,
                                              double delta) {
  auto *h = from_c(c);
  auto *ps = from_c(emplace_c<Paths64>(mem));
  if (ps == nullptr || h == nullptr) {
    return to_c(ps);
  }
  const double orig_ml = h->inner.MiterLimit();
  const double arc_tol = h->inner.ArcTolerance();
  const double abs_delta = std::fabs(delta);
  if (!std::isfinite(delta) || !std::isfinite(orig_ml) ||
      !std::isfinite(arc_tol) || abs_delta > static_cast<double>(MAX_COORD)) {
    return to_c(ps);
  }
  if (h->has_round &&
      !clipper2c_guards::inflate_round_steps_safe(abs_delta, arc_tol)) {
    return to_c(ps);
  }
  const double max_reach = max_coord - static_cast<double>(h->max_abs_coord);
  if (abs_delta >= 0.5 && h->worst_reach_mult * abs_delta > max_reach) {
    return to_c(ps);
  }
  const double clamped_ml =
      (std::min)(orig_ml, (std::min)(clipper2c_guards::kMaxMiterLimit,
                                     max_reach / (std::max)(1.0, abs_delta)));
  h->inner.MiterLimit(clamped_ml);
  h->inner.Execute(delta, *ps);
  h->inner.MiterLimit(orig_ml);
  return to_c(ps);
}

#ifdef __cplusplus
}
#endif
