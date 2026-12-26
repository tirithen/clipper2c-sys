#![no_main]

use std::ffi::c_void;

use arbitrary::{Arbitrary, Unstructured};
use clipper2c_sys::*;
use libfuzzer_sys::fuzz_target;

const MAX_COORD: i64 = i64::MAX >> 2;
const MAX_PATHS: usize = 8;
const MAX_POINTS: usize = 64;
const MAX_MINKOWSKI_POINTS: usize = 16;

struct Guard<T, F: FnOnce(*mut T)> {
    ptr: *mut T,
    drop_fn: Option<F>,
}

impl<T, F: FnOnce(*mut T)> Guard<T, F> {
    fn new(ptr: *mut T, drop_fn: F) -> Option<Self> {
        if ptr.is_null() {
            None
        } else {
            Some(Self {
                ptr,
                drop_fn: Some(drop_fn),
            })
        }
    }

    fn as_ptr(&self) -> *mut T {
        self.ptr
    }
}

impl<T, F: FnOnce(*mut T)> Drop for Guard<T, F> {
    fn drop(&mut self) {
        if let Some(f) = self.drop_fn.take() {
            f(self.ptr);
        }
    }
}

fn alloc(size: usize) -> *mut c_void {
    unsafe { clipper_allocate(size) }
}

macro_rules! wrap_handle {
    ($fn_name:ident, $ty:ident, $del:ident) => {
        fn $fn_name(ptr: *mut $ty) -> Option<Guard<$ty, impl FnOnce(*mut $ty)>> {
            Guard::new(ptr, |p| unsafe { $del(p) })
        }
    };
}

wrap_handle!(own_path64, ClipperPath64, clipper_delete_path64);
wrap_handle!(own_pathd, ClipperPathD, clipper_delete_pathd);
wrap_handle!(own_paths64, ClipperPaths64, clipper_delete_paths64);
wrap_handle!(own_pathsd, ClipperPathsD, clipper_delete_pathsd);
wrap_handle!(own_polytree64, ClipperPolyTree64, clipper_delete_polytree64);
wrap_handle!(own_polytreed, ClipperPolyTreeD, clipper_delete_polytreed);
wrap_handle!(own_clipper64, ClipperClipper64, clipper_delete_clipper64);
wrap_handle!(own_clipperd, ClipperClipperD, clipper_delete_clipperd);
wrap_handle!(
    own_offset,
    ClipperClipperOffset,
    clipper_delete_clipperoffset
);

#[derive(Arbitrary, Clone, Copy, Debug)]
enum FuzzedI64 {
    Normal(i32),
    Small(i8),
    Zero,
    MaxCoord,
    MinCoord,
    OverMaxCoord,
    UnderMinCoord,
    Int64Max,
    Int64Min,
    Raw(i64),
}

impl FuzzedI64 {
    fn value(self) -> i64 {
        match self {
            Self::Normal(v) => v as i64,
            Self::Small(v) => v as i64,
            Self::Zero => 0,
            Self::MaxCoord => MAX_COORD,
            Self::MinCoord => -MAX_COORD,
            Self::OverMaxCoord => MAX_COORD + 1,
            Self::UnderMinCoord => -MAX_COORD - 1,
            Self::Int64Max => i64::MAX,
            Self::Int64Min => i64::MIN,
            Self::Raw(v) => v,
        }
    }
}

#[derive(Arbitrary, Clone, Copy, Debug)]
enum FuzzedF64 {
    Normal(f32),
    Small(i8),
    Zero,
    NegZero,
    Subnormal,
    OneE18,
    NegOneE18,
    OneE40,
    NegOneE40,
    Nan,
    Inf,
    NegInf,
    Raw(f64),
}

impl FuzzedF64 {
    fn value(self) -> f64 {
        match self {
            Self::Normal(v) => v as f64,
            Self::Small(v) => v as f64,
            Self::Zero => 0.0,
            Self::NegZero => -0.0,
            Self::Subnormal => f64::MIN_POSITIVE * 0.5,
            Self::OneE18 => 1e18,
            Self::NegOneE18 => -1e18,
            Self::OneE40 => 1e40,
            Self::NegOneE40 => -1e40,
            Self::Nan => f64::NAN,
            Self::Inf => f64::INFINITY,
            Self::NegInf => f64::NEG_INFINITY,
            Self::Raw(v) => v,
        }
    }
}

