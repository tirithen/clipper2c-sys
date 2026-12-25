#include <clipper2/clipper.h>
#include <clipper2/clipper.minkowski.h>
#include <clipper2/clipper.offset.h>

#include "conv.h"
#include "guards.h"
#include "types.h"
#include <clipper2c.h>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

using namespace Clipper2Lib;

static_assert(std::is_standard_layout_v<ClipperPoint64>);
static_assert(sizeof(ClipperPoint64) == sizeof(Point64));
static_assert(alignof(ClipperPoint64) == alignof(Point64));
static_assert(offsetof(ClipperPoint64, x) == offsetof(Point64, x));
static_assert(offsetof(ClipperPoint64, y) == offsetof(Point64, y));
static_assert(std::is_trivially_copyable_v<Point64>);

namespace
{
  inline bool slice_in_half_i64(const ClipperPoint64 *pts, size_t len)
  {
    if (pts == nullptr || len == 0)
    {
      return true;
    }
    for (size_t i = 0; i < len; ++i)
    {
      if (!clipper2c_guards::point64_in_half_i64(pts[i]))
      {
        return false;
      }
    }
    return true;
  }

  template <bool TrackMaxAbs = false>
  inline bool slice_to_path64_checked(const ClipperPoint64 *pts, size_t len,
                                      Path64 &out,
                                      [[maybe_unused]] int64_t *max_abs = nullptr)
  {
    if (pts == nullptr || len == 0)
    {
      out.clear();
      return true;
    }
    const auto update_max = [&](const ClipperPoint64 &p) {
      if constexpr (TrackMaxAbs)
      {
        const int64_t ax = p.x < 0 ? -p.x : p.x;
        const int64_t ay = p.y < 0 ? -p.y : p.y;
        if (ax > *max_abs)
        {
          *max_abs = ax;
        }
        if (ay > *max_abs)
        {
          *max_abs = ay;
        }
      }
    };
    const bool has_dups =
        len >= 64 &&
        ((pts[0].x == pts[1].x && pts[0].y == pts[1].y) ||
         (pts[len / 2].x == pts[len / 2 - 1].x &&
          pts[len / 2].y == pts[len / 2 - 1].y));
    if (!has_dups)
    {
      for (size_t i = 0; i < len; ++i)
      {
        const auto p = pts[i];
        if (!clipper2c_guards::point64_in_range(p))
        {
          return false;
        }
        update_max(p);
      }
      out.resize(len);
      std::memcpy(static_cast<void *>(out.data()), pts, len * sizeof(Point64));
      return true;
    }
    if (!clipper2c_guards::point64_in_range(pts[0]))
    {
      return false;
    }
    update_max(pts[0]);
    out.clear();
    out.reserve(len);
    out.emplace_back(pts[0].x, pts[0].y);
    for (size_t i = 1; i < len; ++i)
    {
      const auto p = pts[i];
      if (p.x != out.back().x || p.y != out.back().y)
      {
        if (!clipper2c_guards::point64_in_range(p))
        {
          return false;
        }
        update_max(p);
        out.emplace_back(p.x, p.y);
      }
    }
    return true;
  }

  inline Path64 slice_to_path64(const ClipperPoint64 *pts, size_t len)
  {
    if (pts == nullptr || len == 0)
    {
      return {};
    }
    Path64 out(len);
    std::memcpy(static_cast<void *>(out.data()), pts, len * sizeof(Point64));
    return out;
  }

  template <bool TrackMaxAbs = false>
  inline bool slices_to_paths64_checked(
      const ClipperPath64Slice *slices, size_t len_slices, bool skip_empty,
      Paths64 &out, [[maybe_unused]] int64_t *max_abs = nullptr)
  {
    out.clear();
    if (slices == nullptr || len_slices == 0)
    {
      return true;
    }
    out.reserve(len_slices);
    for (size_t i = 0; i < len_slices; ++i)
    {
      const auto &s = slices[i];
      if (s.ptr == nullptr || s.len == 0)
      {
        if (!skip_empty)
        {
          out.emplace_back();
        }
        continue;
      }
      Path64 path;
      if (!slice_to_path64_checked<TrackMaxAbs>(s.ptr, s.len, path, max_abs))
      {
        return false;
      }
      out.push_back(std::move(path));
    }
    return true;
  }

