#include <stddef.h>
#include <stdint.h>
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Boolean Operations

/**
 * One-shot boolean operation: returns the result of combining the
 * subject and clip paths according to the given clip type and fill
 * rule. For PolyTree output that preserves solid/hole nesting, see
 * clipper_paths64_boolean_op_tree.
 *
 * The returned ClipperPaths64 is placement-new constructed into `mem`
 * (allocate via clipper_allocate(clipper_paths64_size())) and must be
 * released with clipper_delete_paths64.
 */
ClipperPaths64 *clipper_paths64_boolean_op(void *mem, ClipperClipType cliptype,
                                           ClipperFillRule fillrule,
                                           ClipperPaths64 *subjects,
                                           ClipperPaths64 *clips);
/**
 * Like clipper_paths64_boolean_op but writes into a caller-provided
 * ClipperPolyTree64. Use this when you need to know which contours
 * are holes inside which solids — that nesting is lost in the flat
 * ClipperPaths64 form. `solution` is populated in place.
 */
void clipper_paths64_boolean_op_tree(ClipperClipType cliptype,
                                     ClipperFillRule fillrule,
                                     ClipperPaths64 *subjects,
                                     ClipperPaths64 *clips,
                                     ClipperPolyTree64 *solution);
ClipperPaths64 *clipper_paths64_intersect(void *mem, ClipperPaths64 *subjects,
                                          ClipperPaths64 *clips,
                                          ClipperFillRule fillrule);
ClipperPaths64 *clipper_paths64_union(void *mem, ClipperPaths64 *subjects,
                                      ClipperPaths64 *clips,
                                      ClipperFillRule fillrule);
ClipperPaths64 *clipper_paths64_difference(void *mem, ClipperPaths64 *subjects,
                                           ClipperPaths64 *clips,
                                           ClipperFillRule fillrule);
ClipperPaths64 *clipper_paths64_xor(void *mem, ClipperPaths64 *subjects,
                                    ClipperPaths64 *clips,
                                    ClipperFillRule fillrule);
/**
 * Decimal-coordinate version of clipper_paths64_boolean_op. The extra
 * `decimal_prec` argument is the precision passed to the underlying
 * ClipperClipperD; see the crate-level "_64 (i64) vs _D (f64) variants"
 * documentation for the precision / range / quantisation tradeoffs.
 */
ClipperPathsD *clipper_pathsd_boolean_op(void *mem, ClipperClipType cliptype,
                                         ClipperFillRule fillrule,
                                         ClipperPathsD *subjects,
                                         ClipperPathsD *clips,
                                         int decimal_prec);
/** Decimal-coordinate version of clipper_paths64_boolean_op_tree. */
void clipper_pathsd_boolean_op_tree(
    ClipperClipType cliptype, ClipperFillRule fillrule, ClipperPathsD *subjects,
    ClipperPathsD *clips, ClipperPolyTreeD *solution, int decimal_prec);
ClipperPathsD *clipper_pathsd_intersect(void *mem, ClipperPathsD *subjects,
                                        ClipperPathsD *clips,
                                        ClipperFillRule fillrule,
                                        int decimal_prec);
ClipperPathsD *clipper_pathsd_union(void *mem, ClipperPathsD *subjects,
                                    ClipperPathsD *clips,
                                    ClipperFillRule fillrule, int decimal_prec);
ClipperPathsD *clipper_pathsd_difference(void *mem, ClipperPathsD *subjects,
                                         ClipperPathsD *clips,
                                         ClipperFillRule fillrule,
                                         int decimal_prec);
ClipperPathsD *clipper_pathsd_xor(void *mem, ClipperPathsD *subjects,
                                  ClipperPathsD *clips,
                                  ClipperFillRule fillrule, int decimal_prec);

// Path Offsetting

ClipperPaths64 *clipper_paths64_inflate(void *mem, ClipperPaths64 *paths,
                                        double delta, ClipperJoinType jt,
                                        ClipperEndType et, double miter_limit);
ClipperPathsD *clipper_pathsd_inflate(void *mem, ClipperPathsD *paths,
                                      double delta, ClipperJoinType jt,
                                      ClipperEndType et, double miter_limit,
                                      int precision);

// Rect Clipping

ClipperRect64 *clipper_path64_bounds(void *mem, ClipperPath64 *path);
ClipperRectD *clipper_pathd_bounds(void *mem, ClipperPathD *path);
ClipperRect64 *clipper_paths64_bounds(void *mem, ClipperPaths64 *paths);
ClipperRectD *clipper_pathsd_bounds(void *mem, ClipperPathsD *paths);
ClipperPaths64 *clipper_path64_rect_clip(void *mem, ClipperRect64 *rect,
                                         ClipperPath64 *path);
ClipperPathsD *clipper_pathd_rect_clip(void *mem, ClipperRectD *rect,
                                       ClipperPathD *path, int precision);
ClipperPaths64 *clipper_paths64_rect_clip(void *mem, ClipperRect64 *rect,
                                          ClipperPaths64 *paths);
ClipperPathsD *clipper_pathsd_rect_clip(void *mem, ClipperRectD *rect,
                                        ClipperPathsD *paths, int precision);
ClipperPaths64 *clipper_path64_rect_clip_line(void *mem, ClipperRect64 *rect,
                                              ClipperPath64 *path);
ClipperPathsD *clipper_pathd_rect_clip_line(void *mem, ClipperRectD *rect,
                                            ClipperPathD *path, int precision);
