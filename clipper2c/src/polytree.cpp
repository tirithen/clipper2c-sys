#include <clipper2/clipper.h>
#include <clipper2c.h>

#include "clipper2/clipper.engine.h"
#include "conv.h"
#include "guards.h"
#include "types.h"
#include <cmath>
#include <stdint.h>

using namespace Clipper2Lib;

#ifdef __cplusplus
extern "C" {
#endif

// Constructors

ClipperPolyTree64 *clipper_polytree64(void *mem, ClipperPolyTree64 *parent) {
  return emplace_c<PolyTree64>(mem, from_c(parent));
}

ClipperPolyTreeD *clipper_polytreed(void *mem, ClipperPolyTreeD *parent) {
  return emplace_c<PolyTreeD>(mem, from_c(parent));
}

// PolyTree64 methods

const ClipperPolyTree64 *clipper_polytree64_parent(ClipperPolyTree64 *pt) {
  return reinterpret_cast<const ClipperPolyTree64 *>(from_c(pt)->Parent());
}

const ClipperPolyTree64 *clipper_polytree64_get_child(ClipperPolyTree64 *pt,
                                                      size_t idx) {
  if (pt == nullptr || idx >= from_c(pt)->Count()) {
    return nullptr;
  }
  return reinterpret_cast<const ClipperPolyTree64 *>(from_c(pt)->Child(idx));
}

ClipperPolyTree64 *clipper_polytree64_add_child(ClipperPolyTree64 *pt,
                                                ClipperPath64 *path) {
  return to_c(from_c(pt)->AddChild(*from_c(path)));
}

void clipper_polytree64_clear(ClipperPolyTree64 *pt) { from_c(pt)->Clear(); }

size_t clipper_polytree64_count(ClipperPolyTree64 *pt) {
  return from_c(pt)->Count();
}

int clipper_polytree64_level(ClipperPolyTree64 *pt) {
  return from_c(pt)->Level();
}

int clipper_polytree64_is_hole(ClipperPolyTree64 *pt) {
  return from_c(pt)->IsHole();
}

ClipperPath64 *clipper_polytree64_polygon(void *mem, ClipperPolyTree64 *pt) {
  return emplace_c_with<Path64>(mem, [&] { return from_c(pt)->Polygon(); });
}

double clipper_polytree64_area(ClipperPolyTree64 *pt) {
  return clipper2c_guards::area_polytree64_safe(*from_c(pt));
}

ClipperPaths64 *clipper_polytree64_to_paths(void *mem, ClipperPolyTree64 *pt) {
  return emplace_c_with<Paths64>(
      mem, [&] { return PolyTreeToPaths64(*from_c(pt)); });
}

int clipper_polytree64_fully_contains_children(ClipperPolyTree64 *pt) {
  if (!clipper2c_guards::polytree64_in_half_i64(*from_c(pt))) {
    return 0;
  }
  return CheckPolytreeFullyContainsChildren(*from_c(pt));
}

// PolyTreeD methods

const ClipperPolyTreeD *clipper_polytreed_parent(ClipperPolyTreeD *pt) {
  return reinterpret_cast<const ClipperPolyTreeD *>(from_c(pt)->Parent());
}

const ClipperPolyTreeD *clipper_polytreed_get_child(ClipperPolyTreeD *pt,
                                                    size_t idx) {
  if (pt == nullptr || idx >= from_c(pt)->Count()) {
    return nullptr;
  }
  return reinterpret_cast<const ClipperPolyTreeD *>(from_c(pt)->Child(idx));
}

void clipper_polytreed_set_inv_scale(ClipperPolyTreeD *pt, double value) {
  if (!std::isfinite(value) || value == 0.0) {
    return;
  }
  from_c(pt)->SetScale(value);
}

double clipper_polytreed_inv_scale(ClipperPolyTreeD *pt) {
  return from_c(pt)->Scale();
}

ClipperPolyTreeD *clipper_polytreed_add_child(ClipperPolyTreeD *pt,
                                              ClipperPath64 *path) {
  return to_c(from_c(pt)->AddChild(*from_c(path)));
}

void clipper_polytreed_clear(ClipperPolyTreeD *pt) { from_c(pt)->Clear(); }

size_t clipper_polytreed_count(ClipperPolyTreeD *pt) {
  return from_c(pt)->Count();
}

int clipper_polytreed_level(ClipperPolyTreeD *pt) {
  return from_c(pt)->Level();
}

int clipper_polytreed_is_hole(ClipperPolyTreeD *pt) {
  return from_c(pt)->IsHole();
}

ClipperPathD *clipper_polytreed_polygon(void *mem, ClipperPolyTreeD *pt) {
  return emplace_c_with<PathD>(mem, [&] { return from_c(pt)->Polygon(); });
}

double clipper_polytreed_area(ClipperPolyTreeD *pt) {
  return from_c(pt)->Area();
}

ClipperPathsD *clipper_polytreed_to_paths(void *mem, ClipperPolyTreeD *pt) {
  return emplace_c_with<PathsD>(mem,
                                [&] { return PolyTreeToPathsD(*from_c(pt)); });
}

#ifdef __cplusplus
}
#endif