#[derive(Arbitrary, Clone, Copy, Debug)]
enum FuzzedClipType {
    None,
    Intersection,
    Union,
    Difference,
    Xor,
}

impl FuzzedClipType {
    fn raw(self) -> ClipperClipType {
        match self {
            Self::None => ClipperClipType_NONE,
            Self::Intersection => ClipperClipType_INTERSECTION,
            Self::Union => ClipperClipType_UNION,
            Self::Difference => ClipperClipType_DIFFERENCE,
            Self::Xor => ClipperClipType_XOR,
        }
    }
}

#[derive(Arbitrary, Clone, Copy, Debug)]
enum FuzzedFillRule {
    EvenOdd,
    NonZero,
    Positive,
    Negative,
}

impl FuzzedFillRule {
    fn raw(self) -> ClipperFillRule {
        match self {
            Self::EvenOdd => ClipperFillRule_EVEN_ODD,
            Self::NonZero => ClipperFillRule_NON_ZERO,
            Self::Positive => ClipperFillRule_POSITIVE,
            Self::Negative => ClipperFillRule_NEGATIVE,
        }
    }
}

#[derive(Arbitrary, Clone, Copy, Debug)]
enum FuzzedJoinType {
    Square,
    Bevel,
    Round,
    Miter,
}

impl FuzzedJoinType {
    fn raw(self) -> ClipperJoinType {
        match self {
            Self::Square => ClipperJoinType_SQUARE_JOIN,
            Self::Bevel => ClipperJoinType_BEVEL_JOIN,
            Self::Round => ClipperJoinType_ROUND_JOIN,
            Self::Miter => ClipperJoinType_MITER_JOIN,
        }
    }
}

#[derive(Arbitrary, Clone, Copy, Debug)]
enum FuzzedEndType {
    Polygon,
    Joined,
    Butt,
    Square,
    Round,
}

impl FuzzedEndType {
    fn raw(self) -> ClipperEndType {
        match self {
            Self::Polygon => ClipperEndType_POLYGON_END,
            Self::Joined => ClipperEndType_JOINED_END,
            Self::Butt => ClipperEndType_BUTT_END,
            Self::Square => ClipperEndType_SQUARE_END,
            Self::Round => ClipperEndType_ROUND_END,
        }
    }
}

#[derive(Arbitrary, Debug)]
struct FuzzInput {
    op: u8,
    clip_type: FuzzedClipType,
    fill_rule: FuzzedFillRule,
    join_type: FuzzedJoinType,
    end_type: FuzzedEndType,
    flag_a: bool,
    flag_b: bool,
    precision: i32,
    delta: FuzzedF64,
    miter_limit: FuzzedF64,
    arc_tolerance: FuzzedF64,
    epsilon: FuzzedF64,
    pt64: (FuzzedI64, FuzzedI64),
    ptd: (FuzzedF64, FuzzedF64),
    paths64: Vec<Vec<(FuzzedI64, FuzzedI64)>>,
    clips64: Vec<Vec<(FuzzedI64, FuzzedI64)>>,
    pathsd: Vec<Vec<(FuzzedF64, FuzzedF64)>>,
    clipsd: Vec<Vec<(FuzzedF64, FuzzedF64)>>,
}

fn to_pts64(raw: &[Vec<(FuzzedI64, FuzzedI64)>], max_pts: usize) -> Vec<Vec<ClipperPoint64>> {
    raw.iter()
        .take(MAX_PATHS)
        .map(|p| {
            p.iter()
                .take(max_pts)
                .map(|&(x, y)| ClipperPoint64 {
                    x: x.value(),
                    y: y.value(),
                })
                .collect()
        })
        .collect()
}

fn to_ptsd(raw: &[Vec<(FuzzedF64, FuzzedF64)>], max_pts: usize) -> Vec<Vec<ClipperPointD>> {
    raw.iter()
        .take(MAX_PATHS)
        .map(|p| {
            p.iter()
                .take(max_pts)
                .map(|&(x, y)| ClipperPointD {
                    x: x.value(),
                    y: y.value(),
                })
                .collect()
        })
        .collect()
}

fn make_slices(paths: &[Vec<ClipperPoint64>]) -> Vec<ClipperPath64Slice> {
    paths
        .iter()
        .map(|p| ClipperPath64Slice {
            ptr: if p.is_empty() {
                std::ptr::null()
            } else {
                p.as_ptr()
            },
            len: p.len(),
        })
        .collect()
}