ClipperPaths64 *clipper_paths64_rect_clip_lines(void *mem, ClipperRect64 *rect,
                                                ClipperPaths64 *paths);
ClipperPathsD *clipper_pathsd_rect_clip_lines(void *mem, ClipperRectD *rect,
                                              ClipperPathsD *paths,
                                              int precision);
// Path Constructors

ClipperPath64 *clipper_path64(void *mem);
ClipperPathD *clipper_pathd(void *mem);
ClipperPath64 *clipper_path64_of_points(void *mem, ClipperPoint64 *pts,
                                        size_t len_pts);
ClipperPathD *clipper_pathd_of_points(void *mem, ClipperPointD *pts,
                                      size_t len_pts);
void clipper_path64_add_point(ClipperPath64 *path, ClipperPoint64 pt);
void clipper_pathd_add_point(ClipperPathD *path, ClipperPointD pt);
void clipper_pathd_reserve(ClipperPathD *path, size_t size);
void clipper_path64_reserve(ClipperPath64 *path, size_t size);
ClipperPath64 *clipper_path64_ellipse(void *mem, ClipperPoint64 center,
                                      double radius_x, double radius_y,
                                      int steps);
ClipperPathD *clipper_pathd_ellipse(void *mem, ClipperPointD center,
                                    double radius_x, double radius_y,
                                    int steps);

ClipperPaths64 *clipper_paths64(void *mem);
ClipperPathsD *clipper_pathsd(void *mem);
ClipperPaths64 *clipper_paths64_of_paths(void *mem, ClipperPath64 **paths,
                                         size_t len_paths);
ClipperPathsD *clipper_pathsd_of_paths(void *mem, ClipperPathD **paths,
                                       size_t len_paths);
void clipper_paths64_add_path(ClipperPaths64 *paths, ClipperPath64 *p);
void clipper_pathsd_add_path(ClipperPathsD *paths, ClipperPathD *p);
void clipper_paths64_add_paths(ClipperPaths64 *a, ClipperPaths64 *b);
void clipper_pathsd_add_paths(ClipperPathsD *a, ClipperPathsD *b);
void clipper_pathsd_reserve(ClipperPathsD *paths, size_t size);
void clipper_paths64_reserve(ClipperPaths64 *paths, size_t size);

// Path Conversions (to C)

size_t clipper_path64_length(ClipperPath64 *path);
size_t clipper_pathd_length(ClipperPathD *path);
/**
 * Return the vertex at `idx` in `path`.
 *
 * Known limitation (fixed in 0.3.0): `idx` is a signed `int` (truncating
 * indices above `INT_MAX`) and is not bounds-checked; passing a negative or
 * out-of-range index is undefined behavior. Index parameters will switch to
 * `size_t` in 0.3.0.
 */
ClipperPoint64 clipper_path64_get_point(ClipperPath64 *path, int idx);
/**
 * Return the vertex at `idx` in `path`.
 *
 * Known limitation (fixed in 0.3.0): `idx` is a signed `int` (truncating
 * indices above `INT_MAX`) and is not bounds-checked; passing a negative or
 * out-of-range index is undefined behavior. Index parameters will switch to
 * `size_t` in 0.3.0.
 */
ClipperPointD clipper_pathd_get_point(ClipperPathD *path, int idx);
ClipperPoint64 *clipper_path64_to_points(void *mem, ClipperPath64 *path);
ClipperPointD *clipper_pathd_to_points(void *mem, ClipperPathD *path);
size_t clipper_paths64_length(ClipperPaths64 *paths);
size_t clipper_pathsd_length(ClipperPathsD *paths);
size_t *clipper_paths64_lengths(void *mem, ClipperPaths64 *paths);
size_t *clipper_pathsd_lengths(void *mem, ClipperPathsD *paths);
/**
 * Return the number of vertices in the path at `idx`.
 *
 * Known limitation (fixed in 0.3.0): `idx` is a signed `int` (truncating
 * indices above `INT_MAX`) and is not bounds-checked; passing a negative or
 * out-of-range index is undefined behavior. Index parameters will switch to
 * `size_t` in 0.3.0.
 */
size_t clipper_paths64_path_length(ClipperPaths64 *paths, int idx);
/**
 * Return the number of vertices in the path at `idx`.
 *
 * Known limitation (fixed in 0.3.0): `idx` is a signed `int` (truncating
 * indices above `INT_MAX`) and is not bounds-checked; passing a negative or
 * out-of-range index is undefined behavior. Index parameters will switch to
 * `size_t` in 0.3.0.
 */
size_t clipper_pathsd_path_length(ClipperPathsD *paths, int idx);
/**
 * Copy the path at `idx` into `mem` as a placement-new `ClipperPath64`.
 *
 * Known limitation (fixed in 0.3.0): `idx` is a signed `int` (truncating
 * indices above `INT_MAX`) and is not bounds-checked; passing a negative or
 * out-of-range index is undefined behavior. Index parameters will switch to
 * `size_t` in 0.3.0.
 */
ClipperPath64 *clipper_paths64_get_path(void *mem, ClipperPaths64 *paths,
                                        int idx);
/**
 * Copy the path at `idx` into `mem` as a placement-new `ClipperPathD`.
 *
 * Known limitation (fixed in 0.3.0): `idx` is a signed `int` (truncating
 * indices above `INT_MAX`) and is not bounds-checked; passing a negative or
 * out-of-range index is undefined behavior. Index parameters will switch to
 * `size_t` in 0.3.0.
 */
