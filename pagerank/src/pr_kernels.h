// pr_kernels.h - the PageRank kernels.
//
//   PR(v) = (1-d)/n + d * ( sum_{u -> v} PR(u)/outdeg(u)  [+ s/n if dangling term on] )
//   residual of a sweep = sum_v |PR_new(v) - PR_old(v)|      (GAP spec, tol 1e-4)
//
// Version ladder (each adds one change):
//   V0  serial Jacobi                         pr_serial_jacobi()
//   V1  OpenMP Jacobi, schedule(static)       pr_jacobi(part = STATIC)
//   V2  OpenMP Jacobi, schedule(dynamic)      pr_jacobi(part = DYNAMIC)   (guided also available)
//   V3  OpenMP Jacobi, edge-balanced ranges   pr_jacobi(part = EDGE)
//   V4  V3 on the degree-reordered graph      pr_jacobi(part = EDGE) on reorder_by_outdeg(g)
//   V5  Gauss-Seidel (in-place), any partitioning / reordering   pr_gauss_seidel()
//
// Jacobi:       reads only the previous sweep's values (two arrays, swapped by pointer).
//               Deterministic: the iteration count does not depend on thread count.
// Gauss-Seidel: one array updated in place, so later vertices in the same sweep already
//               see new values -> usually fewer sweeps.  In parallel, whether a thread sees
//               a neighbour's new or old value depends on timing, so the iteration count
//               can vary between runs, thread counts and schedules.
//               Concurrent reads/writes of contrib[] use relaxed OpenMP atomics so the
//               program has no data race (on x86 these compile to ordinary loads/stores).
#pragma once
#include <cmath>
#include <vector>
#include <omp.h>
#include "graph.h"

enum class Part { STATIC, DYNAMIC, GUIDED, EDGE };

struct PRParams {
    double d = 0.85;
    double tol = 1e-4;
    int max_iter = 1000;     // cap: a run that reaches it is reported as "not converged"
    bool dangling = false;   // GAP spec has no dangling term; turn on for web graphs / G6 check
    Part part = Part::STATIC;
    int chunk = 1024;        // chunk size for dynamic / guided
};

struct PRResult {
    int iters = 0;
    bool converged = false;
    double residual = 0;
    std::vector<double> trace;   // residual after every sweep (for the convergence plot)
};

// ---- helpers ----------------------------------------------------------------
static inline void set_schedule(const PRParams& p) {
    if (p.part == Part::STATIC)  omp_set_schedule(omp_sched_static, 0);
    if (p.part == Part::DYNAMIC) omp_set_schedule(omp_sched_dynamic, p.chunk);
    if (p.part == Part::GUIDED)  omp_set_schedule(omp_sched_guided, 0);
}

// Runs body(v) for every vertex with the chosen partitioning and returns the sum of
// what body returns (|new - old|), using an OpenMP reduction.
template <class F>
static inline double sweep(const PRParams& p, const std::vector<vid>& bounds, vid n, F body) {
    double diff = 0;
    if (p.part == Part::EDGE) {
        const int T = (int)bounds.size() - 1;
        #pragma omp parallel num_threads(T) reduction(+:diff)
        {
            const int t = omp_get_thread_num();
            for (vid v = bounds[t]; v < bounds[t + 1]; v++) diff += body(v);
        }
    } else {
        // static / dynamic / guided chosen at run time by set_schedule()
        #pragma omp parallel for schedule(runtime) reduction(+:diff)
        for (vid v = 0; v < n; v++) diff += body(v);
    }
    return diff;
}

static inline double dangling_sum_par(const Graph& g, const double* r) {
    double s = 0;
    #pragma omp parallel for reduction(+:s)
    for (vid u = 0; u < g.n; u++) if (g.out_deg[u] == 0) s += r[u];
    return s;
}

// ---- V0: serial Jacobi (no OpenMP at all) --------------------------------------
static PRResult pr_serial_jacobi(const Graph& g, const PRParams& p, std::vector<double>& r) {
    const vid n = g.n;
    r.assign(n, 1.0 / n);
    std::vector<double> rn(n), contrib(n);
    double* cur = r.data();
    double* nxt = rn.data();
    PRResult res;
    for (int it = 0; it < p.max_iter; it++) {
        double s = 0;
        if (p.dangling) for (vid u = 0; u < n; u++) if (g.out_deg[u] == 0) s += cur[u];
        const double base = (1.0 - p.d) / n + p.d * s / n;
        for (vid u = 0; u < n; u++) contrib[u] = g.out_deg[u] ? cur[u] / g.out_deg[u] : 0.0;
        double diff = 0;
        for (vid v = 0; v < n; v++) {
            double sum = 0;
            for (eid q = g.in_ptr[v]; q < g.in_ptr[v + 1]; q++) sum += contrib[g.in_nbr[q]];
            double nv = base + p.d * sum;
            diff += std::fabs(nv - cur[v]);
            nxt[v] = nv;
        }
        std::swap(cur, nxt);
        res.iters = it + 1;
        res.residual = diff;
        res.trace.push_back(diff);
        if (diff < p.tol) { res.converged = true; break; }
    }
    if (cur != r.data()) std::copy(cur, cur + n, r.data());
    return res;
}

