// tc_kernels.h - Triangle Counting (GAP kernel 6).
//
// Counts each triangle exactly once by only accepting it in one orientation, u > v > w
// (the method of the GAP reference code, "ordered count"):
//   for every vertex u
//     for every neighbour v of u with v < u
//       count the common neighbours w of u and v with w < v
// Neighbour lists are sorted, so "common neighbours" is a merge of two sorted lists and
// each scan can stop as soon as it passes v (or u). No triangle is counted twice and no
// atomics are needed: the only shared result is the total, summed with a reduction.
//
// Versions:
//   V0  serial
//   V1  OpenMP parallel for over u, schedule(static), reduction(+:count)
//   V2  schedule(dynamic, 64) - work per vertex is very uneven on skewed graphs
//   V3  V2 on a graph relabelled by degree (highest degree -> smallest id)
//
// Why relabelling helps: with u > v > w, a vertex only ever scans its neighbours with
// SMALLER ids. Giving the hubs the smallest ids means hubs have almost no smaller
// neighbours, so the huge hub lists are rarely scanned. The GAP reference relabels only
// when the degree distribution is skewed (worth_relabelling below).
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include <omp.h>
#include "graph.h"

// triangles (u, v, w) with u > v > w, for one vertex u
__attribute__((always_inline)) static inline uint64_t tc_vertex(const eid* ptr, const vid* nbr, vid u) {
    uint64_t count = 0;
    const vid* nu = nbr + ptr[u];
    const vid* nu_end = nbr + ptr[u + 1];
    for (const vid* pv = nu; pv < nu_end; pv++) {
        const vid v = *pv;
        if (v > u) break;                       // sorted: all remaining neighbours are > u
        const vid* it = nu;                     // walks N(u) in step with N(v)
        for (eid q = ptr[v]; q < ptr[v + 1]; q++) {
            const vid w = nbr[q];
            if (w > v) break;
            while (*it < w) it++;               // stops at v at the latest, since w < v
            if (*it == w) count++;
        }
    }
    return count;
}

// ---- V0: serial ------------------------------------------------------------------
static uint64_t tc_serial(const Graph& g) {
    uint64_t total = 0;
    for (vid u = 0; u < g.n; u++) total += tc_vertex(g.in_ptr.data(), g.in_nbr.data(), u);
    return total;
}

// ---- V1-V3: OpenMP ---------------------------------------------------------------
static uint64_t tc_parallel(const Graph& g, Part part, int chunk, const std::vector<vid>& bounds) {
    const eid* ptr = g.in_ptr.data();
    const vid* nbr = g.in_nbr.data();
    uint64_t total = 0;
    if (part == Part::EDGE) {
        const int T = (int)bounds.size() - 1;
        #pragma omp parallel num_threads(T) reduction(+:total)
        {
            const int t = omp_get_thread_num();
            const eid* lp = ptr;
            const vid* ln = nbr;
            uint64_t local = 0;
            for (vid u = bounds[t]; u < bounds[t + 1]; u++) local += tc_vertex(lp, ln, u);
            total += local;
        }
        return total;
    }
    if (part == Part::STATIC)  omp_set_schedule(omp_sched_static, 0);
    if (part == Part::DYNAMIC) omp_set_schedule(omp_sched_dynamic, chunk);
    if (part == Part::GUIDED)  omp_set_schedule(omp_sched_guided, 0);
    const vid n = g.n;
    #pragma omp parallel reduction(+:total)
    {
        const eid* lp = ptr;              // thread-local copies: lets the compiler keep them in
        const vid* ln = nbr;              // registers instead of reloading them from shared memory
        uint64_t local = 0;
        #pragma omp for schedule(runtime) nowait
        for (vid u = 0; u < n; u++) local += tc_vertex(lp, ln, u);
        total += local;
    }
    return total;
}

// ---- GAP heuristic: relabel only if the degree distribution is skewed --------------
// Same rule as gapbs tc.cc: skip if average degree < 10; otherwise sample 1000 degrees
// and relabel if (sample average / 1.3) > sample median.
static bool worth_relabelling(const Graph& g) {
    const double avg_degree = (double)g.m / g.n;
    if (avg_degree < 10) return false;
    const vid samples = std::min<vid>(1000, g.n);
    std::vector<eid> deg(samples);
    double sum = 0;
    for (vid i = 0; i < samples; i++) {     // evenly spaced vertices (deterministic sample)
        vid v = (vid)((int64_t)i * g.n / samples);
        deg[i] = g.in_deg(v);
        sum += deg[i];
    }
    std::sort(deg.begin(), deg.end());
    const double avg = sum / samples, median = (double)deg[samples / 2];
    return avg / 1.3 > median;
}

// ---- independent verifier: "forward" algorithm with a bitmap ------------------------
// Orients every edge from the lower-ranked to the higher-ranked endpoint, where rank =
// (degree, id), then for each u marks its out-neighbours and counts, for each out-neighbour
// v, the out-neighbours of v that are marked. A different algorithm from the kernel, using
// no relabelled graph and no merge, so a bug in the kernel or the relabelling cannot hide.
static uint64_t tc_verify_count(const Graph& g) {
    const vid n = g.n;
    auto before = [&](vid a, vid b) {
        eid da = g.in_deg(a), db = g.in_deg(b);
        return da < db || (da == db && a < b);
    };
    std::vector<eid> optr(n + 1, 0);
    for (vid u = 0; u < n; u++)
        for (eid p = g.in_ptr[u]; p < g.in_ptr[u + 1]; p++)
            if (before(u, g.in_nbr[p])) optr[u + 1]++;
    for (vid u = 0; u < n; u++) optr[u + 1] += optr[u];
    std::vector<vid> out(optr[n]);
    for (vid u = 0; u < n; u++) {
        eid k = optr[u];
        for (eid p = g.in_ptr[u]; p < g.in_ptr[u + 1]; p++)
            if (before(u, g.in_nbr[p])) out[k++] = g.in_nbr[p];
    }
    uint64_t total = 0;
    #pragma omp parallel reduction(+:total)
    {
        std::vector<char> mark(n, 0);
        #pragma omp for schedule(dynamic, 256)
        for (vid u = 0; u < n; u++) {
            for (eid p = optr[u]; p < optr[u + 1]; p++) mark[out[p]] = 1;
            for (eid p = optr[u]; p < optr[u + 1]; p++) {
                vid v = out[p];
                for (eid q = optr[v]; q < optr[v + 1]; q++) total += mark[out[q]];
            }
            for (eid p = optr[u]; p < optr[u + 1]; p++) mark[out[p]] = 0;
        }
    }
    return total;
}