ClipperPathD *clipper_pathsd_get_path(void *mem, ClipperPathsD *paths, int idx);
/**
 * Return the vertex at `point_idx` in the path at `path_idx`.
 *
 * Known limitation (fixed in 0.3.0): `path_idx` and `point_idx` are signed
 * `int` (truncating indices above `INT_MAX`) and are not bounds-checked;
 * passing a negative or out-of-range index is undefined behavior. Index
 * parameters will switch to `size_t` in 0.3.0.
 */
ClipperPoint64 clipper_paths64_get_point(ClipperPaths64 *paths, int path_idx,
                                         int point_idx);
/**
 * Return the vertex at `point_idx` in the path at `path_idx`.
 *
 * Known limitation (fixed in 0.3.0): `path_idx` and `point_idx` are signed
 * `int` (truncating indices above `INT_MAX`) and are not bounds-checked;
 * passing a negative or out-of-range index is undefined behavior. Index
 * parameters will switch to `size_t` in 0.3.0.
 */
ClipperPointD clipper_pathsd_get_point(ClipperPathsD *paths, int path_idx,
                                       int point_idx);
ClipperPoint64 **clipper_paths64_to_points(void **mem, ClipperPaths64 *paths);
ClipperPointD **clipper_pathsd_to_points(void **mem, ClipperPathsD *paths);

// Path Transformations

ClipperPath64 *clipper_path64_translate(void *mem, ClipperPath64 *path,
                                        int64_t dx, int64_t dy);
ClipperPathD *clipper_pathd_translate(void *mem, ClipperPathD *path, double dx,
                                      double dy);
ClipperPaths64 *clipper_paths64_translate(void *mem, ClipperPaths64 *paths,
                                          int64_t dx, int64_t dy);
ClipperPathsD *clipper_pathsd_translate(void *mem, ClipperPathsD *paths,
                                        double dx, double dy);
ClipperPath64 *clipper_path64_scale(void *mem, ClipperPath64 *path, double sx,
                                    double sy, int *error_code);
ClipperPathD *clipper_pathd_scale(void *mem, ClipperPathD *path, double sx,
                                  double sy, int *error_code);
ClipperPaths64 *clipper_paths64_scale(void *mem, ClipperPaths64 *paths,
                                      double sx, double sy, int *error_code);
ClipperPathsD *clipper_pathsd_scale(void *mem, ClipperPathsD *paths, double sx,
                                    double sy, int *error_code);
ClipperPath64 *clipper_path64_trim_collinear(void *mem, ClipperPath64 *path,
                                             int is_open_path);
ClipperPathD *clipper_pathd_trim_collinear(void *mem, ClipperPathD *path,
                                           int precision, int is_open_path);
/**
 * Simplify a `ClipperPath64` with tolerance `epsilon`.
 *
 * Known bug (fixed in 0.3.0): `is_open_path` is forwarded directly to
 * Clipper2's `isClosedPath` parameter without negation (`0` simplifies as an
 * open path; non-zero simplifies as a closed path). This behavior is preserved
 * across `0.2.x` for backwards compatibility and will be fixed in 0.3.0. For
 * 64-bit paths, `clipper_simplify_paths64_slices` uses the documented polarity
 * (`0` = closed, non-zero = open).
 */
ClipperPath64 *clipper_path64_simplify(void *mem, ClipperPath64 *path,
                                       double epsilon, int is_open_path);
/**
 * Simplify a `ClipperPathD` with tolerance `epsilon`.
 *
 * Known bug (fixed in 0.3.0): `is_open_path` is forwarded directly to
 * Clipper2's `isClosedPath` parameter without negation (`0` simplifies as an
 * open path; non-zero simplifies as a closed path). This behavior is preserved
 * across `0.2.x` for backwards compatibility and will be fixed in 0.3.0.
 */
ClipperPathD *clipper_pathd_simplify(void *mem, ClipperPathD *path,
                                     double epsilon, int is_open_path);
/**
 * Simplify a `ClipperPaths64` with tolerance `epsilon`.
 *
 * Known bug (fixed in 0.3.0): `is_open_paths` is forwarded directly to
 * Clipper2's `isClosedPath` parameter without negation (`0` simplifies as an
 * open path; non-zero simplifies as a closed path). This behavior is preserved
 * across `0.2.x` for backwards compatibility and will be fixed in 0.3.0. For
 * 64-bit paths, `clipper_simplify_paths64_slices` uses the documented polarity
 * (`0` = closed, non-zero = open).
 */
ClipperPaths64 *clipper_paths64_simplify(void *mem, ClipperPaths64 *paths,
                                         double epsilon, int is_open_paths);
/**
 * Simplify a `ClipperPathsD` with tolerance `epsilon`.
 *
 * Known bug (fixed in 0.3.0): `is_open_paths` is forwarded directly to
 * Clipper2's `isClosedPath` parameter without negation (`0` simplifies as an
 * open path; non-zero simplifies as a closed path). This behavior is preserved
 * across `0.2.x` for backwards compatibility and will be fixed in 0.3.0.
 */
ClipperPathsD *clipper_pathsd_simplify(void *mem, ClipperPathsD *paths,
                                       double epsilon, int is_open_paths);
ClipperPath64 *clipper_path64_ramer_douglas_peucker(void *mem,
                                                    ClipperPath64 *path,
                                                    double epsilon);
ClipperPathD *clipper_pathd_ramer_douglas_peucker(void *mem, ClipperPathD *path,
                                                  double epsilon);
