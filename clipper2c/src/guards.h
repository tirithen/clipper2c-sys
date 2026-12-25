#pragma once

#include <clipper2/clipper.h>

#include "types.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace clipper2c_guards
{
  constexpr int64_t kHalfInt64Max = INT64_MAX / 2;
  constexpr double kMaxRoundSteps = 1000000.0;
  constexpr double kMaxMiterLimit = 1e7;

  inline double diff_i64_to_double(int64_t a, int64_t b)
  {
    if (a >= b)
    {
      return static_cast<double>(static_cast<uint64_t>(a) -
                                 static_cast<uint64_t>(b));
    }
    return -static_cast<double>(static_cast<uint64_t>(b) -
                                static_cast<uint64_t>(a));
  }

  inline bool coord_in_range(int64_t v)
  {
    return v >= Clipper2Lib::MIN_COORD && v <= Clipper2Lib::MAX_COORD;
  }

  inline bool point64_in_range(ClipperPoint64 p)
  {
    return coord_in_range(p.x) && coord_in_range(p.y);
  }

  inline bool point64_in_range(const Clipper2Lib::Point64 &p)
  {
    return coord_in_range(p.x) && coord_in_range(p.y);
  }

  inline bool point64_in_half_i64(ClipperPoint64 p)
  {
    return p.x >= -kHalfInt64Max && p.x <= kHalfInt64Max &&
           p.y >= -kHalfInt64Max && p.y <= kHalfInt64Max;
  }

  inline bool point64_in_half_i64(const Clipper2Lib::Point64 &p)
  {
    return p.x >= -kHalfInt64Max && p.x <= kHalfInt64Max &&
           p.y >= -kHalfInt64Max && p.y <= kHalfInt64Max;
  }

  inline bool path64_in_range(const Clipper2Lib::Path64 &p)
  {
    for (const auto &pt : p)
    {
      if (!point64_in_range(pt))
      {
        return false;
      }
    }
    return true;
  }

  inline bool path64_in_range_max_abs(const Clipper2Lib::Path64 &p,
                                      int64_t &max_abs)
  {
    for (const auto &pt : p)
    {
      if (!point64_in_range(pt))
      {
        return false;
      }
      const int64_t ax = pt.x < 0 ? -pt.x : pt.x;
      const int64_t ay = pt.y < 0 ? -pt.y : pt.y;
      if (ax > max_abs)
      {
        max_abs = ax;
      }
      if (ay > max_abs)
      {
        max_abs = ay;
      }
    }
    return true;
  }

  inline bool paths64_in_range(const Clipper2Lib::Paths64 &ps)
  {
    for (const auto &p : ps)
    {
      if (!path64_in_range(p))
      {
        return false;
      }
    }
    return true;
  }

  inline bool paths64_in_range_max_abs(const Clipper2Lib::Paths64 &ps,
                                       int64_t &max_abs)
  {
    for (const auto &p : ps)
    {
      if (!path64_in_range_max_abs(p, max_abs))
      {
        return false;
      }
    }
    return true;
  }

  inline bool path64_in_half_i64(const Clipper2Lib::Path64 &p)
  {
    for (const auto &pt : p)
    {
      if (!point64_in_half_i64(pt))
      {
        return false;
      }
    }
    return true;
  }

  inline bool rect64_in_range(const Clipper2Lib::Rect64 &r)
  {
    return coord_in_range(r.left) && coord_in_range(r.top) &&
           coord_in_range(r.right) && coord_in_range(r.bottom);
  }

  inline bool double_fits_i64(double v)
  {
    return std::isfinite(v) && v >= -9223372036854775808.0 &&
           v < 9223372036854775808.0;
  }

  template <typename T>
  inline bool path_fits_scaled_i64(const Clipper2Lib::Path<T> &p, double sx,
                                   double sy)
  {
    if (!std::isfinite(sx) || !std::isfinite(sy))
    {
      return false;
    }
    for (const auto &pt : p)
    {
      const double dx = static_cast<double>(pt.x) * sx;
      const double dy = static_cast<double>(pt.y) * sy;
      if (!std::isfinite(dx) || !std::isfinite(dy) ||
          std::fabs(dx) > Clipper2Lib::max_coord ||
          std::fabs(dy) > Clipper2Lib::max_coord)
      {
        return false;
      }
    }
    return true;
  }

  template <typename T>
  inline bool paths_fits_scaled_i64(const Clipper2Lib::Paths<T> &ps, double sx,
                                    double sy)
  {
    if (!std::isfinite(sx) || !std::isfinite(sy))
    {
      return false;
    }
    for (const auto &p : ps)
    {
      if (!path_fits_scaled_i64(p, sx, sy))
      {
        return false;
      }
    }
    return true;
  }

  inline bool pathsd_fits_scaled_i64_max_abs(const Clipper2Lib::PathsD &ps,
                                             double scale, double &max_abs)
  {
    if (!std::isfinite(scale))
    {
      return false;
    }
    for (const auto &p : ps)
    {
      for (const auto &pt : p)
      {
        const double dx = pt.x * scale;
        const double dy = pt.y * scale;
        if (!std::isfinite(dx) || !std::isfinite(dy))
        {
          return false;
        }
        const double ax = std::fabs(dx);
        const double ay = std::fabs(dy);
        if (ax > Clipper2Lib::max_coord || ay > Clipper2Lib::max_coord)
        {
          return false;
        }
        if (ax > max_abs)
        {
          max_abs = ax;
        }
        if (ay > max_abs)
        {
          max_abs = ay;
        }
      }
    }
    return true;
  }

  inline bool pointd_in_max_coord(double x, double y)
  {
    return std::isfinite(x) && std::isfinite(y) &&
           std::fabs(x) <= Clipper2Lib::max_coord &&
           std::fabs(y) <= Clipper2Lib::max_coord;
  }

  inline bool pathd_in_max_coord(const Clipper2Lib::PathD &p)
  {
    for (const auto &pt : p)
    {
      if (!pointd_in_max_coord(pt.x, pt.y))
      {
        return false;
      }
    }
    return true;
  }

  inline bool precision_in_range(int precision)
  {
    return precision >= -Clipper2Lib::CLIPPER2_MAX_DEC_PRECISION &&
           precision <= Clipper2Lib::CLIPPER2_MAX_DEC_PRECISION;
  }

  inline double clipperd_scale_for_precision(int precision)
  {
    return std::pow(static_cast<double>(std::numeric_limits<double>::radix),
                    std::ilogb(std::pow(10.0, precision)) + 1);
  }

  inline double clamped_clipperd_scale(int precision)
  {
    const int clamped =
        precision > Clipper2Lib::CLIPPER2_MAX_DEC_PRECISION
            ? Clipper2Lib::CLIPPER2_MAX_DEC_PRECISION
            : (precision < -Clipper2Lib::CLIPPER2_MAX_DEC_PRECISION
                   ? -Clipper2Lib::CLIPPER2_MAX_DEC_PRECISION
                   : precision);
    return clipperd_scale_for_precision(clamped);
  }

  template <typename Pt>
  inline bool minkowski_points64_in_range(const Pt *pat_ptr, size_t pat_len,
                                          const Pt *path_ptr, size_t path_len,
                                          bool is_sum)
  {
    if (pat_ptr == nullptr || pat_len == 0 || path_ptr == nullptr ||
        path_len == 0)
    {
      return true;
    }
    int64_t pat_min_x = pat_ptr[0].x;
    int64_t pat_max_x = pat_ptr[0].x;
    int64_t pat_min_y = pat_ptr[0].y;
    int64_t pat_max_y = pat_ptr[0].y;
    for (size_t i = 0; i < pat_len; ++i)
    {
      const auto p = pat_ptr[i];
      if (!coord_in_range(p.x) || !coord_in_range(p.y))
      {
        return false;
      }
      pat_min_x = (std::min)(pat_min_x, p.x);
      pat_max_x = (std::max)(pat_max_x, p.x);
      pat_min_y = (std::min)(pat_min_y, p.y);
      pat_max_y = (std::max)(pat_max_y, p.y);
    }

    int64_t path_min_x = path_ptr[0].x;
    int64_t path_max_x = path_ptr[0].x;
    int64_t path_min_y = path_ptr[0].y;
    int64_t path_max_y = path_ptr[0].y;
    for (size_t i = 0; i < path_len; ++i)
    {
      const auto p = path_ptr[i];
      if (!coord_in_range(p.x) || !coord_in_range(p.y))
      {
        return false;
      }
      path_min_x = (std::min)(path_min_x, p.x);
      path_max_x = (std::max)(path_max_x, p.x);
      path_min_y = (std::min)(path_min_y, p.y);
      path_max_y = (std::max)(path_max_y, p.y);
    }

    if (is_sum)
    {
      return coord_in_range(path_min_x + pat_min_x) &&
             coord_in_range(path_max_x + pat_max_x) &&
             coord_in_range(path_min_y + pat_min_y) &&
             coord_in_range(path_max_y + pat_max_y);
    }
    return coord_in_range(path_min_x - pat_max_x) &&
           coord_in_range(path_max_x - pat_min_x) &&
           coord_in_range(path_min_y - pat_max_y) &&
           coord_in_range(path_max_y - pat_min_y);
  }

  inline bool minkowski_path64_in_range(const Clipper2Lib::Path64 &pat,
                                        const Clipper2Lib::Path64 &path,
                                        bool is_sum)
  {
    return minkowski_points64_in_range(pat.data(), pat.size(), path.data(),
                                       path.size(), is_sum);
  }

  inline bool minkowski_pathd_in_range(const Clipper2Lib::PathD &pat,
                                       const Clipper2Lib::PathD &path,
                                       double scale, bool is_sum)
  {
    if (!std::isfinite(scale) || pat.empty() || path.empty())
    {
      return false;
    }
    if (!path_fits_scaled_i64(pat, scale, scale) ||
        !path_fits_scaled_i64(path, scale, scale))
    {
      return false;
    }
    double pat_min_x = pat[0].x * scale;
    double pat_max_x = pat_min_x;
    double pat_min_y = pat[0].y * scale;
    double pat_max_y = pat_min_y;
    for (const auto &p : pat)
    {
      const double x = p.x * scale;
      const double y = p.y * scale;
      pat_min_x = (std::min)(pat_min_x, x);
      pat_max_x = (std::max)(pat_max_x, x);
      pat_min_y = (std::min)(pat_min_y, y);
      pat_max_y = (std::max)(pat_max_y, y);
    }
    double path_min_x = path[0].x * scale;
    double path_max_x = path_min_x;
    double path_min_y = path[0].y * scale;
    double path_max_y = path_min_y;
    for (const auto &p : path)
    {
      const double x = p.x * scale;
      const double y = p.y * scale;
      path_min_x = (std::min)(path_min_x, x);
      path_max_x = (std::max)(path_max_x, x);
      path_min_y = (std::min)(path_min_y, y);
      path_max_y = (std::max)(path_max_y, y);
    }
    const double lim = Clipper2Lib::max_coord;
    if (is_sum)
    {
      return std::fabs(path_min_x + pat_min_x) <= lim &&
             std::fabs(path_max_x + pat_max_x) <= lim &&
             std::fabs(path_min_y + pat_min_y) <= lim &&
             std::fabs(path_max_y + pat_max_y) <= lim;
    }
    return std::fabs(path_min_x - pat_max_x) <= lim &&
           std::fabs(path_max_x - pat_min_x) <= lim &&
           std::fabs(path_min_y - pat_max_y) <= lim &&
           std::fabs(path_max_y - pat_min_y) <= lim;
  }

  inline uint64_t abs_diff_i64(int64_t a, int64_t b, int &sign)
  {
    if (a == b)
    {
      sign = 0;
      return 0;
    }
    if (a > b)
    {
      sign = 1;
      return static_cast<uint64_t>(a) - static_cast<uint64_t>(b);
    }
    sign = -1;
    return static_cast<uint64_t>(b) - static_cast<uint64_t>(a);
  }

  template <typename Pt>
  inline int cross_product_sign_safe(const Pt &pt1, const Pt &pt2,
                                     const Pt &pt3)
  {
    int sa = 0, sb = 0, sc = 0, sd = 0;
    const uint64_t ma = abs_diff_i64(pt2.x, pt1.x, sa);
    const uint64_t mb = abs_diff_i64(pt3.y, pt2.y, sb);
    const uint64_t mc = abs_diff_i64(pt2.y, pt1.y, sc);
    const uint64_t md = abs_diff_i64(pt3.x, pt2.x, sd);
    const int sign_ab = sa * sb;
    const int sign_cd = sc * sd;
    if (sign_ab != sign_cd)
    {
      return sign_ab > sign_cd ? 1 : -1;
    }
    if (sign_ab == 0)
    {
      return 0;
    }
    const auto ab = Clipper2Lib::MultiplyUInt64(ma, mb);
    const auto cd = Clipper2Lib::MultiplyUInt64(mc, md);
    if (ab.hi == cd.hi && ab.lo == cd.lo)
    {
      return 0;
    }
    const bool ab_gt_cd = (ab.hi > cd.hi) || (ab.hi == cd.hi && ab.lo > cd.lo);
    return (ab_gt_cd == (sign_ab > 0)) ? 1 : -1;
  }

  template <typename Pt>
  inline Clipper2Lib::PointInPolygonResult point_in_polygon64_safe(
      const Pt *pts, size_t len, Pt pt)
  {
    using Clipper2Lib::PointInPolygonResult;
    if (pts == nullptr || len < 3)
    {
      return PointInPolygonResult::IsOutside;
    }

    int val = 0;
    const Pt *const cbegin = pts;
    const Pt *first = cbegin;
    const Pt *cend = cbegin + len;

    while (first != cend && first->y == pt.y)
    {
      ++first;
    }
    if (first == cend)
    {
      return PointInPolygonResult::IsOutside;
    }

    bool is_above = first->y < pt.y;
    const bool starting_above = is_above;
    const Pt *curr = first + 1;
    while (true)
    {
      if (curr == cend)
      {
        if (cend == first || first == cbegin)
        {
          break;
        }
        cend = first;
        curr = cbegin;
      }

      if (is_above)
      {
        while (curr != cend && curr->y < pt.y)
        {
          ++curr;
        }
        if (curr == cend)
        {
          continue;
        }
      }
      else
      {
        while (curr != cend && curr->y > pt.y)
        {
          ++curr;
        }
        if (curr == cend)
        {
          continue;
        }
      }

      const Pt *prev = (curr == cbegin) ? (cbegin + len - 1) : (curr - 1);

      if (curr->y == pt.y)
      {
        if (curr->x == pt.x ||
            (curr->y == prev->y && ((pt.x < prev->x) != (pt.x < curr->x))))
        {
          return PointInPolygonResult::IsOn;
        }
        ++curr;
        if (curr == first)
        {
          break;
        }
        continue;
      }

      if (pt.x < curr->x && pt.x < prev->x)
      {
        // only interested in edges crossing on the left
      }
      else if (pt.x > prev->x && pt.x > curr->x)
      {
        val = 1 - val;
      }
      else
      {
        const int d = cross_product_sign_safe(*prev, *curr, pt);
        if (d == 0)
        {
          return PointInPolygonResult::IsOn;
        }
        if ((d < 0) == is_above)
        {
          val = 1 - val;
        }
      }
      is_above = !is_above;
      ++curr;
    }

    if (is_above != starting_above)
    {
      cend = cbegin + len;
      if (curr == cend)
      {
        curr = cbegin;
      }
      const Pt *prev = (curr == cbegin) ? (cend - 1) : (curr - 1);
      const int d = cross_product_sign_safe(*prev, *curr, pt);
      if (d == 0)
      {
        return PointInPolygonResult::IsOn;
      }
      if ((d < 0) == is_above)
      {
        val = 1 - val;
      }
    }

    return (val == 0) ? PointInPolygonResult::IsOutside
                      : PointInPolygonResult::IsInside;
  }

  template <typename Pt>
  inline double area_points64_safe(const Pt *pts, size_t len)
  {
    if (pts == nullptr || len < 3)
    {
      return 0.0;
    }
    double a = (static_cast<double>(pts[len - 1].y) +
                static_cast<double>(pts[0].y)) *
               (static_cast<double>(pts[len - 1].x) -
                static_cast<double>(pts[0].x));
    for (size_t i = 0; i + 1 < len; ++i)
    {
      a += (static_cast<double>(pts[i].y) + static_cast<double>(pts[i + 1].y)) *
           (static_cast<double>(pts[i].x) - static_cast<double>(pts[i + 1].x));
    }
    return a * 0.5;
  }

  inline double area_path64_safe(const Clipper2Lib::Path64 &p)
  {
    return area_points64_safe(p.data(), p.size());
  }

  inline double area_paths64_safe(const Clipper2Lib::Paths64 &ps)
  {
    double total = 0.0;
    for (const auto &p : ps)
    {
      total += area_path64_safe(p);
    }
    return total;
  }

  inline double area_polytree64_safe(const Clipper2Lib::PolyPath64 &pp)
  {
    double total = area_path64_safe(pp.Polygon());
    for (const auto &child : pp)
    {
      total += area_polytree64_safe(*child);
    }
    return total;
  }

  inline bool polytree64_in_half_i64(const Clipper2Lib::PolyPath64 &pp)
  {
    if (!path64_in_half_i64(pp.Polygon()))
    {
      return false;
    }
    for (const auto &child : pp)
    {
      if (!polytree64_in_half_i64(*child))
      {
        return false;
      }
    }
    return true;
  }

  inline bool inflate_round_steps_safe(double abs_delta, double arc_tolerance)
  {
    if (abs_delta < 0.5 || arc_tolerance <= 1e-12)
    {
      return true;
    }
    const double arc_tol = (std::min)(abs_delta, arc_tolerance);
    const double cos_arg = 1.0 - (arc_tol / abs_delta);
    double steps_per_360;
    if (cos_arg >= 1.0)
    {
      steps_per_360 = abs_delta * Clipper2Lib::PI;
    }
    else
    {
      const double angle = std::acos(cos_arg);
      steps_per_360 = angle > 0.0
                          ? (std::min)(Clipper2Lib::PI / angle,
                                       abs_delta * Clipper2Lib::PI)
                          : (abs_delta * Clipper2Lib::PI);
    }
    if (!std::isfinite(steps_per_360) || steps_per_360 > kMaxRoundSteps)
    {
      return false;
    }
    if (steps_per_360 <= 2.0 &&
        Clipper2Lib::PI * std::sqrt(abs_delta) > kMaxRoundSteps)
    {
      return false;
    }
    return true;
  }

  inline double inflate_reach_mult(ClipperJoinType jt, ClipperEndType et)
  {
    return (jt == SQUARE_JOIN || jt == MITER_JOIN || et == SQUARE_END)
               ? 2.0
               : (jt == BEVEL_JOIN ? 1.5 : 1.0);
  }

  inline bool inflate_effective_miter_limit(double max_abs_coord,
                                            double abs_delta,
                                            ClipperJoinType jt,
                                            ClipperEndType et,
                                            double miter_limit,
                                            double &out_ml)
  {
    if (!std::isfinite(max_abs_coord) || max_abs_coord > Clipper2Lib::max_coord)
    {
      return false;
    }
    if (abs_delta < 0.5)
    {
      out_ml = miter_limit;
      return true;
    }
    const double reach_mult = inflate_reach_mult(jt, et);
    const double max_reach = Clipper2Lib::max_coord - max_abs_coord;
    if (reach_mult * abs_delta > max_reach)
    {
      return false;
    }
    if (jt == MITER_JOIN)
    {
      out_ml = (std::min)(miter_limit,
                          (std::min)(kMaxMiterLimit, max_reach / abs_delta));
    }
    else
    {
      out_ml = miter_limit;
    }
    return true;
  }
} // namespace clipper2c_guards