fn build_c_paths64(
    paths: &[Vec<ClipperPoint64>],
) -> Option<Guard<ClipperPaths64, impl FnOnce(*mut ClipperPaths64)>> {
    let mut path_handles = Vec::with_capacity(paths.len());
    for p in paths {
        let mut pts = p.clone();
        let ptr = if pts.is_empty() {
            std::ptr::null_mut()
        } else {
            pts.as_mut_ptr()
        };
        if let Some(cp) = own_path64(unsafe {
            clipper_path64_of_points(alloc(clipper_path64_size()), ptr, pts.len())
        }) {
            path_handles.push(cp);
        }
    }
    let mut raw_ptrs: Vec<*mut ClipperPath64> = path_handles.iter().map(|g| g.as_ptr()).collect();
    let ptr = if raw_ptrs.is_empty() {
        std::ptr::null_mut()
    } else {
        raw_ptrs.as_mut_ptr()
    };
    let out = own_paths64(unsafe {
        clipper_paths64_of_paths(alloc(clipper_paths64_size()), ptr, raw_ptrs.len())
    })?;
    drop(path_handles);
    Some(out)
}

fn build_c_pathsd(
    paths: &[Vec<ClipperPointD>],
) -> Option<Guard<ClipperPathsD, impl FnOnce(*mut ClipperPathsD)>> {
    let mut path_handles = Vec::with_capacity(paths.len());
    for p in paths {
        let mut pts = p.clone();
        let ptr = if pts.is_empty() {
            std::ptr::null_mut()
        } else {
            pts.as_mut_ptr()
        };
        if let Some(cp) = own_pathd(unsafe {
            clipper_pathd_of_points(alloc(clipper_pathd_size()), ptr, pts.len())
        }) {
            path_handles.push(cp);
        }
    }
    let mut raw_ptrs: Vec<*mut ClipperPathD> = path_handles.iter().map(|g| g.as_ptr()).collect();
    let ptr = if raw_ptrs.is_empty() {
        std::ptr::null_mut()
    } else {
        raw_ptrs.as_mut_ptr()
    };
    let out = own_pathsd(unsafe {
        clipper_pathsd_of_paths(alloc(clipper_pathsd_size()), ptr, raw_ptrs.len())
    })?;
    drop(path_handles);
    Some(out)
}

unsafe extern "C" fn noop_reserve(_ctx: *mut c_void, _count: usize) {}

unsafe extern "C" fn sink_cb(ctx: *mut c_void, pts: *const ClipperPoint64, len: usize) {
    let acc = unsafe { &mut *(ctx.cast::<usize>()) };
    if !pts.is_null() && len > 0 {
        let slice = unsafe { std::slice::from_raw_parts(pts, len) };
        *acc = acc.wrapping_add(slice[0].x as usize ^ slice[len - 1].y as usize);
    }
}