ClipperPaths64 *clipper_paths64_ramer_douglas_peucker(void *mem,
                                                      ClipperPaths64 *paths,
                                                      double epsilon);
ClipperPathsD *clipper_pathsd_ramer_douglas_peucker(void *mem,
                                                    ClipperPathsD *paths,
                                                    double epsilon);
ClipperPath64 *clipper_path64_strip_near_equal(void *mem, ClipperPath64 *path,
                                               double max_dist_sqrd,
                                               int is_closed_path);
ClipperPathD *clipper_pathd_strip_near_equal(void *mem, ClipperPathD *path,
                                             double max_dist_sqrd,
                                             int is_closed_path);
ClipperPaths64 *clipper_paths64_strip_near_equal(void *mem,
                                                 ClipperPaths64 *paths,
                                                 double max_dist_sqrd,
                                                 int is_closed_paths);
ClipperPathsD *clipper_pathsd_strip_near_equal(void *mem, ClipperPathsD *paths,
                                               double max_dist_sqrd,
                                               int is_closed_paths);
void clipper_path64_strip_duplicates(ClipperPath64 *path, int is_closed_path);
void clipper_pathd_strip_duplicates(ClipperPathD *path, int is_closed_path);
void clipper_paths64_strip_duplicates(ClipperPaths64 *paths,
                                      int is_closed_paths);
void clipper_pathsd_strip_duplicates(ClipperPathsD *paths, int is_closed_paths);

// Path Conversions

ClipperPathD *clipper_path64_to_pathd(void *mem, ClipperPath64 *path);
ClipperPath64 *clipper_pathd_to_path64(void *mem, ClipperPathD *path);
ClipperPathsD *clipper_paths64_to_pathsd(void *mem, ClipperPaths64 *paths);
ClipperPaths64 *clipper_pathsd_to_paths64(void *mem, ClipperPathsD *paths);
ClipperPathD *clipper_scale_path64_to_pathd(void *mem, ClipperPath64 *path,
                                            double sx, double sy,
                                            int *error_code);
ClipperPath64 *clipper_scale_pathd_to_path64(void *mem, ClipperPathD *path,
                                             double sx, double sy,
                                             int *error_code);
ClipperPathsD *clipper_scale_paths64_to_pathsd(void *mem, ClipperPaths64 *paths,
                                               double sx, double sy,
                                               int *error_code);
ClipperPaths64 *clipper_scale_pathsd_to_paths64(void *mem, ClipperPathsD *paths,
                                                double sx, double sy,
                                                int *error_code);

// Minkowski

/**
 * Minkowski sum: sweep the `pattern` polygon along `path`, returning
 * the union of all translated copies of `pattern` placed at every
 * vertex of `path`. Geometrically this is { a + b | a in pattern, b
 * in path } — useful when you need to grow a shape by an arbitrary
 * polygonal kernel rather than the radius-only kernel that
 * clipper_paths64_inflate offers.
 *
 * Set `is_closed` to non-zero when `path` is a closed polygon (the
 * usual case for boundary growth, configuration-space obstacles,
 * tool-clearance regions); set it to 0 when `path` is an open
 * polyline (drag-knife / profile-cutter centerlines, stroke
 * generation).
 *
 * The returned ClipperPaths64 is placement-new constructed into `mem`
 * (allocate via clipper_allocate(clipper_paths64_size())) and must be
 * released with clipper_delete_paths64. Multi-path output is normal:
 * the result can include holes (an outer ring plus inner rings) when
 * the swept region encloses a non-swept interior.
 */
ClipperPaths64 *clipper_path64_minkowski_sum(void *mem, ClipperPath64 *pattern,
                                             ClipperPath64 *path,
                                             int is_closed);
/**
 * Decimal-coordinate version of clipper_path64_minkowski_sum. The
 * `precision` argument selects how many fractional digits are
 * preserved when Clipper2 internally scales to integers, runs the
 * algorithm, and scales back; see the crate-level "_64 (i64) vs _D
 * (f64) variants" documentation for the precision / range / quantisation
 * tradeoffs. Two decimal places is upstream's default.
 */
ClipperPathsD *clipper_pathd_minkowski_sum(void *mem, ClipperPathD *pattern,
                                           ClipperPathD *path, int is_closed,
                                           int precision);
/**
 * Minkowski difference: like clipper_path64_minkowski_sum but
 * translates `pattern` by -p instead of +p at each vertex of `path`.
 * For a pattern that is symmetric about the origin (e.g. a centred
 * disc or square) sum and difference produce the same result; the
 * distinction matters as soon as the pattern is asymmetric, where
 * difference is the operation you want for "set of points x such
 * that x + pattern is contained in path" intuitions (robot-footprint
 * configuration space, tool-reachability inside a pocket).
 *
 * Same memory contract as clipper_path64_minkowski_sum.
 */
ClipperPaths64 *clipper_path64_minkowski_diff(void *mem, ClipperPath64 *pattern,
                                              ClipperPath64 *path,
                                              int is_closed);
/** Decimal-coordinate version of clipper_path64_minkowski_diff. See
 *  clipper_pathd_minkowski_sum for the meaning of `precision`. */
ClipperPathsD *clipper_pathd_minkowski_diff(void *mem, ClipperPathD *pattern,
                                            ClipperPathD *path, int is_closed,
                                            int precision);