  // Output callbacks only pass `p.data()` across the C ABI boundary without
  // dereferencing it through a conflicting type in C++; layout parity is
  // enforced by the ClipperPoint64 static_asserts above.
  inline void emit_paths64(const Paths64 &paths,
                           ClipperReserveCallback reserve_cb,
                           ClipperPath64Callback cb, void *ctx)
  {
    if (cb == nullptr)
    {
      return;
    }
    if (reserve_cb != nullptr)
    {
      reserve_cb(ctx, paths.size());
    }
    for (const auto &p : paths)
    {
      cb(ctx,
         p.empty() ? nullptr
                   : reinterpret_cast<const ClipperPoint64 *>(p.data()),
         p.size());
    }
  }
} // namespace

#ifdef __cplusplus
extern "C"
{
#endif

  int clipper_boolean_op_64_slices(
      ClipperClipType ct, ClipperFillRule fr,
      const ClipperPath64Slice *subjects, size_t len_subjects,
      const ClipperPath64Slice *open_subjects, size_t len_open_subjects,
      const ClipperPath64Slice *clips, size_t len_clips,
      ClipperReserveCallback closed_reserve, ClipperPath64Callback closed_cb,
      void *closed_ctx, ClipperReserveCallback open_reserve,
      ClipperPath64Callback open_cb, void *open_ctx)
  {
    const bool has_subjects = subjects != nullptr && len_subjects > 0;
    const bool has_open_subjects =
        open_subjects != nullptr && len_open_subjects > 0;
    const bool has_clips = clips != nullptr && len_clips > 0;
    if (!has_subjects && !has_open_subjects && !has_clips)
    {
      if (closed_reserve != nullptr && closed_cb != nullptr)
      {
        closed_reserve(closed_ctx, 0);
      }
      if (open_reserve != nullptr && open_cb != nullptr)
      {
        open_reserve(open_ctx, 0);
      }
      return 1;
    }
    Clipper64 clipper;
    if (has_subjects)
    {
      Paths64 subj_paths;
      if (!slices_to_paths64_checked(subjects, len_subjects, false, subj_paths))
      {
        return 0;
      }
      clipper.AddSubject(subj_paths);
    }
    if (has_open_subjects)
    {
      Paths64 open_paths;
      if (!slices_to_paths64_checked(open_subjects, len_open_subjects, false,
                                     open_paths))
      {
        return 0;
      }
      clipper.AddOpenSubject(open_paths);
    }
    if (has_clips)
    {
      Paths64 clip_paths;
      if (!slices_to_paths64_checked(clips, len_clips, false, clip_paths))
      {
        return 0;
      }
      clipper.AddClip(clip_paths);
    }

    Paths64 closed_sol;
    if (open_cb == nullptr && open_reserve == nullptr)
    {
      const bool ok = clipper.Execute(from_c(ct), from_c(fr), closed_sol);
      if (ok)
      {
        emit_paths64(closed_sol, closed_reserve, closed_cb, closed_ctx);
      }
      return ok ? 1 : 0;
    }

    Paths64 open_sol;
    const bool ok =
        clipper.Execute(from_c(ct), from_c(fr), closed_sol, open_sol);
    if (ok)
    {
      emit_paths64(closed_sol, closed_reserve, closed_cb, closed_ctx);
      emit_paths64(open_sol, open_reserve, open_cb, open_ctx);
    }
    return ok ? 1 : 0;
  }

  void clipper_inflate_64_slices(const ClipperPath64Slice *paths,
                                 size_t len_paths, double delta,
                                 ClipperJoinType jt, ClipperEndType et,
                                 double miter_limit, double arc_tolerance,
                                 ClipperReserveCallback reserve_cb,
                                 ClipperPath64Callback cb, void *ctx)
  {
    if (paths == nullptr || len_paths == 0 || cb == nullptr)
    {
      return;
    }
    if (!std::isfinite(delta) || !std::isfinite(miter_limit) ||
        !std::isfinite(arc_tolerance) ||
        std::fabs(delta) > static_cast<double>(MAX_COORD))
    {
      return;
    }
    const double abs_delta = std::fabs(delta);
    if ((jt == ROUND_JOIN || et == ROUND_END) &&
        !clipper2c_guards::inflate_round_steps_safe(abs_delta, arc_tolerance))
    {
      return;
    }
    int64_t max_abs_coord = 0;
    if (len_paths == 1)
    {
      const auto &s = paths[0];
      if (s.ptr == nullptr || s.len == 0)
      {
        return;
      }
      Path64 input;
      if (!slice_to_path64_checked<true>(s.ptr, s.len, input, &max_abs_coord))
      {
        return;
      }
      double eff_ml = miter_limit;
      if (!clipper2c_guards::inflate_effective_miter_limit(
              static_cast<double>(max_abs_coord), abs_delta, jt, et,
              miter_limit, eff_ml))
      {
        return;
      }
      ClipperOffset offset(eff_ml, arc_tolerance);
      offset.AddPath(input, from_c(jt), from_c(et));
      Path64().swap(input);
      Paths64 solution;
      offset.Execute(delta, solution);
      emit_paths64(solution, reserve_cb, cb, ctx);
      return;
    }

    Paths64 input;
    if (!slices_to_paths64_checked<true>(paths, len_paths, true, input,
                                         &max_abs_coord))
    {
      return;
    }
    if (input.empty())
    {
      return;
    }
    double eff_ml = miter_limit;
    if (!clipper2c_guards::inflate_effective_miter_limit(
            static_cast<double>(max_abs_coord), abs_delta, jt, et, miter_limit,
            eff_ml))
    {
      return;
    }
    ClipperOffset offset(eff_ml, arc_tolerance);
    offset.AddPaths(input, from_c(jt), from_c(et));
    Paths64().swap(input);
    Paths64 solution;
    offset.Execute(delta, solution);
    emit_paths64(solution, reserve_cb, cb, ctx);
  }

  void clipper_path64_minkowski_slice(const ClipperPoint64 *pat_ptr,
                                      size_t pat_len,
                                      const ClipperPoint64 *path_ptr,
                                      size_t path_len, int is_sum,
                                      int is_closed,
                                      ClipperReserveCallback reserve_cb,
                                      ClipperPath64Callback cb, void *ctx)
  {
    if (pat_ptr == nullptr || pat_len == 0 || path_ptr == nullptr ||
        path_len == 0 || cb == nullptr)
    {
      return;
    }
    if (!clipper2c_guards::minkowski_points64_in_range(
            pat_ptr, pat_len, path_ptr, path_len, is_sum != 0))
    {
      return;
    }
    Path64 pat = slice_to_path64(pat_ptr, pat_len);
    Path64 path = slice_to_path64(path_ptr, path_len);
    Paths64 solution = is_sum != 0
                           ? MinkowskiSum(pat, path, is_closed != 0)
                           : MinkowskiDiff(pat, path, is_closed != 0);
    emit_paths64(solution, reserve_cb, cb, ctx);
  }

  double clipper_paths64_area_slices(const ClipperPath64Slice *slices,
                                     size_t len_slices)
  {
    if (slices == nullptr || len_slices == 0)
    {
      return 0.0;
    }
    double total = 0.0;
    for (size_t i = 0; i < len_slices; ++i)
    {
      total +=
          clipper2c_guards::area_points64_safe(slices[i].ptr, slices[i].len);
    }
    return total;
  }

  ClipperPointInPolygonResult clipper_point_in_path64_slice(
      const ClipperPoint64 *pts, size_t len, ClipperPoint64 pt)
  {
    return to_c(clipper2c_guards::point_in_polygon64_safe(pts, len, pt));
  }

  void clipper_simplify_paths64_slices(const ClipperPath64Slice *slices,
                                       size_t len_slices, double epsilon,
                                       int is_open,
                                       ClipperReserveCallback reserve_cb,
                                       ClipperPath64Callback cb, void *ctx)
  {
    if (slices == nullptr || len_slices == 0 || cb == nullptr)
    {
      return;
    }
    if (reserve_cb != nullptr)
    {
      reserve_cb(ctx, len_slices);
    }
    if (!std::isfinite(epsilon))
    {
      for (size_t i = 0; i < len_slices; ++i)
      {
        const auto &s = slices[i];
        const bool empty = s.ptr == nullptr || s.len == 0;
        cb(ctx, empty ? nullptr : s.ptr, empty ? 0 : s.len);
      }
      return;
    }
    Path64 scratch;
    for (size_t i = 0; i < len_slices; ++i)
    {
      const auto &s = slices[i];
      if (s.ptr == nullptr || s.len == 0)
      {
        cb(ctx, nullptr, 0);
        continue;
      }
      if (!slice_in_half_i64(s.ptr, s.len))
      {
        cb(ctx, s.ptr, s.len);
        continue;
      }
      scratch.resize(s.len);
      std::memcpy(static_cast<void *>(scratch.data()), s.ptr,
                  s.len * sizeof(Point64));
      Path64 out = SimplifyPath(scratch, epsilon, is_open == 0);
      cb(ctx,
         out.empty() ? nullptr
                     : reinterpret_cast<const ClipperPoint64 *>(out.data()),
         out.size());
    }
  }

#ifdef __cplusplus
}
#endif
