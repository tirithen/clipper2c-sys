#include "clipper2/clipper.core.h"
#include <clipper2/clipper.h>

#include "clipper2/clipper.minkowski.h"
#include "clipper2/clipper.offset.h"
#include "conv.h"
#include "guards.h"
#include "types.h"
#include <clipper2c.h>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <new>
#include <type_traits>

using namespace Clipper2Lib;

static_assert(std::is_standard_layout_v<ClipperPoint64>);
static_assert(sizeof(ClipperPoint64) == sizeof(Point64));
static_assert(alignof(ClipperPoint64) == alignof(Point64));
static_assert(offsetof(ClipperPoint64, x) == offsetof(Point64, x));
static_assert(offsetof(ClipperPoint64, y) == offsetof(Point64, y));
static_assert(std::is_trivially_copyable_v<Point64>);

static_assert(std::is_standard_layout_v<ClipperPointD>);
static_assert(sizeof(ClipperPointD) == sizeof(PointD));
static_assert(alignof(ClipperPointD) == alignof(PointD));
static_assert(offsetof(ClipperPointD, x) == offsetof(PointD, x));
static_assert(offsetof(ClipperPointD, y) == offsetof(PointD, y));
static_assert(std::is_trivially_copyable_v<PointD>);

namespace
{
  using clipper2c_guards::clipperd_scale_for_precision;
  using clipper2c_guards::diff_i64_to_double;
  using clipper2c_guards::double_fits_i64;
  using clipper2c_guards::kMaxRoundSteps;
  using clipper2c_guards::path64_in_half_i64;
  using clipper2c_guards::path64_in_range;
  using clipper2c_guards::path_fits_scaled_i64;
  using clipper2c_guards::paths64_in_range;
  using clipper2c_guards::paths_fits_scaled_i64;
  using clipper2c_guards::precision_in_range;
  using clipper2c_guards::rect64_in_range;

  double point64_distance_sqr(ClipperPoint64 a, ClipperPoint64 b)
  {
    const double dx = diff_i64_to_double(a.x, b.x);
    const double dy = diff_i64_to_double(a.y, b.y);
    return dx * dx + dy * dy;
  }

  double pointd_distance_sqr(ClipperPointD a, ClipperPointD b)
  {
    return Sqr(a.x - b.x) + Sqr(a.y - b.y);
  }

  double point64_cross_product(ClipperPoint64 a, ClipperPoint64 b,
                               ClipperPoint64 c)
  {
    const double abx = diff_i64_to_double(b.x, a.x);
    const double aby = diff_i64_to_double(b.y, a.y);
    const double bcx = diff_i64_to_double(c.x, b.x);
    const double bcy = diff_i64_to_double(c.y, b.y);
    return abx * bcy - aby * bcx;
  }

  double pointd_cross_product(ClipperPointD a, ClipperPointD b, ClipperPointD c)
  {
    return ((b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x));
  }

  inline int64_t saturating_add_i64(int64_t a, int64_t b)
  {
    if (b > 0 && a > INT64_MAX - b)
    {
      return INT64_MAX;
    }
    if (b < 0 && a < INT64_MIN - b)
    {
      return INT64_MIN;
    }
    return a + b;
  }

  inline bool pathd_fits_i64(const PathD &p)
  {
    for (const auto &pt : p)
    {
      if (!double_fits_i64(pt.x) || !double_fits_i64(pt.y))
      {
        return false;
      }
    }
    return true;
  }

  inline bool pathsd_fits_i64(const PathsD &ps)
  {
    for (const auto &p : ps)
    {
      if (!pathd_fits_i64(p))
      {
        return false;
      }
    }
    return true;
  }

  inline bool rectd_fits_scaled_i64(const RectD &r, double scale)
  {
    const double l = r.left * scale;
    const double t = r.top * scale;
    const double ri = r.right * scale;
    const double b = r.bottom * scale;
    return std::isfinite(l) && std::isfinite(t) && std::isfinite(ri) &&
           std::isfinite(b) && std::fabs(l) <= max_coord &&
           std::fabs(t) <= max_coord && std::fabs(ri) <= max_coord &&
           std::fabs(b) <= max_coord;
  }