fuzz_target!(|data: &[u8]| {
    let Ok(input) = FuzzInput::arbitrary(&mut Unstructured::new(data)) else {
        return;
    };

    let ct = input.clip_type.raw();
    let fr = input.fill_rule.raw();
    let jt = input.join_type.raw();
    let et = input.end_type.raw();
    let delta = input.delta.value();
    let ml = input.miter_limit.value();
    let arc_tol = input.arc_tolerance.value();
    let eps = input.epsilon.value();
    let prec = input.precision.clamp(-16, 16);
    let mut acc = 0usize;
    let ctx = (&mut acc as *mut usize).cast::<c_void>();

    match input.op % 12 {
        0 => {
            // Bulk boolean slices.
            let subj = to_pts64(&input.paths64, MAX_POINTS);
            let clip = to_pts64(&input.clips64, MAX_POINTS);
            let s_slices = make_slices(&subj);
            let c_slices = make_slices(&clip);
            unsafe {
                clipper_boolean_op_64_slices(
                    ct,
                    fr,
                    s_slices.as_ptr(),
                    s_slices.len(),
                    if input.flag_a {
                        s_slices.as_ptr()
                    } else {
                        std::ptr::null()
                    },
                    if input.flag_a {
                        s_slices.len().min(2)
                    } else {
                        0
                    },
                    c_slices.as_ptr(),
                    c_slices.len(),
                    Some(noop_reserve),
                    Some(sink_cb),
                    ctx,
                    Some(noop_reserve),
                    Some(sink_cb),
                    ctx,
                );
            }
        }
        1 => {
            // Bulk inflate slices.
            let paths = to_pts64(&input.paths64, MAX_POINTS);
            let slices = make_slices(&paths);
            unsafe {
                clipper_inflate_64_slices(
                    slices.as_ptr(),
                    slices.len(),
                    delta,
                    jt,
                    et,
                    ml,
                    arc_tol,
                    Some(noop_reserve),
                    Some(sink_cb),
                    ctx,
                );
            }
        }
        2 => {
            // Bulk minkowski slice.
            let paths = to_pts64(&input.paths64, MAX_MINKOWSKI_POINTS);
            let clips = to_pts64(&input.clips64, MAX_MINKOWSKI_POINTS);
            let (pat_ptr, pat_len) = paths
                .first()
                .filter(|p| !p.is_empty())
                .map_or((std::ptr::null(), 0), |p| (p.as_ptr(), p.len()));
            let (path_ptr, path_len) = clips
                .first()
                .filter(|p| !p.is_empty())
                .map_or((std::ptr::null(), 0), |p| (p.as_ptr(), p.len()));
            unsafe {
                clipper_path64_minkowski_slice(
                    pat_ptr,
                    pat_len,
                    path_ptr,
                    path_len,
                    input.flag_a.into(),
                    input.flag_b.into(),
                    Some(noop_reserve),
                    Some(sink_cb),
                    ctx,
                );
            }
        }
        3 => {
            // Bulk area, PIP, simplify slices.
            let paths = to_pts64(&input.paths64, MAX_POINTS);
            let slices = make_slices(&paths);
            let pt = ClipperPoint64 {
                x: input.pt64.0.value(),
                y: input.pt64.1.value(),
            };
            unsafe {
                let _ = clipper_paths64_area_slices(slices.as_ptr(), slices.len());
                if let Some(p0) = paths.first() {
                    let ptr = if p0.is_empty() {
                        std::ptr::null()
                    } else {
                        p0.as_ptr()
                    };
                    let _ = clipper_point_in_path64_slice(ptr, p0.len(), pt);
                }
                clipper_simplify_paths64_slices(
                    slices.as_ptr(),
                    slices.len(),
                    eps,
                    input.flag_a.into(),
                    Some(noop_reserve),
                    Some(sink_cb),
                    ctx,
                );
            }
        }
        4 => {
            // Handle API: Clipper64 + PolyTree64.
            let subj = to_pts64(&input.paths64, MAX_POINTS);
            let clip = to_pts64(&input.clips64, MAX_POINTS);
            if let (Some(c), Some(s), Some(cl), Some(closed), Some(open), Some(tree)) = (
                own_clipper64(unsafe { clipper_clipper64(alloc(clipper_clipper64_size())) }),
                build_c_paths64(&subj),
                build_c_paths64(&clip),
                own_paths64(unsafe { clipper_paths64(alloc(clipper_paths64_size())) }),
                own_paths64(unsafe { clipper_paths64(alloc(clipper_paths64_size())) }),
                own_polytree64(unsafe {
                    clipper_polytree64(alloc(clipper_polytree64_size()), std::ptr::null_mut())
                }),
            ) {
                unsafe {
                    clipper_clipper64_set_preserve_collinear(c.as_ptr(), input.flag_a.into());
                    let _ = clipper_clipper64_get_preserve_collinear(c.as_ptr());
                    clipper_clipper64_set_reverse_solution(c.as_ptr(), input.flag_b.into());
                    let _ = clipper_clipper64_get_reverse_solution(c.as_ptr());
                    clipper_clipper64_add_subject(c.as_ptr(), s.as_ptr());
                    if input.flag_a {
                        clipper_clipper64_add_open_subject(c.as_ptr(), s.as_ptr());
                    }
                    clipper_clipper64_add_clip(c.as_ptr(), cl.as_ptr());
                    let _ = clipper_clipper64_execute(
                        c.as_ptr(),
                        ct,
                        fr,
                        closed.as_ptr(),
                        open.as_ptr(),
                    );
                    clipper_clipper64_clear(c.as_ptr());
                    clipper_clipper64_add_subject(c.as_ptr(), s.as_ptr());
                    let _ = clipper_clipper64_execute_tree_with_open(
                        c.as_ptr(),
                        ct,
                        fr,
                        tree.as_ptr(),
                        open.as_ptr(),
                    );
                    if let Some(p0) = own_path64(clipper_path64(alloc(clipper_path64_size()))) {
                        clipper_path64_add_point(
                            p0.as_ptr(),
                            ClipperPoint64 {
                                x: input.pt64.0.value(),
                                y: input.pt64.1.value(),
                            },
                        );
                        clipper_paths64_add_path(closed.as_ptr(), p0.as_ptr());
                        let child = clipper_polytree64_add_child(tree.as_ptr(), p0.as_ptr());
                        if !child.is_null() {
                            let _ = clipper_polytree64_parent(child);
                            let _ = clipper_polytree64_is_hole(child);
                            let _ = own_path64(clipper_polytree64_polygon(
                                alloc(clipper_path64_size()),
                                child,
                            ));
                        }
                    }
                    let count = clipper_polytree64_count(tree.as_ptr());
                    let _ = clipper_polytree64_parent(tree.as_ptr());
                    let _ = clipper_polytree64_is_hole(tree.as_ptr());
                    let _ = own_path64(clipper_polytree64_polygon(
                        alloc(clipper_path64_size()),
                        tree.as_ptr(),
                    ));
                    if count > 0 {
                        let c0 = clipper_polytree64_get_child(tree.as_ptr(), 0);
                        if !c0.is_null() {
                            let _ = clipper_polytree64_parent(c0.cast_mut());
                            let _ = clipper_polytree64_is_hole(c0.cast_mut());
                            let _ = own_path64(clipper_polytree64_polygon(
                                alloc(clipper_path64_size()),
                                c0.cast_mut(),
                            ));
                        }
                    }
                    let _ = clipper_polytree64_area(tree.as_ptr());
                    let _ = own_paths64(clipper_polytree64_to_paths(
                        alloc(clipper_paths64_size()),
                        tree.as_ptr(),
                    ));
                    let _ = clipper_polytree64_get_child(tree.as_ptr(), usize::MAX);
                }
            }
        }
        5 => {
            // Handle API: ClipperD + PolyTreeD.
            let subj = to_ptsd(&input.pathsd, MAX_POINTS);
            let clip = to_ptsd(&input.clipsd, MAX_POINTS);
            if let (Some(c), Some(s), Some(cl), Some(closed), Some(open), Some(tree)) = (
                own_clipperd(unsafe { clipper_clipperd(alloc(clipper_clipperd_size()), prec) }),
                build_c_pathsd(&subj),
                build_c_pathsd(&clip),
                own_pathsd(unsafe { clipper_pathsd(alloc(clipper_pathsd_size())) }),
                own_pathsd(unsafe { clipper_pathsd(alloc(clipper_pathsd_size())) }),
                own_polytreed(unsafe {
                    clipper_polytreed(alloc(clipper_polytreed_size()), std::ptr::null_mut())
                }),
            ) {
                unsafe {
                    clipper_clipperd_set_preserve_collinear(c.as_ptr(), input.flag_a.into());
                    let _ = clipper_clipperd_get_preserve_collinear(c.as_ptr());
                    clipper_clipperd_set_reverse_solution(c.as_ptr(), input.flag_b.into());
                    let _ = clipper_clipperd_get_reverse_solution(c.as_ptr());
                    clipper_clipperd_add_subject(c.as_ptr(), s.as_ptr());
                    if input.flag_a {
                        clipper_clipperd_add_open_subject(c.as_ptr(), s.as_ptr());
                    }
                    clipper_clipperd_add_clip(c.as_ptr(), cl.as_ptr());
                    let _ = clipper_clipperd_execute(
                        c.as_ptr(),
                        ct,
                        fr,
                        closed.as_ptr(),
                        open.as_ptr(),
                    );
                    clipper_clipperd_clear(c.as_ptr());
                    clipper_clipperd_add_subject(c.as_ptr(), s.as_ptr());
                    let _ = clipper_clipperd_execute_tree_with_open(
                        c.as_ptr(),
                        ct,
                        fr,
                        tree.as_ptr(),
                        open.as_ptr(),
                    );
                    if let Some(p64) = own_path64(clipper_path64(alloc(clipper_path64_size()))) {
                        clipper_path64_add_point(
                            p64.as_ptr(),
                            ClipperPoint64 {
                                x: input.pt64.0.value(),
                                y: input.pt64.1.value(),
                            },
                        );
                        let child = clipper_polytreed_add_child(tree.as_ptr(), p64.as_ptr());
                        if !child.is_null() {
                            let _ = clipper_polytreed_parent(child);
                            let _ = clipper_polytreed_is_hole(child);
                            let _ = own_pathd(clipper_polytreed_polygon(
                                alloc(clipper_pathd_size()),
                                child,
                            ));
                        }
                    }
                    clipper_polytreed_set_inv_scale(tree.as_ptr(), eps);
                    let _ = clipper_polytreed_inv_scale(tree.as_ptr());
                    let count = clipper_polytreed_count(tree.as_ptr());
                    let _ = clipper_polytreed_parent(tree.as_ptr());
                    let _ = clipper_polytreed_is_hole(tree.as_ptr());
                    let _ = own_pathd(clipper_polytreed_polygon(
                        alloc(clipper_pathd_size()),
                        tree.as_ptr(),
                    ));
                    if count > 0 {
                        let c0 = clipper_polytreed_get_child(tree.as_ptr(), 0);
                        if !c0.is_null() {
                            let _ = clipper_polytreed_parent(c0.cast_mut());
                            let _ = clipper_polytreed_is_hole(c0.cast_mut());
                            let _ = own_pathd(clipper_polytreed_polygon(
                                alloc(clipper_pathd_size()),
                                c0.cast_mut(),
                            ));
                        }
                    }
                    let _ = clipper_polytreed_area(tree.as_ptr());
                    let _ = own_pathsd(clipper_polytreed_to_paths(
                        alloc(clipper_pathsd_size()),
                        tree.as_ptr(),
                    ));
                    let _ = clipper_polytreed_get_child(tree.as_ptr(), usize::MAX);
                }
            }
        }
        6 => {
            // Handle API: ClipperOffset + paths64_inflate.
            let paths = to_pts64(&input.paths64, MAX_POINTS);
            if let (Some(off), Some(ps)) = (
                own_offset(unsafe {
                    clipper_clipperoffset(
                        alloc(clipper_clipperoffset_size()),
                        ml,
                        arc_tol,
                        input.flag_a.into(),
                        input.flag_b.into(),
                    )
                }),
                build_c_paths64(&paths),
            ) {
                unsafe {
                    clipper_clipperoffset_set_miter_limit(off.as_ptr(), ml);
                    let _ = clipper_clipperoffset_get_miter_limit(off.as_ptr());
                    clipper_clipperoffset_set_arc_tolerance(off.as_ptr(), arc_tol);
                    let _ = clipper_clipperoffset_get_arc_tolerance(off.as_ptr());
                    clipper_clipperoffset_set_preserve_collinear(off.as_ptr(), input.flag_a.into());
                    let _ = clipper_clipperoffset_get_preserve_collinear(off.as_ptr());
                    clipper_clipperoffset_set_reverse_solution(off.as_ptr(), input.flag_b.into());
                    let _ = clipper_clipperoffset_get_reverse_solution(off.as_ptr());
                    if input.flag_a && clipper_paths64_length(ps.as_ptr()) > 0 {
                        if let Some(p0) = own_path64(clipper_paths64_get_path(
                            alloc(clipper_path64_size()),
                            ps.as_ptr(),
                            0,
                        )) {
                            clipper_clipperoffset_add_path64(off.as_ptr(), p0.as_ptr(), jt, et);
                        }
                    } else {
                        clipper_clipperoffset_add_paths64(off.as_ptr(), ps.as_ptr(), jt, et);
                    }
                    let _ = own_paths64(clipper_clipperoffset_execute(
                        alloc(clipper_paths64_size()),
                        off.as_ptr(),
                        delta,
                    ));
                    let _ = clipper_clipperoffset_error_code(off.as_ptr());
                    clipper_clipperoffset_clear(off.as_ptr());
                    let _ = own_paths64(clipper_paths64_inflate(
                        alloc(clipper_paths64_size()),
                        ps.as_ptr(),
                        delta,
                        jt,
                        et,
                        ml,
                    ));
                }
            }
        }
        7 => {
            // Handle API: pathsd_inflate.
            let paths = to_ptsd(&input.pathsd, MAX_POINTS);
            if let Some(ps) = build_c_pathsd(&paths) {
                let _ = own_pathsd(unsafe {
                    clipper_pathsd_inflate(
                        alloc(clipper_pathsd_size()),
                        ps.as_ptr(),
                        delta,
                        jt,
                        et,
                        ml,
                        prec,
                    )
                });
            }
        }
        8 => {
            // Handle API: Minkowski64 (single and multi).
            let paths = to_pts64(&input.paths64, MAX_MINKOWSKI_POINTS);
            let clips = to_pts64(&input.clips64, MAX_MINKOWSKI_POINTS);
            if let (Some(ps), Some(pat_vec)) = (build_c_paths64(&paths), clips.first()) {
                let mut pts = pat_vec.clone();
                let ptr = if pts.is_empty() {
                    std::ptr::null_mut()
                } else {
                    pts.as_mut_ptr()
                };
                if let Some(pat) = own_path64(unsafe {
                    clipper_path64_of_points(alloc(clipper_path64_size()), ptr, pts.len())
                }) {
                    unsafe {
                        let _ = own_paths64(clipper_paths64_minkowski_sum(
                            alloc(clipper_paths64_size()),
                            pat.as_ptr(),
                            ps.as_ptr(),
                            input.flag_a.into(),
                            fr,
                        ));
                        let _ = own_paths64(clipper_paths64_minkowski_diff(
                            alloc(clipper_paths64_size()),
                            pat.as_ptr(),
                            ps.as_ptr(),
                            input.flag_a.into(),
                            fr,
                        ));
                        let _ = own_paths64(clipper_path64_minkowski_sum(
                            alloc(clipper_paths64_size()),
                            pat.as_ptr(),
                            pat.as_ptr(),
                            input.flag_b.into(),
                        ));
                        let _ = own_paths64(clipper_path64_minkowski_diff(
                            alloc(clipper_paths64_size()),
                            pat.as_ptr(),
                            pat.as_ptr(),
                            input.flag_b.into(),
                        ));
                    }
                }
            }
        }
        9 => {
            // Handle API: MinkowskiD (single and multi).
            let paths = to_ptsd(&input.pathsd, MAX_MINKOWSKI_POINTS);
            let clips = to_ptsd(&input.clipsd, MAX_MINKOWSKI_POINTS);
            if let (Some(ps), Some(pat_vec)) = (build_c_pathsd(&paths), clips.first()) {
                let mut pts = pat_vec.clone();
                let ptr = if pts.is_empty() {
                    std::ptr::null_mut()
                } else {
                    pts.as_mut_ptr()
                };
                if let Some(pat) = own_pathd(unsafe {
                    clipper_pathd_of_points(alloc(clipper_pathd_size()), ptr, pts.len())
                }) {
                    unsafe {
                        let _ = own_pathsd(clipper_pathsd_minkowski_sum(
                            alloc(clipper_pathsd_size()),
                            pat.as_ptr(),
                            ps.as_ptr(),
                            input.flag_a.into(),
                            prec,
                            fr,
                        ));
                        let _ = own_pathsd(clipper_pathsd_minkowski_diff(
                            alloc(clipper_pathsd_size()),
                            pat.as_ptr(),
                            ps.as_ptr(),
                            input.flag_a.into(),
                            prec,
                            fr,
                        ));
                        let _ = own_pathsd(clipper_pathd_minkowski_sum(
                            alloc(clipper_pathsd_size()),
                            pat.as_ptr(),
                            pat.as_ptr(),
                            input.flag_b.into(),
                            prec,
                        ));
                        let _ = own_pathsd(clipper_pathd_minkowski_diff(
                            alloc(clipper_pathsd_size()),
                            pat.as_ptr(),
                            pat.as_ptr(),
                            input.flag_b.into(),
                            prec,
                        ));
                    }
                }
            }
        }
        10 => {
            // Legacy simplify, area, PIP, and conversions (64).
            let paths = to_pts64(&input.paths64, MAX_POINTS);
            let pt = ClipperPoint64 {
                x: input.pt64.0.value(),
                y: input.pt64.1.value(),
            };
            if let Some(ps) = build_c_paths64(&paths) {
                unsafe {
                    if let Some(extra) = own_paths64(clipper_paths64(alloc(clipper_paths64_size())))
                    {
                        clipper_paths64_add_paths(extra.as_ptr(), ps.as_ptr());
                    }
                    let _ = clipper_paths64_area(ps.as_ptr());
                    let _ = own_paths64(clipper_paths64_simplify(
                        alloc(clipper_paths64_size()),
                        ps.as_ptr(),
                        eps,
                        input.flag_a.into(),
                    ));
                    let _ = own_pathsd(clipper_paths64_to_pathsd(
                        alloc(clipper_pathsd_size()),
                        ps.as_ptr(),
                    ));
                    if clipper_paths64_length(ps.as_ptr()) > 0 {
                        let plen = clipper_paths64_path_length(ps.as_ptr(), 0);
                        if plen > 0 {
                            let _ = clipper_paths64_get_point(
                                ps.as_ptr(),
                                0,
                                (plen - 1).min(i32::MAX as usize) as i32,
                            );
                        }
                        if let Some(p0) = own_path64(clipper_paths64_get_path(
                            alloc(clipper_path64_size()),
                            ps.as_ptr(),
                            0,
                        )) {
                            let len = clipper_path64_length(p0.as_ptr());
                            if len > 0 {
                                let _ = clipper_path64_get_point(
                                    p0.as_ptr(),
                                    (len - 1).min(i32::MAX as usize) as i32,
                                );
                            }
                            let _ = clipper_path64_area(p0.as_ptr());
                            let _ = clipper_point_in_path64(p0.as_ptr(), pt);
                            let _ = own_path64(clipper_path64_simplify(
                                alloc(clipper_path64_size()),
                                p0.as_ptr(),
                                eps,
                                input.flag_b.into(),
                            ));
                            let _ = own_pathd(clipper_path64_to_pathd(
                                alloc(clipper_pathd_size()),
                                p0.as_ptr(),
                            ));
                        }
                    }
                }
            }
        }
        _ => {
            // Legacy simplify, area, PIP, and conversions (D).
            let paths = to_ptsd(&input.pathsd, MAX_POINTS);
            let pt = ClipperPointD {
                x: input.ptd.0.value(),
                y: input.ptd.1.value(),
            };
            if let Some(ps) = build_c_pathsd(&paths) {
                unsafe {
                    if let Some(extra) = own_pathsd(clipper_pathsd(alloc(clipper_pathsd_size()))) {
                        if let Some(pd) = own_pathd(clipper_pathd(alloc(clipper_pathd_size()))) {
                            clipper_pathd_add_point(pd.as_ptr(), pt);
                            clipper_pathsd_add_path(extra.as_ptr(), pd.as_ptr());
                        }
                        clipper_pathsd_add_paths(extra.as_ptr(), ps.as_ptr());
                    }
                    let _ = clipper_pathsd_area(ps.as_ptr());
                    let _ = own_pathsd(clipper_pathsd_simplify(
                        alloc(clipper_pathsd_size()),
                        ps.as_ptr(),
                        eps,
                        input.flag_a.into(),
                    ));
                    let _ = own_paths64(clipper_pathsd_to_paths64(
                        alloc(clipper_paths64_size()),
                        ps.as_ptr(),
                    ));
                    if clipper_pathsd_length(ps.as_ptr()) > 0 {
                        let plen = clipper_pathsd_path_length(ps.as_ptr(), 0);
                        if plen > 0 {
                            let _ = clipper_pathsd_get_point(
                                ps.as_ptr(),
                                0,
                                (plen - 1).min(i32::MAX as usize) as i32,
                            );
                        }
                        if let Some(p0) = own_pathd(clipper_pathsd_get_path(
                            alloc(clipper_pathd_size()),
                            ps.as_ptr(),
                            0,
                        )) {
                            let len = clipper_pathd_length(p0.as_ptr());
                            if len > 0 {
                                let _ = clipper_pathd_get_point(
                                    p0.as_ptr(),
                                    (len - 1).min(i32::MAX as usize) as i32,
                                );
                            }
                            let _ = clipper_pathd_area(p0.as_ptr());
                            let _ = clipper_point_in_pathd(p0.as_ptr(), pt);
                            let _ = own_pathd(clipper_pathd_simplify(
                                alloc(clipper_pathd_size()),
                                p0.as_ptr(),
                                eps,
                                input.flag_b.into(),
                            ));
                            let _ = own_path64(clipper_pathd_to_path64(
                                alloc(clipper_path64_size()),
                                p0.as_ptr(),
                            ));
                        }
                    }
                }
            }
        }
    }
});