/**
 * Multi-path variant of clipper_path64_minkowski_sum. The pattern is
 * a single path applied to every input path in `paths`; the per-path
 * results are unioned with `fillrule`, so this is exactly equivalent
 * to running clipper_path64_minkowski_sum once per input path and
 * unioning the outputs — provided here for the common case of a
 * scene-wide kernel sweep over many polygons.
 *
 * Same memory contract as clipper_path64_minkowski_sum.
 */
ClipperPaths64 *clipper_paths64_minkowski_sum(void *mem, ClipperPath64 *pattern,
                                              ClipperPaths64 *paths,
                                              int is_closed,
                                              ClipperFillRule fillrule);
/** Decimal-coordinate version of clipper_paths64_minkowski_sum. See
 *  clipper_pathd_minkowski_sum for the meaning of `precision`. */
ClipperPathsD *clipper_pathsd_minkowski_sum(void *mem, ClipperPathD *pattern,
                                            ClipperPathsD *paths, int is_closed,
                                            int precision,
                                            ClipperFillRule fillrule);
/** Multi-path variant of clipper_path64_minkowski_diff; same shape as
 *  clipper_paths64_minkowski_sum. */
ClipperPaths64 *clipper_paths64_minkowski_diff(void *mem,
                                               ClipperPath64 *pattern,
                                               ClipperPaths64 *paths,
                                               int is_closed,
                                               ClipperFillRule fillrule);
/** Decimal-coordinate version of clipper_paths64_minkowski_diff. See
 *  clipper_pathd_minkowski_sum for the meaning of `precision`. */
ClipperPathsD *clipper_pathsd_minkowski_diff(void *mem, ClipperPathD *pattern,
                                             ClipperPathsD *paths,
                                             int is_closed, int precision,
                                             ClipperFillRule fillrule);

// Geometry

double clipper_point64_distance(ClipperPoint64 a, ClipperPoint64 b);
double clipper_pointd_distance(ClipperPointD a, ClipperPointD b);
int clipper_point64_near_collinear(ClipperPoint64 a, ClipperPoint64 b,
                                   ClipperPoint64 c,
                                   double sin_sqrd_min_angle_rads);
int clipper_pointd_near_collinear(ClipperPointD a, ClipperPointD b,
                                  ClipperPointD c,
                                  double sin_sqrd_min_angle_rads);
double clipper_pathd_area(ClipperPathD *path);
double clipper_path64_area(ClipperPath64 *path);
double clipper_pathsd_area(ClipperPathsD *paths);
double clipper_paths64_area(ClipperPaths64 *paths);
int clipper_pathd_is_positive(ClipperPathD *path);
int clipper_path64_is_positive(ClipperPath64 *path);
ClipperPointInPolygonResult clipper_point_in_path64(ClipperPath64 *path,
                                                    ClipperPoint64 pt);
ClipperPointInPolygonResult clipper_point_in_pathd(ClipperPathD *path,
                                                   ClipperPointD pt);

// Class Interfaces

// PolyTree Constructors

ClipperPolyTree64 *clipper_polytree64(void *mem, ClipperPolyTree64 *parent);
ClipperPolyTreeD *clipper_polytreed(void *mem, ClipperPolyTreeD *parent);

// PolyTree64 Methods

const ClipperPolyTree64 *clipper_polytree64_parent(ClipperPolyTree64 *pt);
const ClipperPolyTree64 *clipper_polytree64_get_child(ClipperPolyTree64 *pt,
                                                      size_t idx);
ClipperPolyTree64 *clipper_polytree64_add_child(ClipperPolyTree64 *pt,
                                                ClipperPath64 *path);
void clipper_polytree64_clear(ClipperPolyTree64 *pt);
size_t clipper_polytree64_count(ClipperPolyTree64 *pt);
int clipper_polytree64_level(ClipperPolyTree64 *pt);
int clipper_polytree64_is_hole(ClipperPolyTree64 *pt);
ClipperPath64 *clipper_polytree64_polygon(void *mem, ClipperPolyTree64 *pt);
double clipper_polytree64_area(ClipperPolyTree64 *pt);
ClipperPaths64 *clipper_polytree64_to_paths(void *mem, ClipperPolyTree64 *pt);
int clipper_polytree64_fully_contains_children(ClipperPolyTree64 *pt);

// PolyTreeD Methods

const ClipperPolyTreeD *clipper_polytreed_parent(ClipperPolyTreeD *pt);
const ClipperPolyTreeD *clipper_polytreed_get_child(ClipperPolyTreeD *pt,
                                                    size_t idx);
void clipper_polytreed_set_inv_scale(ClipperPolyTreeD *pt, double value);
double clipper_polytreed_inv_scale(ClipperPolyTreeD *pt);
ClipperPolyTreeD *clipper_polytreed_add_child(ClipperPolyTreeD *pt,
                                              ClipperPath64 *path);
void clipper_polytreed_clear(ClipperPolyTreeD *pt);
size_t clipper_polytreed_count(ClipperPolyTreeD *pt);
int clipper_polytreed_level(ClipperPolyTreeD *pt);
int clipper_polytreed_is_hole(ClipperPolyTreeD *pt);
ClipperPathD *clipper_polytreed_polygon(void *mem, ClipperPolyTreeD *pt);
double clipper_polytreed_area(ClipperPolyTreeD *pt);
ClipperPathsD *clipper_polytreed_to_paths(void *mem, ClipperPolyTreeD *pt);

// Rect Constructors

ClipperRect64 *clipper_rect64(void *mem, int64_t left, int64_t top,
                              int64_t right, int64_t bottom);