// ---- V1-V4: parallel Jacobi -------------------------------------------------
static PRResult pr_jacobi(const Graph& g, const PRParams& p, const std::vector<vid>& bounds,
                          std::vector<double>& r) {
    const vid n = g.n;
    r.resize(n);
    std::vector<double> rn(n), contrib(n);
    #pragma omp parallel for schedule(static)   // first touch in parallel
    for (vid v = 0; v < n; v++) { r[v] = 1.0 / n; rn[v] = 0; contrib[v] = 0; }
    set_schedule(p);
    double* cur = r.data();
    double* nxt = rn.data();
    PRResult res;
    for (int it = 0; it < p.max_iter; it++) {
        const double s = p.dangling ? dangling_sum_par(g, cur) : 0.0;
        const double base = (1.0 - p.d) / n + p.d * s / n;
        #pragma omp parallel for schedule(static)
        for (vid u = 0; u < n; u++) contrib[u] = g.out_deg[u] ? cur[u] / g.out_deg[u] : 0.0;

        const eid* ptr = g.in_ptr.data();
        const vid* nbr = g.in_nbr.data();
        const double* c = contrib.data();
        const double d = p.d;
        double* cr = cur;
        double* nx = nxt;
        double diff = sweep(p, bounds, n, [&](vid v) {
            double sum = 0;
            for (eid q = ptr[v]; q < ptr[v + 1]; q++) sum += c[nbr[q]];
            double nv = base + d * sum;
            nx[v] = nv;
            return std::fabs(nv - cr[v]);
        });
        std::swap(cur, nxt);                       // swap by pointer, no copy
        res.iters = it + 1;
        res.residual = diff;
        res.trace.push_back(diff);
        if (diff < p.tol) { res.converged = true; break; }
    }
    if (cur != r.data()) std::copy(cur, cur + n, r.data());
    return res;
}

// ---- V5: Gauss-Seidel (in place) -------------------------------------------------
// r[v] is written only by the thread that owns v in this sweep.
// contrib[v] = r[v]/outdeg(v) is read by other threads, so it is accessed atomically.
static PRResult pr_gauss_seidel(const Graph& g, const PRParams& p, const std::vector<vid>& bounds,
                                std::vector<double>& r) {
    const vid n = g.n;
    r.resize(n);
    std::vector<double> contrib(n);
    #pragma omp parallel for schedule(static)
    for (vid v = 0; v < n; v++) {
        r[v] = 1.0 / n;
        contrib[v] = g.out_deg[v] ? r[v] / g.out_deg[v] : 0.0;
    }
    set_schedule(p);
    PRResult res;
    for (int it = 0; it < p.max_iter; it++) {
        const double s = p.dangling ? dangling_sum_par(g, r.data()) : 0.0;
        const double base = (1.0 - p.d) / n + p.d * s / n;
        const eid* ptr = g.in_ptr.data();
        const vid* nbr = g.in_nbr.data();
        const int32_t* od = g.out_deg.data();
        double* c = contrib.data();
        double* rr = r.data();
        const double d = p.d;
        double diff = sweep(p, bounds, n, [&](vid v) {
            double sum = 0;
            for (eid q = ptr[v]; q < ptr[v + 1]; q++) {
                double x;
                #pragma omp atomic read
                x = c[nbr[q]];
                sum += x;
            }
            double nv = base + d * sum;
            double ov = rr[v];
            rr[v] = nv;
            double nc = od[v] ? nv / od[v] : 0.0;
            #pragma omp atomic write
            c[v] = nc;
            return std::fabs(nv - ov);
        });
        res.iters = it + 1;
        res.residual = diff;
        res.trace.push_back(diff);
        if (diff < p.tol) { res.converged = true; break; }
    }
    return res;
}

// ---- verifier (GAP spec, p.5) -------------------------------------------------
// Do one extra serial Jacobi iteration on the given scores and return the sum of
// changes.  A correct solution has this below the tolerance.
static double pr_verify_residual(const Graph& g, const PRParams& p, const std::vector<double>& r) {
    const vid n = g.n;
    double s = 0;
    if (p.dangling) for (vid u = 0; u < n; u++) if (g.out_deg[u] == 0) s += r[u];
    const double base = (1.0 - p.d) / n + p.d * s / n;
    std::vector<double> contrib(n);
    for (vid u = 0; u < n; u++) contrib[u] = g.out_deg[u] ? r[u] / g.out_deg[u] : 0.0;
    double err = 0;
    for (vid v = 0; v < n; v++) {
        double sum = 0;
        for (eid q = g.in_ptr[v]; q < g.in_ptr[v + 1]; q++) sum += contrib[g.in_nbr[q]];
        err += std::fabs(base + p.d * sum - r[v]);
    }
    return err;
}
