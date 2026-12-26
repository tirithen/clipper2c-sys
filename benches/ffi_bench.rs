use clipper2c_sys::*;
use criterion::{BenchmarkId, Criterion, Throughput, criterion_group, criterion_main};
use std::f64::consts::TAU;
use std::hint::black_box;
use std::os::raw::c_void;
use std::time::Duration;

unsafe fn alloc(size: usize) -> *mut c_void {
    unsafe { clipper_allocate(size) }
}

struct SplitMix64(u64);

impl SplitMix64 {
    fn new(seed: u64) -> Self {
        Self(seed)
    }

    fn next_u64(&mut self) -> u64 {
        self.0 = self.0.wrapping_add(0x9e37_79b9_7f4a_7c15);
        let mut z = self.0;
        z = (z ^ (z >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
        z ^ (z >> 31)
    }

    fn range_i64(&mut self, lo: i64, hi: i64) -> i64 {
        lo + (self.next_u64() % (hi - lo) as u64) as i64
    }
}

fn circle_pts64(cx: f64, cy: f64, r: f64, n: usize) -> Vec<ClipperPoint64> {
    (0..n)
        .map(|i| {
            let a = (i as f64 / n as f64) * TAU;
            ClipperPoint64 {
                x: (cx + r * a.cos()).round() as i64,
                y: (cy + r * a.sin()).round() as i64,
            }
        })
        .collect()
}

fn circle_ptsd(cx: f64, cy: f64, r: f64, n: usize) -> Vec<ClipperPointD> {
    (0..n)
        .map(|i| {
            let a = (i as f64 / n as f64) * TAU;
            ClipperPointD {
                x: cx + r * a.cos(),
                y: cy + r * a.sin(),
            }
        })
        .collect()
}

fn random_pts64(seed: u64, n: usize, w: i64, h: i64) -> Vec<ClipperPoint64> {
    let mut rng = SplitMix64::new(seed);
    (0..n)
        .map(|_| ClipperPoint64 {
            x: rng.range_i64(0, w),
            y: rng.range_i64(0, h),
        })
        .collect()
}

fn l_shape_8_pts64() -> Vec<ClipperPoint64> {
    vec![
        ClipperPoint64 { x: 0, y: 0 },
        ClipperPoint64 { x: 100, y: 0 },
        ClipperPoint64 { x: 100, y: 100 },
        ClipperPoint64 { x: 200, y: 100 },
        ClipperPoint64 { x: 200, y: 0 },
        ClipperPoint64 { x: 300, y: 0 },
        ClipperPoint64 { x: 300, y: 200 },
        ClipperPoint64 { x: 0, y: 200 },
    ]
}

fn concave_arrow_pts64() -> Vec<ClipperPoint64> {
    vec![
        ClipperPoint64 { x: 60, y: 0 },
        ClipperPoint64 { x: -50, y: 50 },
        ClipperPoint64 { x: -10, y: 0 },
        ClipperPoint64 { x: -50, y: -50 },
    ]
}

fn concave_arrow_ptsd() -> Vec<ClipperPointD> {
    vec![
        ClipperPointD { x: 0.6, y: 0.0 },
        ClipperPointD { x: -0.5, y: 0.5 },
        ClipperPointD { x: -0.1, y: 0.0 },
        ClipperPointD { x: -0.5, y: -0.5 },
    ]
}

unsafe fn make_path64(pts: &mut [ClipperPoint64]) -> *mut ClipperPath64 {
    unsafe { clipper_path64_of_points(alloc(clipper_path64_size()), pts.as_mut_ptr(), pts.len()) }
}

unsafe fn make_pathd(pts: &mut [ClipperPointD]) -> *mut ClipperPathD {
    unsafe { clipper_pathd_of_points(alloc(clipper_pathd_size()), pts.as_mut_ptr(), pts.len()) }
}

unsafe fn make_paths64(mut raw: Vec<Vec<ClipperPoint64>>) -> *mut ClipperPaths64 {
    unsafe {
        let mut ptrs: Vec<*mut ClipperPath64> = raw.iter_mut().map(|p| make_path64(p)).collect();
        let ps =
            clipper_paths64_of_paths(alloc(clipper_paths64_size()), ptrs.as_mut_ptr(), ptrs.len());
        for p in ptrs {
            clipper_delete_path64(p);
        }
        ps
    }
}

unsafe fn make_pathsd(mut raw: Vec<Vec<ClipperPointD>>) -> *mut ClipperPathsD {
    unsafe {
        let mut ptrs: Vec<*mut ClipperPathD> = raw.iter_mut().map(|p| make_pathd(p)).collect();
        let ps =
            clipper_pathsd_of_paths(alloc(clipper_pathsd_size()), ptrs.as_mut_ptr(), ptrs.len());
        for p in ptrs {
            clipper_delete_pathd(p);
        }
        ps
    }
}

fn bench_boolean_difference(c: &mut Criterion) {
    let mut triangle = vec![
        ClipperPoint64 { x: 0, y: 0 },
        ClipperPoint64 { x: 10, y: 0 },
        ClipperPoint64 { x: 5, y: 10 },
    ];
    let mut square = vec![
        ClipperPoint64 { x: 0, y: 0 },
        ClipperPoint64 { x: 4, y: 0 },
        ClipperPoint64 { x: 4, y: 4 },
        ClipperPoint64 { x: 0, y: 4 },
    ];

    c.bench_function("boolean_difference", |b| {
        b.iter(|| unsafe {
            let subject_mem = alloc(clipper_path64_size());
            let subject_ptr =
                clipper_path64_of_points(subject_mem, triangle.as_mut_ptr(), triangle.len());

            let subjects_mem = alloc(clipper_paths64_size());
            let subjects_ptr =
                clipper_paths64_of_paths(subjects_mem, [subject_ptr].as_mut_ptr(), 1);

            let clip_mem = alloc(clipper_path64_size());
            let clip_ptr = clipper_path64_of_points(clip_mem, square.as_mut_ptr(), square.len());

            let clips_mem = alloc(clipper_paths64_size());
            let clips_ptr = clipper_paths64_of_paths(clips_mem, [clip_ptr].as_mut_ptr(), 1);

            let clipper_mem = alloc(clipper_clipper64_size());
            let clipper_ptr = clipper_clipper64(clipper_mem);

            clipper_clipper64_add_subject(clipper_ptr, subjects_ptr);
            clipper_clipper64_add_clip(clipper_ptr, clips_ptr);

            clipper_delete_path64(subject_ptr);
            clipper_delete_paths64(subjects_ptr);
            clipper_delete_path64(clip_ptr);
            clipper_delete_paths64(clips_ptr);

            let closed_mem = alloc(clipper_paths64_size());
            let closed_ptr = clipper_paths64(closed_mem);
            let open_mem = alloc(clipper_paths64_size());
            let open_ptr = clipper_paths64(open_mem);

            clipper_clipper64_execute(
                clipper_ptr,
                ClipperClipType_DIFFERENCE,
                ClipperFillRule_EVEN_ODD,
                closed_ptr,
                open_ptr,
            );

            let result = clipper_paths64_length(closed_ptr);
            clipper_delete_paths64(closed_ptr);
            clipper_delete_paths64(open_ptr);
            clipper_delete_clipper64(clipper_ptr);
            black_box(result)
        })
    });
}

fn bench_path64_of_points(c: &mut Criterion) {
    let mut points: Vec<ClipperPoint64> = (0..1000)
        .map(|i| ClipperPoint64 { x: i, y: i * 2 })
        .collect();

    c.bench_function("path64_of_points_1000", |b| {
        b.iter(|| unsafe {
            let mem = alloc(clipper_path64_size());
            let path = clipper_path64_of_points(mem, points.as_mut_ptr(), points.len());
            let len = clipper_path64_length(path);
            clipper_delete_path64(path);
            black_box(len)
        })
    });
}

fn bench_pathd_of_points(c: &mut Criterion) {
    let mut points: Vec<ClipperPointD> = (0..1000)
        .map(|i| ClipperPointD {
            x: i as f64,
            y: i as f64 * 2.0,
        })
        .collect();

    c.bench_function("pathd_of_points_1000", |b| {
        b.iter(|| unsafe {
            let mem = alloc(clipper_pathd_size());
            let path = clipper_pathd_of_points(mem, points.as_mut_ptr(), points.len());
            let len = clipper_pathd_length(path);
            clipper_delete_pathd(path);
            black_box(len)
        })
    });
}

fn bench_path64_simplify(c: &mut Criterion) {
    let mut points: Vec<ClipperPoint64> = (0..500)
        .map(|i| ClipperPoint64 {
            x: i * 10,
            y: (i % 7) * 3,
        })
        .collect();

    let path = unsafe { make_path64(&mut points) };

    c.bench_function("path64_simplify_500", |b| {
        b.iter(|| unsafe {
            let out_mem = alloc(clipper_path64_size());
            let simplified = clipper_path64_simplify(out_mem, path, 2.0, 0);
            let len = clipper_path64_length(simplified);
            clipper_delete_path64(simplified);
            black_box(len)
        })
    });

    unsafe { clipper_delete_path64(path) };
}

fn bench_inflate(c: &mut Criterion) {
    let mut points = vec![
        ClipperPoint64 { x: 0, y: 0 },
        ClipperPoint64 { x: 100, y: 0 },
        ClipperPoint64 { x: 100, y: 100 },
        ClipperPoint64 { x: 0, y: 100 },
    ];

    let (path, paths) = unsafe {
        let path = make_path64(&mut points);
        let paths = clipper_paths64_of_paths(alloc(clipper_paths64_size()), [path].as_mut_ptr(), 1);
        (path, paths)
    };

    c.bench_function("inflate_square", |b| {
        b.iter(|| unsafe {
            let out_mem = alloc(clipper_paths64_size());
            let inflated = clipper_paths64_inflate(
                out_mem,
                paths,
                10.0,
                ClipperJoinType_ROUND_JOIN,
                ClipperEndType_POLYGON_END,
                2.0,
            );
            let len = clipper_paths64_length(inflated);
            clipper_delete_paths64(inflated);
            black_box(len)
        })
    });

    unsafe {
        clipper_delete_path64(path);
        clipper_delete_paths64(paths);
    }
}

fn bench_path_conversion(c: &mut Criterion) {
    let mut points: Vec<ClipperPoint64> = (0..1000)
        .map(|i| ClipperPoint64 { x: i, y: i * 2 })
        .collect();

    let path = unsafe { make_path64(&mut points) };

    c.bench_function("path64_to_pathd_1000", |b| {
        b.iter(|| unsafe {
            let out_mem = alloc(clipper_pathd_size());
            let converted = clipper_path64_to_pathd(out_mem, path);
            let len = clipper_pathd_length(converted);
            clipper_delete_pathd(converted);
            black_box(len)
        })
    });

    unsafe { clipper_delete_path64(path) };
}

fn bench_clipper_offset(c: &mut Criterion) {
    let mut points = vec![
        ClipperPoint64 { x: 0, y: 0 },
        ClipperPoint64 { x: 100, y: 0 },
        ClipperPoint64 { x: 100, y: 100 },
        ClipperPoint64 { x: 0, y: 100 },
    ];

    let path = unsafe { make_path64(&mut points) };

    c.bench_function("clipper_offset_execute", |b| {
        b.iter(|| unsafe {
            let co_mem = alloc(clipper_clipperoffset_size());
            let co = clipper_clipperoffset(co_mem, 2.0, 0.25, 0, 0);
            clipper_clipperoffset_add_path64(
                co,
                path,
                ClipperJoinType_ROUND_JOIN,
                ClipperEndType_POLYGON_END,
            );
            let result_mem = alloc(clipper_paths64_size());
            let result = clipper_clipperoffset_execute(result_mem, co, 10.0);
            let len = clipper_paths64_length(result);
            clipper_delete_paths64(result);
            clipper_delete_clipperoffset(co);
            black_box(len)
        })
    });

    unsafe { clipper_delete_path64(path) };
}

fn bench_polytree(c: &mut Criterion) {
    let mut outer = vec![
        ClipperPoint64 { x: 0, y: 0 },
        ClipperPoint64 { x: 100, y: 0 },
        ClipperPoint64 { x: 100, y: 100 },
        ClipperPoint64 { x: 0, y: 100 },
    ];
    let mut inner = vec![
        ClipperPoint64 { x: 20, y: 20 },
        ClipperPoint64 { x: 20, y: 80 },
        ClipperPoint64 { x: 80, y: 80 },
        ClipperPoint64 { x: 80, y: 20 },
    ];

    c.bench_function("polytree_execute_and_extract", |b| {
        b.iter(|| unsafe {
            let outer_path = make_path64(&mut outer);
            let subjects = clipper_paths64_of_paths(
                alloc(clipper_paths64_size()),
                [outer_path].as_mut_ptr(),
                1,
            );
            let inner_path = make_path64(&mut inner);
            let clips = clipper_paths64_of_paths(
                alloc(clipper_paths64_size()),
                [inner_path].as_mut_ptr(),
                1,
            );

            let clipper = clipper_clipper64(alloc(clipper_clipper64_size()));
            clipper_clipper64_add_subject(clipper, subjects);
            clipper_clipper64_add_clip(clipper, clips);

            let tree = clipper_polytree64(alloc(clipper_polytree64_size()), std::ptr::null_mut());
            let open = clipper_paths64(alloc(clipper_paths64_size()));

            clipper_clipper64_execute_tree_with_open(
                clipper,
                ClipperClipType_DIFFERENCE,
                ClipperFillRule_EVEN_ODD,
                tree,
                open,
            );

            let paths = clipper_polytree64_to_paths(alloc(clipper_paths64_size()), tree);
            let len = clipper_paths64_length(paths);

            clipper_delete_paths64(paths);
            clipper_delete_paths64(open);
            clipper_delete_polytree64(tree);
            clipper_delete_clipper64(clipper);
            clipper_delete_path64(outer_path);
            clipper_delete_paths64(subjects);
            clipper_delete_path64(inner_path);
            clipper_delete_paths64(clips);
            black_box(len)
        })
    });
}

fn bench_marshalling(c: &mut Criterion) {
    let mut group = c.benchmark_group("marshalling");
    group.warm_up_time(Duration::from_secs(1));
    group.measurement_time(Duration::from_secs(2));
    group.sample_size(30);

    for n in [4usize, 64, 512, 4096] {
        let mut pts = circle_pts64(0.0, 0.0, 100.0, n);
        group.throughput(Throughput::Elements(n as u64));
        group.bench_with_input(BenchmarkId::new("path64_of_points", n), &n, |b, _| {
            b.iter(|| unsafe {
                let p = make_path64(&mut pts);
                black_box(clipper_path64_length(p));
                clipper_delete_path64(p);
            });
        });
    }

    for (num_paths, verts) in [(10usize, 64usize), (100, 64), (1000, 16)] {
        let raw: Vec<Vec<ClipperPoint64>> = (0..num_paths)
            .map(|i| circle_pts64(i as f64 * 100.0, 0.0, 40.0, verts))
            .collect();
        group.throughput(Throughput::Elements((num_paths * verts) as u64));
        group.bench_function(format!("paths64_of_paths/{num_paths}x{verts}"), |b| {
            b.iter(|| unsafe {
                let mut ptrs: Vec<*mut ClipperPath64> = raw
                    .iter()
                    .map(|r| {
                        clipper_path64_of_points(
                            alloc(clipper_path64_size()),
                            r.as_ptr() as *mut ClipperPoint64,
                            r.len(),
                        )
                    })
                    .collect();
                let ps = clipper_paths64_of_paths(
                    alloc(clipper_paths64_size()),
                    ptrs.as_mut_ptr(),
                    ptrs.len(),
                );
                for p in ptrs {
                    clipper_delete_path64(p);
                }
                black_box(clipper_paths64_length(ps));
                clipper_delete_paths64(ps);
            });
        });

        if num_paths <= 100 {
            let prebuilt = unsafe { make_paths64(raw) };
            group.bench_function(
                format!("paths64_extract_get_point/{num_paths}x{verts}"),
                |b| {
                    b.iter(|| unsafe {
                        let plen = clipper_paths64_length(prebuilt) as i32;
                        let mut acc = 0i64;
                        for i in 0..plen {
                            let n = clipper_paths64_path_length(prebuilt, i) as i32;
                            for j in 0..n {
                                let pt = clipper_paths64_get_point(prebuilt, i, j);
                                acc = acc.wrapping_add(pt.x).wrapping_add(pt.y);
                            }
                        }
                        black_box(acc)
                    });
                },
            );
            unsafe { clipper_delete_paths64(prebuilt) };
        }
    }

    group.finish();
}

fn bench_boolean64_prebuilt(c: &mut Criterion) {
    let mut group = c.benchmark_group("boolean64_prebuilt");
    group.warm_up_time(Duration::from_secs(1));
    group.measurement_time(Duration::from_secs(2));
    group.sample_size(30);

    let c64_s = unsafe { make_paths64(vec![circle_pts64(0.0, 0.0, 1000.0, 64)]) };
    let c64_c = unsafe { make_paths64(vec![circle_pts64(500.0, 0.0, 1000.0, 64)]) };
    let r1000_s = unsafe { make_paths64(vec![random_pts64(42, 1000, 800, 600)]) };
    let r1000_c = unsafe { make_paths64(vec![random_pts64(99, 1000, 800, 600)]) };

    for (name, subj, clip, verts) in [
        ("circle_64", c64_s, c64_c, 128u64),
        ("rand_1000", r1000_s, r1000_c, 2000u64),
    ] {
        group.throughput(Throughput::Elements(verts));
        for (op_name, ct) in [
            ("union", ClipperClipType_UNION),
            ("intersect", ClipperClipType_INTERSECTION),
            ("difference", ClipperClipType_DIFFERENCE),
            ("xor", ClipperClipType_XOR),
        ] {
            group.bench_function(format!("{op_name}/{name}"), |b| {
                b.iter(|| unsafe {
                    let clipper = clipper_clipper64(alloc(clipper_clipper64_size()));
                    clipper_clipper64_add_subject(clipper, subj);
                    clipper_clipper64_add_clip(clipper, clip);
                    let closed = clipper_paths64(alloc(clipper_paths64_size()));
                    let open = clipper_paths64(alloc(clipper_paths64_size()));
                    clipper_clipper64_execute(clipper, ct, ClipperFillRule_NON_ZERO, closed, open);
                    let len = clipper_paths64_length(closed);
                    clipper_delete_paths64(closed);
                    clipper_delete_paths64(open);
                    clipper_delete_clipper64(clipper);
                    black_box(len)
                });
            });
        }
    }

    unsafe {
        clipper_delete_paths64(c64_s);
        clipper_delete_paths64(c64_c);
        clipper_delete_paths64(r1000_s);
        clipper_delete_paths64(r1000_c);
    }
    group.finish();
}

fn bench_boolean_d_and_reuse(c: &mut Criterion) {
    let mut group = c.benchmark_group("boolean_d_and_reuse");
    group.warm_up_time(Duration::from_secs(1));
    group.measurement_time(Duration::from_secs(2));
    group.sample_size(30);

    let sd = unsafe { make_pathsd(vec![circle_ptsd(0.0, 0.0, 10.0, 64)]) };
    let cd = unsafe { make_pathsd(vec![circle_ptsd(5.0, 0.0, 10.0, 64)]) };
    group.bench_function("boolean_d_prebuilt/difference_circle_64", |b| {
        b.iter(|| unsafe {
            let clipper = clipper_clipperd(alloc(clipper_clipperd_size()), 2);
            clipper_clipperd_add_subject(clipper, sd);
            clipper_clipperd_add_clip(clipper, cd);
            let closed = clipper_pathsd(alloc(clipper_pathsd_size()));
            let open = clipper_pathsd(alloc(clipper_pathsd_size()));
            clipper_clipperd_execute(
                clipper,
                ClipperClipType_DIFFERENCE,
                ClipperFillRule_NON_ZERO,
                closed,
                open,
            );
            let len = clipper_pathsd_length(closed);
            clipper_delete_pathsd(closed);
            clipper_delete_pathsd(open);
            clipper_delete_clipperd(clipper);
            black_box(len)
        });
    });
    unsafe {
        clipper_delete_pathsd(sd);
        clipper_delete_pathsd(cd);
    }

    let s64 = unsafe { make_paths64(vec![circle_pts64(0.0, 0.0, 1000.0, 64)]) };
    let c64 = unsafe { make_paths64(vec![circle_pts64(500.0, 0.0, 1000.0, 64)]) };
    group.bench_function("clipper64_reuse/clear_10x", |b| {
        b.iter(|| unsafe {
            let clipper = clipper_clipper64(alloc(clipper_clipper64_size()));
            let closed = clipper_paths64(alloc(clipper_paths64_size()));
            let open = clipper_paths64(alloc(clipper_paths64_size()));
            let mut acc = 0usize;
            for _ in 0..10 {
                clipper_clipper64_clear(clipper);
                clipper_clipper64_add_subject(clipper, s64);
                clipper_clipper64_add_clip(clipper, c64);
                clipper_clipper64_execute(
                    clipper,
                    ClipperClipType_DIFFERENCE,
                    ClipperFillRule_NON_ZERO,
                    closed,
                    open,
                );
                acc += clipper_paths64_length(closed);
            }
            clipper_delete_paths64(closed);
            clipper_delete_paths64(open);
            clipper_delete_clipper64(clipper);
            black_box(acc)
        });
    });
    group.bench_function("clipper64_reuse/fresh_10x", |b| {
        b.iter(|| unsafe {
            let mut acc = 0usize;
            for _ in 0..10 {
                let clipper = clipper_clipper64(alloc(clipper_clipper64_size()));
                let closed = clipper_paths64(alloc(clipper_paths64_size()));
                let open = clipper_paths64(alloc(clipper_paths64_size()));
                clipper_clipper64_add_subject(clipper, s64);
                clipper_clipper64_add_clip(clipper, c64);
                clipper_clipper64_execute(
                    clipper,
                    ClipperClipType_DIFFERENCE,
                    ClipperFillRule_NON_ZERO,
                    closed,
                    open,
                );
                acc += clipper_paths64_length(closed);
                clipper_delete_paths64(closed);
                clipper_delete_paths64(open);
                clipper_delete_clipper64(clipper);
            }
            black_box(acc)
        });
    });
    unsafe {
        clipper_delete_paths64(s64);
        clipper_delete_paths64(c64);
    }

    group.finish();
}

fn bench_inflate_and_minkowski_prebuilt(c: &mut Criterion) {
    let mut group = c.benchmark_group("inflate_and_minkowski_prebuilt");
    group.warm_up_time(Duration::from_secs(1));
    group.measurement_time(Duration::from_secs(2));
    group.sample_size(25);

    let l8 = unsafe { make_paths64(vec![l_shape_8_pts64()]) };
    let c64 = unsafe { make_paths64(vec![circle_pts64(0.0, 0.0, 2000.0, 64)]) };
    for (jt_name, jt) in [
        ("square", ClipperJoinType_SQUARE_JOIN),
        ("bevel", ClipperJoinType_BEVEL_JOIN),
        ("round", ClipperJoinType_ROUND_JOIN),
        ("miter", ClipperJoinType_MITER_JOIN),
    ] {
        group.bench_function(format!("inflate64_l_shape_8/{jt_name}"), |b| {
            b.iter(|| unsafe {
                let res = clipper_paths64_inflate(
                    alloc(clipper_paths64_size()),
                    l8,
                    10.0,
                    jt,
                    ClipperEndType_POLYGON_END,
                    2.0,
                );
                let len = clipper_paths64_length(res);
                clipper_delete_paths64(res);
                black_box(len)
            });
        });
        group.bench_function(format!("inflate64_circle_64/{jt_name}"), |b| {
            b.iter(|| unsafe {
                let res = clipper_paths64_inflate(
                    alloc(clipper_paths64_size()),
                    c64,
                    500.0,
                    jt,
                    ClipperEndType_POLYGON_END,
                    2.0,
                );
                let len = clipper_paths64_length(res);
                clipper_delete_paths64(res);
                black_box(len)
            });
        });
    }

    group.bench_function("clipperoffset_arc_tolerance_0.1", |b| {
        b.iter(|| unsafe {
            let co = clipper_clipperoffset(alloc(clipper_clipperoffset_size()), 2.0, 0.1, 0, 0);
            clipper_clipperoffset_add_paths64(
                co,
                c64,
                ClipperJoinType_ROUND_JOIN,
                ClipperEndType_POLYGON_END,
            );
            let res = clipper_clipperoffset_execute(alloc(clipper_paths64_size()), co, 500.0);
            let len = clipper_paths64_length(res);
            clipper_delete_paths64(res);
            clipper_delete_clipperoffset(co);
            black_box(len)
        });
    });

    let mut pat_raw = concave_arrow_pts64();
    let mut l_raw = l_shape_8_pts64();
    let pat64 = unsafe { make_path64(&mut pat_raw) };
    let path64 = unsafe { make_path64(&mut l_raw) };
    let multi20: Vec<Vec<ClipperPoint64>> = (0..20)
        .map(|i| {
            l_shape_8_pts64()
                .into_iter()
                .map(|p| ClipperPoint64 {
                    x: p.x + i * 1000,
                    y: p.y,
                })
                .collect()
        })
        .collect();
    let paths20_64 = unsafe { make_paths64(multi20) };

    group.bench_function("minkowski64/path_sum", |b| {
        b.iter(|| unsafe {
            let res = clipper_path64_minkowski_sum(alloc(clipper_paths64_size()), pat64, path64, 1);
            let len = clipper_paths64_length(res);
            clipper_delete_paths64(res);
            black_box(len)
        });
    });
    group.bench_function("minkowski64/path_diff", |b| {
        b.iter(|| unsafe {
            let res =
                clipper_path64_minkowski_diff(alloc(clipper_paths64_size()), pat64, path64, 1);
            let len = clipper_paths64_length(res);
            clipper_delete_paths64(res);
            black_box(len)
        });
    });
    group.bench_function("minkowski64/paths_sum_20", |b| {
        b.iter(|| unsafe {
            let res = clipper_paths64_minkowski_sum(
                alloc(clipper_paths64_size()),
                pat64,
                paths20_64,
                1,
                ClipperFillRule_NON_ZERO,
            );
            let len = clipper_paths64_length(res);
            clipper_delete_paths64(res);
            black_box(len)
        });
    });
    group.bench_function("minkowski64/paths_diff_20", |b| {
        b.iter(|| unsafe {
            let res = clipper_paths64_minkowski_diff(
                alloc(clipper_paths64_size()),
                pat64,
                paths20_64,
                1,
                ClipperFillRule_NON_ZERO,
            );
            let len = clipper_paths64_length(res);
            clipper_delete_paths64(res);
            black_box(len)
        });
    });

    let mut patd_raw = concave_arrow_ptsd();
    let patd = unsafe { make_pathd(&mut patd_raw) };
    let multi20_d: Vec<Vec<ClipperPointD>> = (0..20)
        .map(|i| {
            l_shape_8_pts64()
                .into_iter()
                .map(|p| ClipperPointD {
                    x: p.x as f64 * 0.02 + i as f64 * 10.0,
                    y: p.y as f64 * 0.02,
                })
                .collect()
        })
        .collect();
    let paths20_d = unsafe { make_pathsd(multi20_d) };
    group.bench_function("minkowski_d/paths_sum_20", |b| {
        b.iter(|| unsafe {
            let res = clipper_pathsd_minkowski_sum(
                alloc(clipper_pathsd_size()),
                patd,
                paths20_d,
                1,
                2,
                ClipperFillRule_NON_ZERO,
            );
            let len = clipper_pathsd_length(res);
            clipper_delete_pathsd(res);
            black_box(len)
        });
    });

    unsafe {
        clipper_delete_paths64(l8);
        clipper_delete_paths64(c64);
        clipper_delete_path64(pat64);
        clipper_delete_path64(path64);
        clipper_delete_paths64(paths20_64);
        clipper_delete_pathd(patd);
        clipper_delete_pathsd(paths20_d);
    }
    group.finish();
}

fn bench_simplify_geometry_polytree_prebuilt(c: &mut Criterion) {
    let mut group = c.benchmark_group("simplify_geometry_polytree_prebuilt");
    group.warm_up_time(Duration::from_secs(1));
    group.measurement_time(Duration::from_secs(2));
    group.sample_size(30);

    let mut zz500_raw: Vec<ClipperPoint64> = (0..500)
        .map(|i| ClipperPoint64 {
            x: i * 50,
            y: (i % 7) * 30,
        })
        .collect();
    let zz500 = unsafe { make_path64(&mut zz500_raw) };
    let zz20x64 = unsafe {
        make_paths64(
            (0..20)
                .map(|j| {
                    (0..64)
                        .map(|i| ClipperPoint64 {
                            x: i * 50,
                            y: j * 1000 + (i % 7) * 30,
                        })
                        .collect()
                })
                .collect(),
        )
    };
    group.bench_function("simplify64/path_500", |b| {
        b.iter(|| unsafe {
            let res = clipper_path64_simplify(alloc(clipper_path64_size()), zz500, 50.0, 0);
            let len = clipper_path64_length(res);
            clipper_delete_path64(res);
            black_box(len)
        });
    });
    group.bench_function("simplify64/paths_20x64", |b| {
        b.iter(|| unsafe {
            let res = clipper_paths64_simplify(alloc(clipper_paths64_size()), zz20x64, 50.0, 0);
            let len = clipper_paths64_length(res);
            clipper_delete_paths64(res);
            black_box(len)
        });
    });

    let mut c512_raw = circle_pts64(0.0, 0.0, 10000.0, 512);
    let c512 = unsafe { make_path64(&mut c512_raw) };
    let ps50x64 = unsafe {
        make_paths64(
            (0..50)
                .map(|i| circle_pts64(i as f64 * 1500.0, 0.0, 500.0, 64))
                .collect(),
        )
    };
    group.bench_function("geometry64/path_area_512", |b| {
        b.iter(|| unsafe { black_box(clipper_path64_area(c512)) });
    });
    group.bench_function("geometry64/paths_area_50x64", |b| {
        b.iter(|| unsafe { black_box(clipper_paths64_area(ps50x64)) });
    });
    group.bench_function("geometry64/point_in_path_512", |b| {
        b.iter(|| unsafe {
            black_box(clipper_point_in_path64(
                c512,
                ClipperPoint64 { x: 1000, y: 1000 },
            ))
        });
    });

    let nested50 = unsafe {
        make_paths64(
            (0..50)
                .map(|i| {
                    let mut p = circle_pts64(0.0, 0.0, (1000 + i * 200) as f64, 32);
                    if i % 2 == 1 {
                        p.reverse();
                    }
                    p
                })
                .collect(),
        )
    };
    group.bench_function("polytree64/nested_rings_50", |b| {
        b.iter(|| unsafe {
            let clipper = clipper_clipper64(alloc(clipper_clipper64_size()));
            clipper_clipper64_add_subject(clipper, nested50);
            let tree = clipper_polytree64(alloc(clipper_polytree64_size()), std::ptr::null_mut());
            let open = clipper_paths64(alloc(clipper_paths64_size()));
            clipper_clipper64_execute_tree_with_open(
                clipper,
                ClipperClipType_UNION,
                ClipperFillRule_EVEN_ODD,
                tree,
                open,
            );
            let cnt = clipper_polytree64_count(tree);
            clipper_delete_paths64(open);
            clipper_delete_polytree64(tree);
            clipper_delete_clipper64(clipper);
            black_box(cnt)
        });
    });

    unsafe {
        clipper_delete_path64(zz500);
        clipper_delete_paths64(zz20x64);
        clipper_delete_path64(c512);
        clipper_delete_paths64(ps50x64);
        clipper_delete_paths64(nested50);
    }
    group.finish();
}

unsafe extern "C" fn count_pts_cb(
    ctx: *mut std::ffi::c_void,
    pts: *const ClipperPoint64,
    len: usize,
) {
    let acc = unsafe { &mut *(ctx as *mut usize) };
    if !pts.is_null() {
        *acc += len;
    }
}

fn bench_bulk_oneshot_64(c: &mut Criterion) {
    let mut group = c.benchmark_group("bulk_oneshot_64");
    group.warm_up_time(Duration::from_secs(1));
    group.measurement_time(Duration::from_secs(2));
    group.sample_size(30);

    let c64_s = circle_pts64(0.0, 0.0, 1000.0, 64);
    let c64_c = circle_pts64(500.0, 0.0, 1000.0, 64);
    let s64 = [ClipperPath64Slice {
        ptr: c64_s.as_ptr(),
        len: c64_s.len(),
    }];
    let cl64 = [ClipperPath64Slice {
        ptr: c64_c.as_ptr(),
        len: c64_c.len(),
    }];
    group.throughput(Throughput::Elements(128));
    group.bench_function("boolean_op_64_slices/circle_64_union", |b| {
        b.iter(|| unsafe {
            let mut acc = 0usize;
            let ok = clipper_boolean_op_64_slices(
                ClipperClipType_UNION,
                ClipperFillRule_NON_ZERO,
                s64.as_ptr(),
                s64.len(),
                std::ptr::null(),
                0,
                cl64.as_ptr(),
                cl64.len(),
                None,
                Some(count_pts_cb),
                (&mut acc as *mut usize).cast(),
                None,
                None,
                std::ptr::null_mut(),
            );
            black_box((ok, acc))
        });
    });

    let r1000_s = random_pts64(42, 1000, 800, 600);
    let r1000_c = random_pts64(43, 1000, 800, 600);
    let rs = [ClipperPath64Slice {
        ptr: r1000_s.as_ptr(),
        len: r1000_s.len(),
    }];
    let rc = [ClipperPath64Slice {
        ptr: r1000_c.as_ptr(),
        len: r1000_c.len(),
    }];
    group.throughput(Throughput::Elements(2000));
    group.bench_function("boolean_op_64_slices/rand_1000_union", |b| {
        b.iter(|| unsafe {
            let mut acc = 0usize;
            let ok = clipper_boolean_op_64_slices(
                ClipperClipType_UNION,
                ClipperFillRule_NON_ZERO,
                rs.as_ptr(),
                rs.len(),
                std::ptr::null(),
                0,
                rc.as_ptr(),
                rc.len(),
                None,
                Some(count_pts_cb),
                (&mut acc as *mut usize).cast(),
                None,
                None,
                std::ptr::null_mut(),
            );
            black_box((ok, acc))
        });
    });

    let l8 = l_shape_8_pts64();
    let l8_s = [ClipperPath64Slice {
        ptr: l8.as_ptr(),
        len: l8.len(),
    }];
    for (name, jt) in [
        ("miter", ClipperJoinType_MITER_JOIN),
        ("round", ClipperJoinType_ROUND_JOIN),
    ] {
        group.bench_function(format!("inflate_64_slices/l_shape_8/{name}"), |b| {
            b.iter(|| unsafe {
                let mut acc = 0usize;
                clipper_inflate_64_slices(
                    l8_s.as_ptr(),
                    l8_s.len(),
                    10.0,
                    jt,
                    ClipperEndType_POLYGON_END,
                    2.0,
                    0.0,
                    None,
                    Some(count_pts_cb),
                    (&mut acc as *mut usize).cast(),
                );
                black_box(acc)
            });
        });
    }
    group.bench_function("inflate_64_slices/circle_64/round", |b| {
        b.iter(|| unsafe {
            let mut acc = 0usize;
            clipper_inflate_64_slices(
                s64.as_ptr(),
                s64.len(),
                10.0,
                ClipperJoinType_ROUND_JOIN,
                ClipperEndType_POLYGON_END,
                2.0,
                0.0,
                None,
                Some(count_pts_cb),
                (&mut acc as *mut usize).cast(),
            );
            black_box(acc)
        });
    });

    let pat = [
        ClipperPoint64 { x: 60, y: 0 },
        ClipperPoint64 { x: -50, y: 50 },
        ClipperPoint64 { x: -10, y: 0 },
        ClipperPoint64 { x: -50, y: -50 },
    ];
    group.bench_function("minkowski_64_slice/l_shape_8", |b| {
        b.iter(|| unsafe {
            let mut acc = 0usize;
            clipper_path64_minkowski_slice(
                pat.as_ptr(),
                pat.len(),
                l8.as_ptr(),
                l8.len(),
                1,
                1,
                None,
                Some(count_pts_cb),
                (&mut acc as *mut usize).cast(),
            );
            black_box(acc)
        });
    });

    let poly512 = circle_pts64(0.0, 0.0, 1000.0, 512);
    let poly512_s = [ClipperPath64Slice {
        ptr: poly512.as_ptr(),
        len: poly512.len(),
    }];
    group.throughput(Throughput::Elements(512));
    group.bench_function("area_path_512", |b| {
        b.iter(|| unsafe {
            black_box(clipper_paths64_area_slices(
                poly512_s.as_ptr(),
                poly512_s.len(),
            ))
        });
    });

    let paths50: Vec<Vec<ClipperPoint64>> = (0..50)
        .map(|i| circle_pts64(i as f64 * 200.0, 0.0, 50.0, 64))
        .collect();
    let paths50_s: Vec<ClipperPath64Slice> = paths50
        .iter()
        .map(|p| ClipperPath64Slice {
            ptr: p.as_ptr(),
            len: p.len(),
        })
        .collect();
    group.throughput(Throughput::Elements(50 * 64));
    group.bench_function("area_paths_50x64", |b| {
        b.iter(|| unsafe {
            black_box(clipper_paths64_area_slices(
                paths50_s.as_ptr(),
                paths50_s.len(),
            ))
        });
    });

    group.throughput(Throughput::Elements(512));
    group.bench_function("point_in_path_512", |b| {
        let probe = ClipperPoint64 { x: 100, y: 100 };
        b.iter(|| unsafe {
            black_box(clipper_point_in_path64_slice(
                poly512.as_ptr(),
                poly512.len(),
                probe,
            ))
        });
    });

    let simp500: Vec<ClipperPoint64> = (0..500)
        .map(|i| ClipperPoint64 {
            x: i * 10,
            y: ((i * 37) % 11) - 5,
        })
        .collect();
    let simp500_s = [ClipperPath64Slice {
        ptr: simp500.as_ptr(),
        len: simp500.len(),
    }];
    group.throughput(Throughput::Elements(500));
    group.bench_function("simplify_path_500", |b| {
        b.iter(|| unsafe {
            let mut acc = 0usize;
            clipper_simplify_paths64_slices(
                simp500_s.as_ptr(),
                simp500_s.len(),
                2.0,
                0,
                None,
                Some(count_pts_cb),
                (&mut acc as *mut usize).cast(),
            );
            black_box(acc)
        });
    });

    let simp20_s: Vec<ClipperPath64Slice> = paths50[..20]
        .iter()
        .map(|p| ClipperPath64Slice {
            ptr: p.as_ptr(),
            len: p.len(),
        })
        .collect();
    group.throughput(Throughput::Elements(20 * 64));
    group.bench_function("simplify_paths_20x64", |b| {
        b.iter(|| unsafe {
            let mut acc = 0usize;
            clipper_simplify_paths64_slices(
                simp20_s.as_ptr(),
                simp20_s.len(),
                2.0,
                0,
                None,
                Some(count_pts_cb),
                (&mut acc as *mut usize).cast(),
            );
            black_box(acc)
        });
    });

    group.finish();
}

criterion_group!(
    benches,
    bench_boolean_difference,
    bench_path64_of_points,
    bench_pathd_of_points,
    bench_path64_simplify,
    bench_inflate,
    bench_path_conversion,
    bench_clipper_offset,
    bench_polytree,
    bench_marshalling,
    bench_boolean64_prebuilt,
    bench_boolean_d_and_reuse,
    bench_inflate_and_minkowski_prebuilt,
    bench_simplify_geometry_polytree_prebuilt,
    bench_bulk_oneshot_64,
);
criterion_main!(benches);