ClipperRectD *clipper_rectd(void *mem, double left, double top, double right,
                            double bottom);

// Rect64 Methods

int64_t clipper_rect64_width(ClipperRect64 *r);
int64_t clipper_rect64_height(ClipperRect64 *r);
ClipperPoint64 clipper_rect64_midpoint(ClipperRect64 *r);
ClipperPath64 *clipper_rect64_as_path(void *mem, ClipperRect64 *r);
int clipper_rect64_contains_pt(ClipperRect64 *r, ClipperPoint64 pt);
int clipper_rect64_contains_rect(ClipperRect64 *a, ClipperRect64 *b);
void clipper_rect64_scale_mut(ClipperRect64 *r, double scale);
ClipperRect64 *clipper_rect64_scale(void *mem, ClipperRect64 *r, double scale);
int clipper_rect64_is_empty(ClipperRect64 *r);
int clipper_rect64_intersects(ClipperRect64 *a, ClipperRect64 *b);

// RectD Methods

double clipper_rectd_width(ClipperRectD *r);
double clipper_rectd_height(ClipperRectD *r);
ClipperPointD clipper_rectd_midpoint(ClipperRectD *r);
ClipperPathD *clipper_rectd_as_path(void *mem, ClipperRectD *r);
int clipper_rectd_contains_pt(ClipperRectD *r, ClipperPointD pt);
int clipper_rectd_contains_rect(ClipperRectD *a, ClipperRectD *b);
void clipper_rectd_scale_mut(ClipperRectD *r, double scale);
ClipperRectD *clipper_rectd_scale(void *mem, ClipperRectD *r, double scale);
int clipper_rectd_is_empty(ClipperRectD *r);
int clipper_rectd_intersects(ClipperRectD *a, ClipperRectD *b);

// Rect Conversions (to C)

struct ClipperRect64 clipper_rect64_to_struct(ClipperRect64 *rect);
struct ClipperRectD clipper_rectd_to_struct(ClipperRectD *rect);

// Clipper Contsructors

ClipperClipper64 *clipper_clipper64(void *mem);
ClipperClipperD *clipper_clipperd(void *mem, int precision);

// Clipper64 Setters / Getters

void clipper_clipper64_set_preserve_collinear(ClipperClipper64 *c, int t);
void clipper_clipper64_set_reverse_solution(ClipperClipper64 *c, int t);
int clipper_clipper64_get_preserve_collinear(ClipperClipper64 *c);
int clipper_clipper64_get_reverse_solution(ClipperClipper64 *c);
void clipper_clipper64_clear(ClipperClipper64 *c);

// ClipperD Setters / Getters
//
void clipper_clipperd_set_preserve_collinear(ClipperClipperD *c, int t);
void clipper_clipperd_set_reverse_solution(ClipperClipperD *c, int t);
int clipper_clipperd_get_preserve_collinear(ClipperClipperD *c);
int clipper_clipperd_get_reverse_solution(ClipperClipperD *c);
void clipper_clipperd_clear(ClipperClipperD *c);

// Clipper64 Methods

void clipper_clipper64_add_subject(ClipperClipper64 *c,
                                   ClipperPaths64 *subjects);
void clipper_clipper64_add_open_subject(ClipperClipper64 *c,
                                        ClipperPaths64 *open_subjects);
void clipper_clipper64_add_clip(ClipperClipper64 *c, ClipperPaths64 *clips);
/**
 * Run the configured boolean operation. Closed-path output is written
 * to `closed`; if open-path subjects were added via
 * clipper_clipper64_add_open_subject, their offset/intersected portions
 * land in `open`. Returns 1 on success, 0 on failure.
 *
 * For hierarchical (PolyTree) output preserving solid/hole nesting,
 * see clipper_clipper64_execute_tree_with_open.
 */
int clipper_clipper64_execute(ClipperClipper64 *c64, ClipperClipType ct,
                              ClipperFillRule fr, ClipperPaths64 *closed,
                              ClipperPaths64 *open);
/**
 * Like clipper_clipper64_execute, but writes closed-path output as a
 * hierarchical ClipperPolyTree64 instead of a flat ClipperPaths64.
 * Open-path output is not returned by this variant; use
 * clipper_clipper64_execute_tree_with_open if you need it.
 */
int clipper_clipper64_execute_tree(ClipperClipper64 *c64, ClipperClipType ct,
                                   ClipperFillRule fr, ClipperPolyTree64 *tree);
/**
 * Run the configured boolean operation, writing closed-path output as
 * a hierarchical ClipperPolyTree64 and open-path output (from
 * clipper_clipper64_add_open_subject) into the separate ClipperPaths64
 * `open`. Use this when you need to know which contours are holes
 * inside which solids — that nesting is lost in the flat output of
 * clipper_clipper64_execute.
 */
int clipper_clipper64_execute_tree_with_open(ClipperClipper64 *c64,
                                             ClipperClipType ct,
                                             ClipperFillRule fr,
                                             ClipperPolyTree64 *tree,
                                             ClipperPaths64 *open);

// ClipperD Methods

void clipper_clipperd_add_subject(ClipperClipperD *c, ClipperPathsD *subjects);
void clipper_clipperd_add_open_subject(ClipperClipperD *c,
                                       ClipperPathsD *open_subjects);
void clipper_clipperd_add_clip(ClipperClipperD *c, ClipperPathsD *clips);
/** Decimal-coordinate version of clipper_clipper64_execute. */
int clipper_clipperd_execute(ClipperClipperD *cD, ClipperClipType ct,
                             ClipperFillRule fr, ClipperPathsD *closed,
                             ClipperPathsD *open);