  template <typename RectT, typename GeomT, typename CheckFn, typename ClipFn>
  inline ClipperPaths64 *rect_clip64_impl(void *mem, RectT *rect, GeomT *geom,
                                          CheckFn check_geom, ClipFn clip_fn)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      if (!rect64_in_range(*from_c(rect)) || !check_geom(*from_c(geom)))
      {
        return {};
      }
      return clip_fn(*from_c(rect), *from_c(geom));
    });
  }

  template <typename RectT, typename GeomT, typename CheckFn, typename ClipFn>
  inline ClipperPathsD *rect_clipd_impl(void *mem, RectT *rect, GeomT *geom,
                                        int precision, CheckFn check_geom,
                                        ClipFn clip_fn)
  {
    return emplace_c_with<PathsD>(mem, [&]() -> PathsD {
      if (!precision_in_range(precision))
      {
        return {};
      }
      const double scale = std::pow(10.0, precision);
      if (!rectd_fits_scaled_i64(*from_c(rect), scale) ||
          !check_geom(*from_c(geom), scale))
      {
        return {};
      }
      return clip_fn(*from_c(rect), *from_c(geom), precision);
    });
  }

  template <typename OutT, typename CheckFn, typename ScaleFn>
  inline auto scale_guarded(void *mem, double sx, double sy, int *error_code,
                            CheckFn check_range, ScaleFn scale_fn)
      -> decltype(to_c(static_cast<OutT *>(nullptr)))
  {
    return emplace_c_with<OutT>(mem, [&]() -> OutT {
      int err = 0;
      if (!std::isfinite(sx) || !std::isfinite(sy))
      {
        err = scale_error_i;
        if (error_code != nullptr)
        {
          *error_code = err;
        }
        return {};
      }
      if (!check_range())
      {
        err = range_error_i;
        if (error_code != nullptr)
        {
          *error_code = err;
        }
        return {};
      }
      OutT res = scale_fn(err);
      if (error_code != nullptr)
      {
        *error_code = err;
      }
      return res;
    });
  }

  template <typename Fn>
  inline ClipperPath64 *map_path64_half(void *mem, ClipperPath64 *path,
                                        double param, Fn fn)
  {
    return emplace_c_with<Path64>(mem, [&]() -> Path64 {
      const auto &src = *from_c(path);
      if (!std::isfinite(param) || !path64_in_half_i64(src))
      {
        return src;
      }
      return fn(src);
    });
  }

  template <typename Fn>
  inline ClipperPaths64 *map_paths64_half(void *mem, ClipperPaths64 *paths,
                                          double param, Fn fn)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      const auto &src = *from_c(paths);
      if (!std::isfinite(param))
      {
        return src;
      }
      Paths64 out;
      out.reserve(src.size());
      for (const auto &p : src)
      {
        out.push_back(path64_in_half_i64(p) ? fn(p) : p);
      }
      return out;
    });
  }

  template <typename OutT, typename InT, typename Fn>
  inline auto map_d_finite(void *mem, InT *geom, double param, Fn fn)
      -> decltype(to_c(static_cast<OutT *>(nullptr)))
  {
    return emplace_c_with<OutT>(mem, [&]() -> OutT {
      const auto &src = *from_c(geom);
      return std::isfinite(param) ? fn(src) : src;
    });
  }

  template <typename PathT, typename PointT>
  inline auto make_ellipse_guarded(void *mem, const PointT &center,
                                   double radius_x, double radius_y, int steps)
      -> decltype(to_c(static_cast<PathT *>(nullptr)))
  {
    return emplace_c_with<PathT>(mem, [&]() -> PathT {
      if (!std::isfinite(radius_x) || !std::isfinite(radius_y) ||
          radius_x <= 0.0)
      {
        return {};
      }
      const double eff_ry = radius_y <= 0.0 ? radius_x : radius_y;
      if constexpr (std::is_same_v<PointT, Point64>)
      {
        if (!clipper2c_guards::point64_in_range(center) ||
            radius_x > max_coord || eff_ry > max_coord)
        {
          return {};
        }
      }
      else
      {
        if (!std::isfinite(center.x) || !std::isfinite(center.y))
        {
          return {};
        }
      }
      const size_t safe_steps = steps > 0 ? static_cast<size_t>(steps) : 0;
      if (safe_steps > static_cast<size_t>(kMaxRoundSteps))
      {
        return {};
      }
      if (safe_steps <= 2)
      {
        const double auto_steps = PI * std::sqrt((radius_x + eff_ry) * 0.5);
        if (!std::isfinite(auto_steps) || auto_steps < 1.0 ||
            auto_steps > kMaxRoundSteps)
        {
          return {};
        }
      }
      return Ellipse(center, radius_x, radius_y, safe_steps);
    });
  }

  inline ClipperPaths64 *minkowski_paths64_impl(void *mem,
                                                ClipperPath64 *pattern,
                                                ClipperPaths64 *paths,
                                                int is_closed,
                                                ClipperFillRule fillrule,
                                                bool is_sum)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      const auto &ps = *from_c(paths);
      const auto &pat = *from_c(pattern);
      if (ps.empty() || pat.empty())
      {
        return {};
      }
      for (const auto &p : ps)
      {
        if (p.empty())
        {
          continue;
        }
        if (!clipper2c_guards::minkowski_path64_in_range(pat, p, is_sum))
        {
          return {};
        }
      }
      Paths64 acc;
      acc.reserve(ps.size());
      for (const auto &p : ps)
      {
        if (p.empty())
        {
          continue;
        }
        auto part = is_sum ? MinkowskiSum(pat, p, is_closed != 0)
                           : MinkowskiDiff(pat, p, is_closed != 0);
        acc.insert(acc.end(), std::make_move_iterator(part.begin()),
                   std::make_move_iterator(part.end()));
      }
      if (acc.empty())
      {
        return {};
      }
      return Union(acc, from_c(fillrule));
    });
  }

  inline ClipperPathsD *minkowski_pathsd_impl(void *mem, ClipperPathD *pattern,
                                              ClipperPathsD *paths,
                                              int is_closed, int precision,
                                              ClipperFillRule fillrule,
                                              bool is_sum)
  {
    return emplace_c_with<PathsD>(mem, [&]() -> PathsD {
      if (!precision_in_range(precision))
      {
        return {};
      }
      const auto &ps = *from_c(paths);
      const auto &pat = *from_c(pattern);
      if (ps.empty() || pat.empty())
      {
        return {};
      }
      // Final Union uses ClipperD's power-of-2 scale, which can be up to 2x
      // larger than 10^precision; validate against that tighter ceiling.
      const double scale = clipperd_scale_for_precision(precision);
      if (!clipper2c_guards::path_fits_scaled_i64(pat, scale, scale))
      {
        return {};
      }
      for (const auto &p : ps)
      {
        if (p.empty())
        {
          continue;
        }
        if (!clipper2c_guards::minkowski_pathd_in_range(pat, p, scale, is_sum))
        {
          return {};
        }
      }
      PathsD acc;
      acc.reserve(ps.size());
      for (const auto &p : ps)
      {
        if (p.empty())
        {
          continue;
        }
        auto part = is_sum ? MinkowskiSum(pat, p, is_closed != 0, precision)
                           : MinkowskiDiff(pat, p, is_closed != 0, precision);
        acc.insert(acc.end(), std::make_move_iterator(part.begin()),
                   std::make_move_iterator(part.end()));
      }
      if (acc.empty())
      {
        return {};
      }
      return Union(acc, from_c(fillrule), precision);
    });
  }

  template <typename DestPath, typename SrcPath>
  inline void copy_path_points(void *mem, SrcPath *path)
  {
    const auto &p = *from_c(path);
    if (!p.empty() && mem != nullptr)
    {
      std::memcpy(mem, p.data(), p.size() * sizeof(typename DestPath::value_type));
    }
  }

  template <typename PathsT>
  inline size_t *write_lengths(void *mem, PathsT *paths)
  {
    if (mem == nullptr)
    {
      return nullptr;
    }
    auto *lens = reinterpret_cast<size_t *>(mem);
    const auto &ps = *from_c(paths);
    for (size_t i = 0; i < ps.size(); ++i)
    {
      lens[i] = ps[i].size();
    }
    return lens;
  }

  template <typename Pt, typename PathsT>
  inline Pt **copy_paths_to_points(void **mem, PathsT *paths)
  {
    if (mem == nullptr)
    {
      return nullptr;
    }
    const auto &ps = *from_c(paths);
    auto **pts = reinterpret_cast<Pt **>(mem);
    for (size_t i = 0; i < ps.size(); ++i)
    {
      if (!ps[i].empty() && pts[i] != nullptr)
      {
        std::memcpy(pts[i], ps[i].data(), ps[i].size() * sizeof(Pt));
      }
    }
    return pts;
  }
} // namespace

#ifdef __cplusplus
extern "C"
{
#endif

  ClipperPaths64 *clipper_paths64_boolean_op(void *mem, ClipperClipType cliptype,
                                             ClipperFillRule fillrule,
                                             ClipperPaths64 *subjects,
                                             ClipperPaths64 *clips)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      if (!paths64_in_range(*from_c(subjects)) ||
          !paths64_in_range(*from_c(clips)))
      {
        return {};
      }
      return BooleanOp(from_c(cliptype), from_c(fillrule), *from_c(subjects),
                       *from_c(clips));
    });
  }

  void clipper_paths64_boolean_op_tree(ClipperClipType cliptype,
                                       ClipperFillRule fillrule,
                                       ClipperPaths64 *subjects,
                                       ClipperPaths64 *clips,
                                       ClipperPolyTree64 *solution)
  {
    if (!paths64_in_range(*from_c(subjects)) ||
        !paths64_in_range(*from_c(clips)))
    {
      from_c(solution)->Clear();
      return;
    }
    BooleanOp(from_c(cliptype), from_c(fillrule), *from_c(subjects),
              *from_c(clips), *from_c(solution));
  }

  ClipperPathsD *clipper_pathsd_boolean_op(void *mem, ClipperClipType cliptype,
                                           ClipperFillRule fillrule,
                                           ClipperPathsD *subjects,
                                           ClipperPathsD *clips,
                                           int decimal_prec)
  {
    return emplace_c_with<PathsD>(mem, [&]() -> PathsD {
      if (!precision_in_range(decimal_prec))
      {
        return {};
      }
      const double scale = clipperd_scale_for_precision(decimal_prec);
      if (!paths_fits_scaled_i64(*from_c(subjects), scale, scale) ||
          !paths_fits_scaled_i64(*from_c(clips), scale, scale))
      {
        return {};
      }
      return BooleanOp(from_c(cliptype), from_c(fillrule), *from_c(subjects),
                       *from_c(clips), decimal_prec);
    });
  }

  void clipper_pathsd_boolean_op_tree(
      ClipperClipType cliptype, ClipperFillRule fillrule, ClipperPathsD *subjects,
      ClipperPathsD *clips, ClipperPolyTreeD *solution, int decimal_prec)
  {
    if (!precision_in_range(decimal_prec))
    {
      from_c(solution)->Clear();
      return;
    }
    const double scale = clipperd_scale_for_precision(decimal_prec);
    if (!paths_fits_scaled_i64(*from_c(subjects), scale, scale) ||
        !paths_fits_scaled_i64(*from_c(clips), scale, scale))
    {
      from_c(solution)->Clear();
      return;
    }
    BooleanOp(from_c(cliptype), from_c(fillrule), *from_c(subjects),
              *from_c(clips), *from_c(solution), decimal_prec);
  }

  ClipperPaths64 *clipper_paths64_intersect(void *mem, ClipperPaths64 *subjects,
                                            ClipperPaths64 *clips,
                                            ClipperFillRule fillrule)
  {
    return clipper_paths64_boolean_op(mem, INTERSECTION, fillrule, subjects,
                                      clips);
  }

  ClipperPathsD *clipper_pathsd_intersect(void *mem, ClipperPathsD *subjects,
                                          ClipperPathsD *clips,
                                          ClipperFillRule fillrule,
                                          int decimal_prec)
  {
    return clipper_pathsd_boolean_op(mem, INTERSECTION, fillrule, subjects,
                                     clips, decimal_prec);
  }

  ClipperPaths64 *clipper_paths64_union(void *mem, ClipperPaths64 *subjects,
                                        ClipperPaths64 *clips,
                                        ClipperFillRule fillrule)
  {
    return clipper_paths64_boolean_op(mem, UNION, fillrule, subjects, clips);
  }

  ClipperPathsD *clipper_pathsd_union(void *mem, ClipperPathsD *subjects,
                                      ClipperPathsD *clips,
                                      ClipperFillRule fillrule,
                                      int decimal_prec)
  {
    return clipper_pathsd_boolean_op(mem, UNION, fillrule, subjects, clips,
                                     decimal_prec);
  }

  ClipperPaths64 *clipper_paths64_difference(void *mem, ClipperPaths64 *subjects,
                                             ClipperPaths64 *clips,
                                             ClipperFillRule fillrule)
  {
    return clipper_paths64_boolean_op(mem, DIFFERENCE, fillrule, subjects,
                                      clips);
  }

  ClipperPathsD *clipper_pathsd_difference(void *mem, ClipperPathsD *subjects,
                                           ClipperPathsD *clips,
                                           ClipperFillRule fillrule,
                                           int decimal_prec)
  {
    return clipper_pathsd_boolean_op(mem, DIFFERENCE, fillrule, subjects, clips,
                                     decimal_prec);
  }

  ClipperPaths64 *clipper_paths64_xor(void *mem, ClipperPaths64 *subjects,
                                      ClipperPaths64 *clips,
                                      ClipperFillRule fillrule)
  {
    return clipper_paths64_boolean_op(mem, XOR, fillrule, subjects, clips);
  }

  ClipperPathsD *clipper_pathsd_xor(void *mem, ClipperPathsD *subjects,
                                    ClipperPathsD *clips,
                                    ClipperFillRule fillrule, int decimal_prec)
  {
    return clipper_pathsd_boolean_op(mem, XOR, fillrule, subjects, clips,
                                     decimal_prec);
  }

  // Path Offsetting

  ClipperPaths64 *clipper_paths64_inflate(void *mem, ClipperPaths64 *paths,
                                          double delta, ClipperJoinType jt,
                                          ClipperEndType et, double miter_limit)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      const double abs_delta = std::fabs(delta);
      if (!std::isfinite(delta) || !std::isfinite(miter_limit) ||
          abs_delta > static_cast<double>(MAX_COORD))
      {
        return {};
      }
      const auto &input = *from_c(paths);
      int64_t max_abs_coord = 0;
      double eff_ml = miter_limit;
      if (!clipper2c_guards::paths64_in_range_max_abs(input, max_abs_coord) ||
          !clipper2c_guards::inflate_effective_miter_limit(
              static_cast<double>(max_abs_coord), abs_delta, jt, et,
              miter_limit, eff_ml))
      {
        return {};
      }
      return InflatePaths(input, delta, from_c(jt), from_c(et), eff_ml);
    });
  }

  ClipperPathsD *clipper_pathsd_inflate(void *mem, ClipperPathsD *paths,
                                        double delta, ClipperJoinType jt,
                                        ClipperEndType et, double miter_limit,
                                        int precision)
  {
    return emplace_c_with<PathsD>(mem, [&]() -> PathsD {
      if (!std::isfinite(delta) || !std::isfinite(miter_limit) ||
          !precision_in_range(precision))
      {
        return {};
      }
      const double scale = std::pow(10.0, precision);
      const double scaled_delta = delta * scale;
      const double abs_scaled = std::fabs(scaled_delta);
      const auto &input = *from_c(paths);
      double max_scaled_coord = 0.0;
      double eff_ml = miter_limit;
      if (!std::isfinite(scaled_delta) ||
          abs_scaled > static_cast<double>(MAX_COORD) ||
          !clipper2c_guards::pathsd_fits_scaled_i64_max_abs(input, scale,
                                                            max_scaled_coord) ||
          !clipper2c_guards::inflate_effective_miter_limit(
              max_scaled_coord, abs_scaled, jt, et, miter_limit, eff_ml))
      {
        return {};
      }
      return InflatePaths(input, delta, from_c(jt), from_c(et), eff_ml,
                          precision);
    });
  }

  // Rect Clipping

  ClipperRect64 *clipper_path64_bounds(void *mem, ClipperPath64 *path)
  {
    return emplace_c_with<Rect64>(mem, [&] { return GetBounds(*from_c(path)); });
  }

  ClipperRectD *clipper_pathd_bounds(void *mem, ClipperPathD *path)
  {
    return emplace_c_with<RectD>(mem, [&] { return GetBounds(*from_c(path)); });
  }

  ClipperRect64 *clipper_paths64_bounds(void *mem, ClipperPaths64 *paths)
  {
    return emplace_c_with<Rect64>(mem,
                                  [&] { return GetBounds(*from_c(paths)); });
  }

  ClipperRectD *clipper_pathsd_bounds(void *mem, ClipperPathsD *paths)
  {
    return emplace_c_with<RectD>(mem, [&] { return GetBounds(*from_c(paths)); });
  }

  ClipperPaths64 *clipper_path64_rect_clip(void *mem, ClipperRect64 *rect,
                                           ClipperPath64 *path)
  {
    return rect_clip64_impl(
        mem, rect, path, path64_in_range,
        [](const Rect64 &r, const Path64 &p) { return RectClip(r, p); });
  }

  ClipperPathsD *clipper_pathd_rect_clip(void *mem, ClipperRectD *rect,
                                         ClipperPathD *path, int precision)
  {
    return rect_clipd_impl(
        mem, rect, path, precision,
        [](const PathD &p, double s) { return path_fits_scaled_i64(p, s, s); },
        [](const RectD &r, const PathD &p, int prec) {
          return RectClip(r, p, prec);
        });
  }

  ClipperPaths64 *clipper_paths64_rect_clip(void *mem, ClipperRect64 *rect,
                                            ClipperPaths64 *paths)
  {
    return rect_clip64_impl(
        mem, rect, paths, paths64_in_range,
        [](const Rect64 &r, const Paths64 &ps) { return RectClip(r, ps); });
  }

  ClipperPathsD *clipper_pathsd_rect_clip(void *mem, ClipperRectD *rect,
                                          ClipperPathsD *paths, int precision)
  {
    return rect_clipd_impl(
        mem, rect, paths, precision,
        [](const PathsD &ps, double s) {
          return paths_fits_scaled_i64(ps, s, s);
        },
        [](const RectD &r, const PathsD &ps, int prec) {
          return RectClip(r, ps, prec);
        });
  }

  ClipperPaths64 *clipper_path64_rect_clip_line(void *mem, ClipperRect64 *rect,
                                                ClipperPath64 *path)
  {
    return rect_clip64_impl(
        mem, rect, path, path64_in_range,
        [](const Rect64 &r, const Path64 &p) { return RectClipLines(r, p); });
  }

  ClipperPathsD *clipper_pathd_rect_clip_line(void *mem, ClipperRectD *rect,
                                              ClipperPathD *path, int precision)
  {
    return rect_clipd_impl(
        mem, rect, path, precision,
        [](const PathD &p, double s) { return path_fits_scaled_i64(p, s, s); },
        [](const RectD &r, const PathD &p, int prec) {
          return RectClipLines(r, p, prec);
        });
  }

  ClipperPaths64 *clipper_paths64_rect_clip_lines(void *mem, ClipperRect64 *rect,
                                                  ClipperPaths64 *paths)
  {
    return rect_clip64_impl(
        mem, rect, paths, paths64_in_range,
        [](const Rect64 &r, const Paths64 &ps) {
          return RectClipLines(r, ps);
        });
  }

  ClipperPathsD *clipper_pathsd_rect_clip_lines(void *mem, ClipperRectD *rect,
                                                ClipperPathsD *paths,
                                                int precision)
  {
    return rect_clipd_impl(
        mem, rect, paths, precision,
        [](const PathsD &ps, double s) {
          return paths_fits_scaled_i64(ps, s, s);
        },
        [](const RectD &r, const PathsD &ps, int prec) {
          return RectClipLines(r, ps, prec);
        });
  }

  // Path Constructors

  ClipperPath64 *clipper_path64(void *mem) { return emplace_c<Path64>(mem); }
  ClipperPathD *clipper_pathd(void *mem) { return emplace_c<PathD>(mem); }

  ClipperPath64 *clipper_path64_of_points(void *mem, ClipperPoint64 *pts,
                                          size_t len_pts)
  {
    return emplace_c_with<Path64>(mem, [&]() -> Path64 {
      if (pts == nullptr || len_pts == 0)
      {
        return {};
      }
      Path64 out(len_pts);
      std::memcpy(static_cast<void *>(out.data()), pts,
                  len_pts * sizeof(Point64));
      return out;
    });
  }

  ClipperPathD *clipper_pathd_of_points(void *mem, ClipperPointD *pts,
                                        size_t len_pts)
  {
    return emplace_c_with<PathD>(mem, [&]() -> PathD {
      if (pts == nullptr || len_pts == 0)
      {
        return {};
      }
      PathD out(len_pts);
      std::memcpy(static_cast<void *>(out.data()), pts,
                  len_pts * sizeof(PointD));
      return out;
    });
  }

  void clipper_path64_add_point(ClipperPath64 *path, ClipperPoint64 pt)
  {
    from_c(path)->push_back(from_c(pt));
  }

  void clipper_pathd_add_point(ClipperPathD *path, ClipperPointD pt)
  {
    from_c(path)->push_back(from_c(pt));
  }

  void clipper_pathd_reserve(ClipperPathD *path, size_t size)
  {
    from_c(path)->reserve(size);
  }

  void clipper_path64_reserve(ClipperPath64 *path, size_t size)
  {
    from_c(path)->reserve(size);
  }

  void clipper_pathsd_reserve(ClipperPathsD *paths, size_t size)
  {
    from_c(paths)->reserve(size);
  }

  void clipper_paths64_reserve(ClipperPaths64 *paths, size_t size)
  {
    from_c(paths)->reserve(size);
  }

  ClipperPath64 *clipper_path64_ellipse(void *mem, ClipperPoint64 center,
                                        double radius_x, double radius_y,
                                        int steps)
  {
    return make_ellipse_guarded<Path64>(mem, from_c(center), radius_x, radius_y,
                                        steps);
  }

  ClipperPathD *clipper_pathd_ellipse(void *mem, ClipperPointD center,
                                      double radius_x, double radius_y,
                                      int steps)
  {
    return make_ellipse_guarded<PathD>(mem, from_c(center), radius_x, radius_y,
                                       steps);
  }

  ClipperPaths64 *clipper_paths64(void *mem) { return emplace_c<Paths64>(mem); }
  ClipperPathsD *clipper_pathsd(void *mem) { return emplace_c<PathsD>(mem); }

  ClipperPaths64 *clipper_paths64_of_paths(void *mem, ClipperPath64 **paths,
                                           size_t len_paths)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      Paths64 ps;
      if (paths == nullptr || len_paths == 0)
      {
        return ps;
      }
      ps.reserve(len_paths);
      for (size_t i = 0; i < len_paths; ++i)
      {
        if (paths[i] == nullptr)
        {
          ps.emplace_back();
        }
        else
        {
          ps.push_back(*from_c(paths[i]));
        }
      }
      return ps;
    });
  }

  ClipperPathsD *clipper_pathsd_of_paths(void *mem, ClipperPathD **paths,
                                         size_t len_paths)
  {
    return emplace_c_with<PathsD>(mem, [&]() -> PathsD {
      PathsD ps;
      if (paths == nullptr || len_paths == 0)
      {
        return ps;
      }
      ps.reserve(len_paths);
      for (size_t i = 0; i < len_paths; ++i)
      {
        if (paths[i] == nullptr)
        {
          ps.emplace_back();
        }
        else
        {
          ps.push_back(*from_c(paths[i]));
        }
      }
      return ps;
    });
  }

  void clipper_paths64_add_path(ClipperPaths64 *paths, ClipperPath64 *p)
  {
    from_c(paths)->push_back(*from_c(p));
  }

  void clipper_pathsd_add_path(ClipperPathsD *paths, ClipperPathD *p)
  {
    from_c(paths)->push_back(*from_c(p));
  }

  void clipper_paths64_add_paths(ClipperPaths64 *a, ClipperPaths64 *b)
  {
    from_c(a)->insert(from_c(a)->end(), from_c(b)->begin(), from_c(b)->end());
  }

  void clipper_pathsd_add_paths(ClipperPathsD *a, ClipperPathsD *b)
  {
    from_c(a)->insert(from_c(a)->end(), from_c(b)->begin(), from_c(b)->end());
  }

  // Path Conversions (to C)

  size_t clipper_path64_length(ClipperPath64 *path)
  {
    return from_c(path)->size();
  }

  size_t clipper_pathd_length(ClipperPathD *path) { return from_c(path)->size(); }

  ClipperPoint64 clipper_path64_get_point(ClipperPath64 *path, int idx)
  {
    return to_c((*from_c(path))[idx]);
  }

  ClipperPointD clipper_pathd_get_point(ClipperPathD *path, int idx)
  {
    return to_c((*from_c(path))[idx]);
  }

  ClipperPoint64 *clipper_path64_to_points(void *mem, ClipperPath64 *path)
  {
    copy_path_points<Path64>(mem, path);
    return reinterpret_cast<ClipperPoint64 *>(mem);
  }

  ClipperPointD *clipper_pathd_to_points(void *mem, ClipperPathD *path)
  {
    copy_path_points<PathD>(mem, path);
    return reinterpret_cast<ClipperPointD *>(mem);
  }

  size_t clipper_paths64_length(ClipperPaths64 *paths)
  {
    return from_c(paths)->size();
  }

  size_t clipper_pathsd_length(ClipperPathsD *paths)
  {
    return from_c(paths)->size();
  }

  size_t *clipper_paths64_lengths(void *mem, ClipperPaths64 *paths)
  {
    return write_lengths(mem, paths);
  }

  size_t *clipper_pathsd_lengths(void *mem, ClipperPathsD *paths)
  {
    return write_lengths(mem, paths);
  }

  size_t clipper_paths64_path_length(ClipperPaths64 *paths, int idx)
  {
    return (*from_c(paths))[idx].size();
  }

  size_t clipper_pathsd_path_length(ClipperPathsD *paths, int idx)
  {
    return (*from_c(paths))[idx].size();
  }

  ClipperPath64 *clipper_paths64_get_path(void *mem, ClipperPaths64 *paths,
                                          int idx)
  {
    return emplace_c<Path64>(mem, (*from_c(paths))[idx]);
  }

  ClipperPathD *clipper_pathsd_get_path(void *mem, ClipperPathsD *paths,
                                        int idx)
  {
    return emplace_c<PathD>(mem, (*from_c(paths))[idx]);
  }

  ClipperPoint64 clipper_paths64_get_point(ClipperPaths64 *paths, int path_idx,
                                           int point_idx)
  {
    return to_c((*from_c(paths))[path_idx][point_idx]);
  }

  ClipperPointD clipper_pathsd_get_point(ClipperPathsD *paths, int path_idx,
                                         int point_idx)
  {
    return to_c((*from_c(paths))[path_idx][point_idx]);
  }

  ClipperPoint64 **clipper_paths64_to_points(void **mem, ClipperPaths64 *paths)
  {
    return copy_paths_to_points<ClipperPoint64>(mem, paths);
  }

  ClipperPointD **clipper_pathsd_to_points(void **mem, ClipperPathsD *paths)
  {
    return copy_paths_to_points<ClipperPointD>(mem, paths);
  }

  // Path Transforms

  ClipperPath64 *clipper_path64_translate(void *mem, ClipperPath64 *path,
                                          int64_t dx, int64_t dy)
  {
    return emplace_c_with<Path64>(mem, [&]() -> Path64 {
      const auto &src = *from_c(path);
      Path64 out;
      out.reserve(src.size());
      for (const auto &pt : src)
      {
        out.emplace_back(saturating_add_i64(pt.x, dx),
                         saturating_add_i64(pt.y, dy));
      }
      return out;
    });
  }

  ClipperPathD *clipper_pathd_translate(void *mem, ClipperPathD *path, double dx,
                                        double dy)
  {
    return emplace_c_with<PathD>(
        mem, [&] { return TranslatePath(*from_c(path), dx, dy); });
  }

  ClipperPaths64 *clipper_paths64_translate(void *mem, ClipperPaths64 *paths,
                                            int64_t dx, int64_t dy)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      const auto &src_paths = *from_c(paths);
      Paths64 out;
      out.reserve(src_paths.size());
      for (const auto &src : src_paths)
      {
        Path64 dst;
        dst.reserve(src.size());
        for (const auto &pt : src)
        {
          dst.emplace_back(saturating_add_i64(pt.x, dx),
                           saturating_add_i64(pt.y, dy));
        }
        out.push_back(std::move(dst));
      }
      return out;
    });
  }

  ClipperPathsD *clipper_pathsd_translate(void *mem, ClipperPathsD *paths,
                                          double dx, double dy)
  {
    return emplace_c_with<PathsD>(
        mem, [&] { return TranslatePaths(*from_c(paths), dx, dy); });
  }

  ClipperPath64 *clipper_path64_scale(void *mem, ClipperPath64 *path, double sx,
                                      double sy, int *error_code)
  {
    return scale_guarded<Path64>(
        mem, sx, sy, error_code,
        [&] { return path_fits_scaled_i64(*from_c(path), sx, sy); },
        [&](int &err) {
          return ScalePath<int64_t, int64_t>(*from_c(path), sx, sy, err);
        });
  }

  ClipperPathD *clipper_pathd_scale(void *mem, ClipperPathD *path, double sx,
                                    double sy, int *error_code)
  {
    return scale_guarded<PathD>(
        mem, sx, sy, error_code, [] { return true; },
        [&](int &err) {
          return ScalePath<double, double>(*from_c(path), sx, sy, err);
        });
  }

  ClipperPaths64 *clipper_paths64_scale(void *mem, ClipperPaths64 *paths,
                                        double sx, double sy, int *error_code)
  {
    return scale_guarded<Paths64>(
        mem, sx, sy, error_code,
        [&] { return paths_fits_scaled_i64(*from_c(paths), sx, sy); },
        [&](int &err) {
          return ScalePaths<int64_t, int64_t>(*from_c(paths), sx, sy, err);
        });
  }

  ClipperPathsD *clipper_pathsd_scale(void *mem, ClipperPathsD *paths, double sx,
                                      double sy, int *error_code)
  {
    return scale_guarded<PathsD>(
        mem, sx, sy, error_code, [] { return true; },
        [&](int &err) {
          return ScalePaths<double, double>(*from_c(paths), sx, sy, err);
        });
  }

  ClipperPath64 *clipper_path64_trim_collinear(void *mem, ClipperPath64 *path,
                                               int is_open_path)
  {
    return map_path64_half(mem, path, 0.0, [&](const Path64 &p) {
      return TrimCollinear(p, is_open_path);
    });
  }

  ClipperPathD *clipper_pathd_trim_collinear(void *mem, ClipperPathD *path,
                                             int precision, int is_open_path)
  {
    return emplace_c_with<PathD>(mem, [&]() -> PathD {
      if (!precision_in_range(precision))
      {
        return {};
      }
      const double scale = std::pow(10.0, precision);
      if (!path_fits_scaled_i64(*from_c(path), scale, scale))
      {
        return {};
      }
      return TrimCollinear(*from_c(path), precision, is_open_path);
    });
  }

  ClipperPath64 *clipper_path64_simplify(void *mem, ClipperPath64 *path,
                                         double epsilon, int is_open_path)
  {
    return map_path64_half(mem, path, epsilon, [&](const Path64 &p) {
      return SimplifyPath(p, epsilon, is_open_path);
    });
  }

  ClipperPathD *clipper_pathd_simplify(void *mem, ClipperPathD *path,
                                       double epsilon, int is_open_path)
  {
    return map_d_finite<PathD>(mem, path, epsilon, [&](const PathD &p) {
      return SimplifyPath(p, epsilon, is_open_path);
    });
  }

  ClipperPaths64 *clipper_paths64_simplify(void *mem, ClipperPaths64 *paths,
                                           double epsilon, int is_open_paths)
  {
    return map_paths64_half(mem, paths, epsilon, [&](const Path64 &p) {
      return SimplifyPath(p, epsilon, is_open_paths);
    });
  }

  ClipperPathsD *clipper_pathsd_simplify(void *mem, ClipperPathsD *paths,
                                         double epsilon, int is_open_paths)
  {
    return map_d_finite<PathsD>(mem, paths, epsilon, [&](const PathsD &ps) {
      return SimplifyPaths(ps, epsilon, is_open_paths);
    });
  }

  ClipperPath64 *clipper_path64_ramer_douglas_peucker(void *mem,
                                                      ClipperPath64 *path,
                                                      double epsilon)
  {
    return map_path64_half(mem, path, epsilon, [&](const Path64 &p) {
      return RamerDouglasPeucker(p, epsilon);
    });
  }

  ClipperPathD *clipper_pathd_ramer_douglas_peucker(void *mem, ClipperPathD *path,
                                                    double epsilon)
  {
    return map_d_finite<PathD>(mem, path, epsilon, [&](const PathD &p) {
      return RamerDouglasPeucker(p, epsilon);
    });
  }

  ClipperPaths64 *clipper_paths64_ramer_douglas_peucker(void *mem,
                                                        ClipperPaths64 *paths,
                                                        double epsilon)
  {
    return map_paths64_half(mem, paths, epsilon, [&](const Path64 &p) {
      return RamerDouglasPeucker(p, epsilon);
    });
  }

  ClipperPathsD *clipper_pathsd_ramer_douglas_peucker(void *mem,
                                                      ClipperPathsD *paths,
                                                      double epsilon)
  {
    return map_d_finite<PathsD>(mem, paths, epsilon, [&](const PathsD &ps) {
      return RamerDouglasPeucker(ps, epsilon);
    });
  }

  ClipperPath64 *clipper_path64_strip_near_equal(void *mem, ClipperPath64 *path,
                                                 double max_dist_sqrd,
                                                 int is_closed_path)
  {
    return map_path64_half(mem, path, max_dist_sqrd, [&](const Path64 &p) {
      return StripNearEqual(p, max_dist_sqrd, is_closed_path);
    });
  }

  ClipperPathD *clipper_pathd_strip_near_equal(void *mem, ClipperPathD *path,
                                               double max_dist_sqrd,
                                               int is_closed_path)
  {
    return map_d_finite<PathD>(mem, path, max_dist_sqrd, [&](const PathD &p) {
      return StripNearEqual(p, max_dist_sqrd, is_closed_path);
    });
  }

  ClipperPaths64 *clipper_paths64_strip_near_equal(void *mem,
                                                   ClipperPaths64 *paths,
                                                   double max_dist_sqrd,
                                                   int is_closed_paths)
  {
    return map_paths64_half(mem, paths, max_dist_sqrd, [&](const Path64 &p) {
      return StripNearEqual(p, max_dist_sqrd, is_closed_paths);
    });
  }

  ClipperPathsD *clipper_pathsd_strip_near_equal(void *mem, ClipperPathsD *paths,
                                                 double max_dist_sqrd,
                                                 int is_closed_paths)
  {
    return map_d_finite<PathsD>(mem, paths, max_dist_sqrd, [&](const PathsD &ps) {
      return StripNearEqual(ps, max_dist_sqrd, is_closed_paths);
    });
  }

  void clipper_path64_strip_duplicates(ClipperPath64 *path, int is_closed_path)
  {
    StripDuplicates(*from_c(path), is_closed_path);
  }

  void clipper_pathd_strip_duplicates(ClipperPathD *path, int is_closed_path)
  {
    StripDuplicates(*from_c(path), is_closed_path);
  }

  void clipper_paths64_strip_duplicates(ClipperPaths64 *paths,
                                        int is_closed_paths)
  {
    StripDuplicates(*from_c(paths), is_closed_paths);
  }

  void clipper_pathsd_strip_duplicates(ClipperPathsD *paths,
                                       int is_closed_paths)
  {
    StripDuplicates(*from_c(paths), is_closed_paths);
  }

  // Path Conversions

  ClipperPath64 *clipper_pathd_to_path64(void *mem, ClipperPathD *path)
  {
    return emplace_c_with<Path64>(mem, [&]() -> Path64 {
      return pathd_fits_i64(*from_c(path))
                 ? TransformPath<int64_t, double>(*from_c(path))
                 : Path64();
    });
  }

  ClipperPathD *clipper_path64_to_pathd(void *mem, ClipperPath64 *path)
  {
    return emplace_c_with<PathD>(
        mem, [&] { return TransformPath<double, int64_t>(*from_c(path)); });
  }

  ClipperPaths64 *clipper_pathsd_to_paths64(void *mem, ClipperPathsD *paths)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      return pathsd_fits_i64(*from_c(paths))
                 ? TransformPaths<int64_t, double>(*from_c(paths))
                 : Paths64();
    });
  }

  ClipperPathsD *clipper_paths64_to_pathsd(void *mem, ClipperPaths64 *paths)
  {
    return emplace_c_with<PathsD>(
        mem, [&] { return TransformPaths<double, int64_t>(*from_c(paths)); });
  }

  ClipperPath64 *clipper_scale_pathd_to_path64(void *mem, ClipperPathD *path,
                                               double sx, double sy,
                                               int *error_code)
  {
    return scale_guarded<Path64>(
        mem, sx, sy, error_code,
        [&] { return path_fits_scaled_i64(*from_c(path), sx, sy); },
        [&](int &err) {
          return ScalePath<int64_t, double>(*from_c(path), sx, sy, err);
        });
  }

  ClipperPathD *clipper_scale_path64_to_pathd(void *mem, ClipperPath64 *path,
                                              double sx, double sy,
                                              int *error_code)
  {
    return scale_guarded<PathD>(
        mem, sx, sy, error_code, [] { return true; },
        [&](int &err) {
          return ScalePath<double, int64_t>(*from_c(path), sx, sy, err);
        });
  }

  ClipperPaths64 *clipper_scale_pathsd_to_paths64(void *mem, ClipperPathsD *paths,
                                                  double sx, double sy,
                                                  int *error_code)
  {
    return scale_guarded<Paths64>(
        mem, sx, sy, error_code,
        [&] { return paths_fits_scaled_i64(*from_c(paths), sx, sy); },
        [&](int &err) {
          return ScalePaths<int64_t, double>(*from_c(paths), sx, sy, err);
        });
  }

  ClipperPathsD *clipper_scale_paths64_to_pathsd(void *mem, ClipperPaths64 *paths,
                                                 double sx, double sy,
                                                 int *error_code)
  {
    return scale_guarded<PathsD>(
        mem, sx, sy, error_code, [] { return true; },
        [&](int &err) {
          return ScalePaths<double, int64_t>(*from_c(paths), sx, sy, err);
        });
  }

  // Minkowski

  ClipperPaths64 *clipper_path64_minkowski_sum(void *mem, ClipperPath64 *pattern,
                                               ClipperPath64 *path,
                                               int is_closed)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      return clipper2c_guards::minkowski_path64_in_range(*from_c(pattern),
                                                         *from_c(path), true)
                 ? MinkowskiSum(*from_c(pattern), *from_c(path), is_closed)
                 : Paths64();
    });
  }

  ClipperPathsD *clipper_pathd_minkowski_sum(void *mem, ClipperPathD *pattern,
                                             ClipperPathD *path, int is_closed,
                                             int precision)
  {
    return emplace_c_with<PathsD>(mem, [&]() -> PathsD {
      if (!precision_in_range(precision))
      {
        return {};
      }
      const double scale = std::pow(10.0, precision);
      return clipper2c_guards::minkowski_pathd_in_range(*from_c(pattern),
                                                        *from_c(path), scale,
                                                        true)
                 ? MinkowskiSum(*from_c(pattern), *from_c(path), is_closed,
                                precision)
                 : PathsD();
    });
  }

  ClipperPaths64 *clipper_path64_minkowski_diff(void *mem, ClipperPath64 *pattern,
                                                ClipperPath64 *path,
                                                int is_closed)
  {
    return emplace_c_with<Paths64>(mem, [&]() -> Paths64 {
      return clipper2c_guards::minkowski_path64_in_range(*from_c(pattern),
                                                         *from_c(path), false)
                 ? MinkowskiDiff(*from_c(pattern), *from_c(path), is_closed)
                 : Paths64();
    });
  }

  ClipperPathsD *clipper_pathd_minkowski_diff(void *mem, ClipperPathD *pattern,
                                              ClipperPathD *path, int is_closed,
                                              int precision)
  {
    return emplace_c_with<PathsD>(mem, [&]() -> PathsD {
      if (!precision_in_range(precision))
      {
        return {};
      }
      const double scale = std::pow(10.0, precision);
      return clipper2c_guards::minkowski_pathd_in_range(*from_c(pattern),
                                                        *from_c(path), scale,
                                                        false)
                 ? MinkowskiDiff(*from_c(pattern), *from_c(path), is_closed,
                                 precision)
                 : PathsD();
    });
  }

  ClipperPaths64 *clipper_paths64_minkowski_sum(void *mem, ClipperPath64 *pattern,
                                                ClipperPaths64 *paths,
                                                int is_closed,
                                                ClipperFillRule fillrule)
  {
    return minkowski_paths64_impl(mem, pattern, paths, is_closed, fillrule,
                                  true);
  }

  ClipperPaths64 *clipper_paths64_minkowski_diff(void *mem,
                                                 ClipperPath64 *pattern,
                                                 ClipperPaths64 *paths,
                                                 int is_closed,
                                                 ClipperFillRule fillrule)
  {
    return minkowski_paths64_impl(mem, pattern, paths, is_closed, fillrule,
                                  false);
  }

  ClipperPathsD *clipper_pathsd_minkowski_sum(void *mem, ClipperPathD *pattern,
                                              ClipperPathsD *paths, int is_closed,
                                              int precision,
                                              ClipperFillRule fillrule)
  {
    return minkowski_pathsd_impl(mem, pattern, paths, is_closed, precision,
                                 fillrule, true);
  }

  ClipperPathsD *clipper_pathsd_minkowski_diff(void *mem, ClipperPathD *pattern,
                                               ClipperPathsD *paths,
                                               int is_closed, int precision,
                                               ClipperFillRule fillrule)
  {
    return minkowski_pathsd_impl(mem, pattern, paths, is_closed, precision,
                                 fillrule, false);
  }

  // Geometry

  double clipper_point64_distance(ClipperPoint64 a, ClipperPoint64 b)
  {
    return std::sqrt(point64_distance_sqr(a, b));
  }

  double clipper_pointd_distance(ClipperPointD a, ClipperPointD b)
  {
    return std::sqrt(pointd_distance_sqr(a, b));
  }

  int clipper_point64_near_collinear(ClipperPoint64 a, ClipperPoint64 b,
                                     ClipperPoint64 c,
                                     double sin_sqrd_min_angle_rads)
  {
    const double denom = point64_distance_sqr(a, b) * point64_distance_sqr(b, c);
    if (denom == 0.0)
    {
      return 1;
    }
    const double cp = std::abs(point64_cross_product(a, b, c));
    return (cp * cp) / denom < sin_sqrd_min_angle_rads;
  }

  int clipper_pointd_near_collinear(ClipperPointD a, ClipperPointD b,
                                    ClipperPointD c,
                                    double sin_sqrd_min_angle_rads)
  {
    const double denom = pointd_distance_sqr(a, b) * pointd_distance_sqr(b, c);
    if (denom == 0.0)
    {
      return 1;
    }
    const double cp = std::abs(pointd_cross_product(a, b, c));
    return (cp * cp) / denom < sin_sqrd_min_angle_rads;
  }

  double clipper_pathd_area(ClipperPathD *path) { return Area(*from_c(path)); }

  double clipper_path64_area(ClipperPath64 *path)
  {
    return clipper2c_guards::area_path64_safe(*from_c(path));
  }

  double clipper_pathsd_area(ClipperPathsD *paths)
  {
    return Area(*from_c(paths));
  }

  double clipper_paths64_area(ClipperPaths64 *paths)
  {
    return clipper2c_guards::area_paths64_safe(*from_c(paths));
  }

  int clipper_pathd_is_positive(ClipperPathD *path)
  {
    return IsPositive(*from_c(path));
  }

  int clipper_path64_is_positive(ClipperPath64 *path)
  {
    return clipper2c_guards::area_path64_safe(*from_c(path)) >= 0.0;
  }

  ClipperPointInPolygonResult clipper_point_in_pathd(ClipperPathD *path,
                                                     ClipperPointD pt)
  {
    if (!clipper2c_guards::pointd_in_max_coord(pt.x, pt.y) ||
        !clipper2c_guards::pathd_in_max_coord(*from_c(path)))
    {
      return to_c(PointInPolygonResult::IsOutside);
    }
    return to_c(PointInPolygon(from_c(pt), *from_c(path)));
  }

  ClipperPointInPolygonResult clipper_point_in_path64(ClipperPath64 *path,
                                                      ClipperPoint64 pt)
  {
    const auto &p = *from_c(path);
    return to_c(clipper2c_guards::point_in_polygon64_safe(p.data(), p.size(),
                                                          from_c(pt)));
  }

  // memory size

  size_t clipper_path64_size() { return sizeof(Path64); }
  size_t clipper_pathd_size() { return sizeof(PathD); }
  size_t clipper_paths64_size() { return sizeof(Paths64); }
  size_t clipper_pathsd_size() { return sizeof(PathsD); }
  size_t clipper_rect64_size() { return sizeof(Rect64); }
  size_t clipper_rectd_size() { return sizeof(RectD); }
  size_t clipper_polytree64_size() { return sizeof(PolyTree64); }
  size_t clipper_polytreed_size() { return sizeof(PolyTreeD); }
  size_t clipper_clipper64_size() { return sizeof(Clipper64); }
  size_t clipper_clipperd_size() { return sizeof(ClipperDHandle); }
  size_t clipper_clipperoffset_size() { return sizeof(ClipperOffsetHandle); }
  size_t clipper_svgwriter_size() { return sizeof(SvgWriter); }
  size_t clipper_svgreader_size() { return sizeof(SvgReader); }

  // destruction

  void clipper_destruct_path64(ClipperPath64 *p)
  {
    if (p != nullptr)
      from_c(p)->~Path64();
  }
  void clipper_destruct_pathd(ClipperPathD *p)
  {
    if (p != nullptr)
      from_c(p)->~PathD();
  }
  void clipper_destruct_paths64(ClipperPaths64 *p)
  {
    if (p != nullptr)
      from_c(p)->~Paths64();
  }
  void clipper_destruct_pathsd(ClipperPathsD *p)
  {
    if (p != nullptr)
      from_c(p)->~PathsD();
  }
  void clipper_destruct_rect64(ClipperRect64 *p)
  {
    if (p != nullptr)
      from_c(p)->~Rect64();
  }
  void clipper_destruct_rectd(ClipperRectD *p)
  {
    if (p != nullptr)
      from_c(p)->~RectD();
  }
  void clipper_destruct_polytree64(ClipperPolyTree64 *p)
  {
    if (p != nullptr)
      from_c(p)->~PolyTree64();
  }
  void clipper_destruct_polytreed(ClipperPolyTreeD *p)
  {
    if (p != nullptr)
      from_c(p)->~PolyTreeD();
  }
  void clipper_destruct_clipper64(ClipperClipper64 *p)
  {
    if (p != nullptr)
      from_c(p)->~Clipper64();
  }
  void clipper_destruct_clipperd(ClipperClipperD *p)
  {
    if (p != nullptr)
      from_c(p)->~ClipperDHandle();
  }
  void clipper_destruct_clipperoffset(ClipperClipperOffset *p)
  {
    if (p != nullptr)
      from_c(p)->~ClipperOffsetHandle();
  }
  void clipper_destruct_svgwriter(ClipperSvgWriter *p)
  {
    if (p != nullptr)
      from_c(p)->~SvgWriter();
  }
  void clipper_destruct_svgreader(ClipperSvgReader *p)
  {
    if (p != nullptr)
      from_c(p)->~SvgReader();
  }

  // pointer free + destruction
  void *clipper_allocate(size_t size) { return ::operator new(size, std::nothrow); }
  void clipper_delete_path64(ClipperPath64 *p) { delete from_c(p); }
  void clipper_delete_pathd(ClipperPathD *p) { delete from_c(p); }
  void clipper_delete_paths64(ClipperPaths64 *p) { delete from_c(p); }
  void clipper_delete_pathsd(ClipperPathsD *p) { delete from_c(p); }
  void clipper_delete_rect64(ClipperRect64 *p) { delete from_c(p); }
  void clipper_delete_rectd(ClipperRectD *p) { delete from_c(p); }
  void clipper_delete_polytree64(ClipperPolyTree64 *p) { delete from_c(p); }
  void clipper_delete_polytreed(ClipperPolyTreeD *p) { delete from_c(p); }
  void clipper_delete_clipper64(ClipperClipper64 *p) { delete from_c(p); }
  void clipper_delete_clipperd(ClipperClipperD *p) { delete from_c(p); }
  void clipper_delete_clipperoffset(ClipperClipperOffset *p) { delete from_c(p); }
  void clipper_delete_svgwriter(ClipperSvgWriter *p) { delete from_c(p); }
  void clipper_delete_svgreader(ClipperSvgReader *p) { delete from_c(p); }

#ifdef __cplusplus
}
#endif