/** Decimal-coordinate version of clipper_clipper64_execute_tree. */
int clipper_clipperd_execute_tree(ClipperClipperD *cD, ClipperClipType ct,
                                  ClipperFillRule fr, ClipperPolyTreeD *tree);
/**
 * Decimal-coordinate version of clipper_clipper64_execute_tree_with_open.
 */
int clipper_clipperd_execute_tree_with_open(ClipperClipperD *cD,
                                            ClipperClipType ct,
                                            ClipperFillRule fr,
                                            ClipperPolyTreeD *tree,
                                            ClipperPathsD *open);

// ClipperOffset Constructors

ClipperClipperOffset *clipper_clipperoffset(void *mem, double miter_limit,
                                            double arc_tolerance,
                                            int preserve_collinear,
                                            int reverse_solution);

// ClipperOffset Setters / Getters

void clipper_clipperoffset_set_miter_limit(ClipperClipperOffset *c, double l);
void clipper_clipperoffset_set_arc_tolerance(ClipperClipperOffset *c, double t);
void clipper_clipperoffset_set_preserve_collinear(ClipperClipperOffset *c,
                                                  int t);
void clipper_clipperoffset_set_reverse_solution(ClipperClipperOffset *c, int t);
double clipper_clipperoffset_get_miter_limit(ClipperClipperOffset *c);
double clipper_clipperoffset_get_arc_tolerance(ClipperClipperOffset *c);
int clipper_clipperoffset_get_preserve_collinear(ClipperClipperOffset *c);
int clipper_clipperoffset_get_reverse_solution(ClipperClipperOffset *c);
int clipper_clipperoffset_error_code(ClipperClipperOffset *c);
void clipper_clipperoffset_clear(ClipperClipperOffset *c);

// ClipperOffset Methods

void clipper_clipperoffset_add_path64(ClipperClipperOffset *c, ClipperPath64 *p,
                                      ClipperJoinType jt, ClipperEndType et);
void clipper_clipperoffset_add_paths64(ClipperClipperOffset *c,
                                       ClipperPaths64 *p, ClipperJoinType jt,
                                       ClipperEndType et);
ClipperPaths64 *
clipper_clipperoffset_execute(void *mem, ClipperClipperOffset *c, double delta);

// SvgWriter

ClipperSvgWriter *clipper_svgwriter(void *mem, int precision);
ClipperFillRule clipper_svgwriter_fill_rule(ClipperSvgWriter *w);
void clipper_svgwriter_set_coords_style(ClipperSvgWriter *w,
                                        const char *font_name,
                                        uint32_t font_color,
                                        uint32_t font_size);
void clipper_svgwriter_add_text(ClipperSvgWriter *w, const char *text,
                                uint32_t font_color, uint32_t font_size, int x,
                                int y);
void clipper_svgwriter_add_path64(ClipperSvgWriter *w, ClipperPath64 *path,
                                  int is_open, ClipperFillRule fillrule,
                                  uint32_t brush_color, uint32_t pen_color,
                                  double pen_width, int show_coords);
void clipper_svgwriter_add_pathd(ClipperSvgWriter *w, ClipperPathD *path,
                                 int is_open, ClipperFillRule fillrule,
                                 uint32_t brush_color, uint32_t pen_color,
                                 double pen_width, int show_coords);
void clipper_svgwriter_add_paths64(ClipperSvgWriter *w, ClipperPaths64 *paths,
                                   int is_open, ClipperFillRule fillrule,
                                   uint32_t brush_color, uint32_t pen_color,
                                   double pen_width, int show_coords);
void clipper_svgwriter_add_pathsd(ClipperSvgWriter *w, ClipperPathsD *paths,
                                  int is_open, ClipperFillRule fillrule,
                                  uint32_t brush_color, uint32_t pen_color,
                                  double pen_width, int show_coords);
int clipper_svgwriter_save_to_file(ClipperSvgWriter *w, const char *filename,
                                   int max_width, int max_height, int margin);
void clipper_svgwriter_clear(ClipperSvgWriter *w);

// SvgReader

ClipperSvgReader *clipper_svgreader(void *mem);
void clipper_svgreader_load_from_file(ClipperSvgReader *r,
                                      const char *filename);
void clipper_svgreader_clear(ClipperSvgReader *r);
ClipperPathsD *clipper_svgreader_get_pathsd(void *mem, ClipperSvgReader *r);

// memory size

/**
 * Bytes required for placement-new construction of a ClipperPath64.
 *
 * The full clipper_X_size() family follows this pattern: allocate this
 * many bytes via clipper_allocate, hand the buffer to a constructor
 * like clipper_path64(mem) (which placement-news the C++ object — no
 * extra allocation), use the resulting handle, free with the matching
 * clipper_delete_path64. See the crate-level "Memory model" section
 * for the full lifecycle.
 */
size_t clipper_path64_size();
size_t clipper_pathd_size();
size_t clipper_paths64_size();
size_t clipper_pathsd_size();
size_t clipper_rect64_size();
size_t clipper_rectd_size();
size_t clipper_polytree64_size();
size_t clipper_polytreed_size();
size_t clipper_clipper64_size();
size_t clipper_clipperd_size();
size_t clipper_clipperoffset_size();
size_t clipper_svgwriter_size();
size_t clipper_svgreader_size();

// destruction

void clipper_destruct_path64(ClipperPath64 *p);
void clipper_destruct_pathd(ClipperPathD *p);
void clipper_destruct_paths64(ClipperPaths64 *p);
void clipper_destruct_pathsd(ClipperPathsD *p);
void clipper_destruct_rect64(ClipperRect64 *p);
void clipper_destruct_rectd(ClipperRectD *p);
void clipper_destruct_polytree64(ClipperPolyTree64 *p);
void clipper_destruct_polytreed(ClipperPolyTreeD *p);
void clipper_destruct_clipper64(ClipperClipper64 *p);
void clipper_destruct_clipperd(ClipperClipperD *p);
void clipper_destruct_clipperoffset(ClipperClipperOffset *p);
void clipper_destruct_svgwriter(ClipperSvgWriter *p);
void clipper_destruct_svgreader(ClipperSvgReader *p);

// pointer free + destruction

/**
 * Allocator paired with the clipper_delete_X / clipper_destruct_X
 * family. Returns raw bytes that must then be placement-new
 * constructed by a clipper_X(mem, ...) call before use.
 *
 * Memory from clipper_allocate must only be released through:
 *   - clipper_delete_X(handle): runs the C++ destructor and frees the
 *     allocation; the most common path.
 *   - clipper_destruct_X(handle) followed by your own free of the same
 *     pointer through this same allocator (advanced).
 *
 * Mixing with libc free or a different allocator is undefined
 * behaviour; the C++ side may use a non-system allocator.
 */
void* clipper_allocate(size_t size);

void clipper_delete_path64(ClipperPath64 *p);
void clipper_delete_pathd(ClipperPathD *p);
void clipper_delete_paths64(ClipperPaths64 *p);
void clipper_delete_pathsd(ClipperPathsD *p);
void clipper_delete_rect64(ClipperRect64 *p);
void clipper_delete_rectd(ClipperRectD *p);
void clipper_delete_polytree64(ClipperPolyTree64 *p);
void clipper_delete_polytreed(ClipperPolyTreeD *p);
void clipper_delete_clipper64(ClipperClipper64 *p);
void clipper_delete_clipperd(ClipperClipperD *p);
void clipper_delete_clipperoffset(ClipperClipperOffset *p);
void clipper_delete_svgwriter(ClipperSvgWriter *p);
void clipper_delete_svgreader(ClipperSvgReader *p);

// Bulk slice and stack-allocated one-shot 64-bit operations

/**
 * Run a one-shot boolean operation over borrowed 64-bit path slices without
 * allocating C++ handle objects. Closed output paths (and optional open output
 * paths when `open_cb` is non-null) are emitted synchronously via callbacks.
 * Returns 1 on success and 0 on failure.
 */
int clipper_boolean_op_64_slices(
    ClipperClipType ct, ClipperFillRule fr,
    const ClipperPath64Slice *subjects, size_t len_subjects,
    const ClipperPath64Slice *open_subjects, size_t len_open_subjects,
    const ClipperPath64Slice *clips, size_t len_clips,
    ClipperReserveCallback closed_reserve, ClipperPath64Callback closed_cb,
    void *closed_ctx, ClipperReserveCallback open_reserve,
    ClipperPath64Callback open_cb, void *open_ctx);
/**
 * Offset borrowed 64-bit path slices in one shot without allocating C++ handle
 * objects, emitting output paths synchronously via callbacks. Non-finite
 * parameters or out-of-range inputs emit no paths.
 */
void clipper_inflate_64_slices(const ClipperPath64Slice *paths,
                               size_t len_paths, double delta,
                               ClipperJoinType jt, ClipperEndType et,
                               double miter_limit, double arc_tolerance,
                               ClipperReserveCallback reserve_cb,
                               ClipperPath64Callback cb, void *ctx);
/**
 * Sweep `pat_ptr[..pat_len]` along `path_ptr[..path_len]` using Minkowski sum
 * (`is_sum != 0`) or difference (`is_sum == 0`), treating the path as closed
 * when `is_closed != 0`. Emits output paths synchronously via callbacks.
 */
void clipper_path64_minkowski_slice(const ClipperPoint64 *pat_ptr,
                                    size_t pat_len,
                                    const ClipperPoint64 *path_ptr,
                                    size_t path_len, int is_sum, int is_closed,
                                    ClipperReserveCallback reserve_cb,
                                    ClipperPath64Callback cb, void *ctx);
/**
 * Return the combined signed area of borrowed 64-bit path slices without
 * allocating C++ handle objects.
 */
double clipper_paths64_area_slices(const ClipperPath64Slice *slices,
                                   size_t len_slices);
/**
 * Test whether `pt` lies inside, outside, or on the boundary of the borrowed
 * 64-bit path `pts[..len]`.
 */
ClipperPointInPolygonResult clipper_point_in_path64_slice(
    const ClipperPoint64 *pts, size_t len, ClipperPoint64 pt);
/**
 * Simplify a slice of borrowed 64-bit paths and emit results via `cb`.
 *
 * `is_open` uses the documented polarity (`0` = closed, non-zero = open),
 * unlike the legacy `clipper_*_simplify` wrappers which preserve the inverted
 * `0.2.x` polarity until 0.3.0.
 */
void clipper_simplify_paths64_slices(const ClipperPath64Slice *slices,
                                     size_t len_slices, double epsilon,
                                     int is_open,
                                     ClipperReserveCallback reserve_cb,
                                     ClipperPath64Callback cb, void *ctx);

#ifdef __cplusplus
}
#endif
