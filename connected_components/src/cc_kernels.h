// cc_kernels.h - Connected Components by label propagation.
//
// Every vertex starts with its own id as its label. In each sweep a vertex takes the
// smallest label among itself and its neighbours. Labels only ever decrease, and a label
// is always the id of some vertex in the same component, so when nothing changes every
// component carries one label: the smallest vertex id in it.
// Number of sweeps needed ~ graph diameter (how far the smallest label must travel).
//
// Versions (same Jacobi / Gauss-Seidel question as PageRank):
//   V0  serial Jacobi                             cc_serial_jacobi()
//   V1  OpenMP Jacobi: two label arrays            cc_jacobi()        (any partitioning)
//   V2  OpenMP Gauss-Seidel: one array, in place   cc_gauss_seidel()  (any partitioning)
//   +J  pointer jumping after every sweep: label[v] = label[label[v]] (option on V1/V2)
//   +R  degree reordering (same as PageRank V4)
//
// Jacobi:       a sweep reads only last sweep's labels -> sweep count is deterministic.
// Gauss-Seidel: a vertex may already see labels lowered earlier in the same sweep, so a
//               small label can travel far in one sweep; in parallel this depends on timing.
// Pointer jumping: label[v] is a vertex in v's component whose own label may already be
//               smaller, so copying it shortcuts long chains. Safe because label[x] <= x.
// Concurrent reads/writes of the shared label array use relaxed OpenMP atomics (no data race).
#pragma once
#include <algorithm>
#include <vector>
#include <omp.h>
#include "graph.h"

struct CCParams {
    int max_iter = 1000;     // cap: reaching it = "not converged"
    Part part = Part::STATIC;
    int chunk = 1024;
    bool jump = false;       // pointer jumping after each sweep
};

struct CCResult {
    int iters = 0;
    bool converged = false;
    long long last_changes = 0;        // labels changed in the last sweep (0 when converged)
    std::vector<long long> trace;      // labels changed in every sweep
};

static inline void cc_set_schedule(const CCParams& p) {
    if (p.part == Part::STATIC)  omp_set_schedule(omp_sched_static, 0);
    if (p.part == Part::DYNAMIC) omp_set_schedule(omp_sched_dynamic, p.chunk);
    if (p.part == Part::GUIDED)  omp_set_schedule(omp_sched_guided, 0);
}

// Runs body(v) for every vertex with the chosen partitioning; sums what it returns.
template <class F>
static inline long long cc_sweep(const CCParams& p, const std::vector<vid>& bounds, vid n, F body) {
    long long changed = 0;
    if (p.part == Part::EDGE) {
        const int T = (int)bounds.size() - 1;
        #pragma omp parallel num_threads(T) reduction(+:changed)
        {
            const int t = omp_get_thread_num();
            for (vid v = bounds[t]; v < bounds[t + 1]; v++) changed += body(v);
        }
    } else {
        #pragma omp parallel for schedule(runtime) reduction(+:changed)
        for (vid v = 0; v < n; v++) changed += body(v);
    }
    return changed;
}

// Pointer jumping on one array, in place: label[v] = label[label[v]].
static inline long long cc_jump(vid n, vid* comp) {
    long long changed = 0;
    #pragma omp parallel for schedule(static) reduction(+:changed)
    for (vid v = 0; v < n; v++) {
        vid c, cc;
        #pragma omp atomic read
        c = comp[v];
        #pragma omp atomic read
        cc = comp[c];
        if (cc < c) {
            #pragma omp atomic write
            comp[v] = cc;
            changed++;
        }
    }
    return changed;
}

// ---- V0: serial Jacobi ----------------------------------------------------------
static CCResult cc_serial_jacobi(const Graph& g, const CCParams& p, std::vector<vid>& comp) {
    const vid n = g.n;
    comp.resize(n);
    std::vector<vid> nxt(n);
    for (vid v = 0; v < n; v++) comp[v] = v;
    CCResult res;
    for (int it = 0; it < p.max_iter; it++) {
        long long changed = 0;
        for (vid v = 0; v < n; v++) {
            vid m = comp[v];
            for (eid q = g.in_ptr[v]; q < g.in_ptr[v + 1]; q++) m = std::min(m, comp[g.in_nbr[q]]);
            nxt[v] = m;
            changed += (m != comp[v]);
        }
        comp.swap(nxt);
        if (p.jump)
            for (vid v = 0; v < n; v++) {
                vid cc = comp[comp[v]];
                if (cc < comp[v]) { comp[v] = cc; changed++; }
            }
        res.iters = it + 1;
        res.last_changes = changed;
        res.trace.push_back(changed);
        if (changed == 0) { res.converged = true; break; }
    }
    return res;
}

// ---- V1: parallel Jacobi (two arrays) ------------------------------------------------
static CCResult cc_jacobi(const Graph& g, const CCParams& p, const std::vector<vid>& bounds,
                          std::vector<vid>& comp) {
    const vid n = g.n;
    comp.resize(n);
    std::vector<vid> nxt(n);
    #pragma omp parallel for schedule(static)
    for (vid v = 0; v < n; v++) { comp[v] = v; nxt[v] = v; }
    cc_set_schedule(p);
    vid* cur = comp.data();
    vid* nx = nxt.data();
    CCResult res;
    const eid* ptr = g.in_ptr.data();
    const vid* nbr = g.in_nbr.data();
    for (int it = 0; it < p.max_iter; it++) {
        const vid* c = cur;
        vid* w = nx;
        long long changed = cc_sweep(p, bounds, n, [&](vid v) -> long long {
            vid m = c[v];
            for (eid q = ptr[v]; q < ptr[v + 1]; q++) m = std::min(m, c[nbr[q]]);
            w[v] = m;
            return m != c[v];
        });
        std::swap(cur, nx);
        if (p.jump) changed += cc_jump(n, cur);
        res.iters = it + 1;
        res.last_changes = changed;
        res.trace.push_back(changed);
        if (changed == 0) { res.converged = true; break; }
    }
    if (cur != comp.data()) std::copy(cur, cur + n, comp.data());
    return res;
}

// ---- V2: parallel Gauss-Seidel (one array, in place) ----------------------------
static CCResult cc_gauss_seidel(const Graph& g, const CCParams& p, const std::vector<vid>& bounds,
                                std::vector<vid>& comp) {
    const vid n = g.n;
    comp.resize(n);
    #pragma omp parallel for schedule(static)
    for (vid v = 0; v < n; v++) comp[v] = v;
    cc_set_schedule(p);
    vid* c = comp.data();
    const eid* ptr = g.in_ptr.data();
    const vid* nbr = g.in_nbr.data();
    CCResult res;
    for (int it = 0; it < p.max_iter; it++) {
        long long changed = cc_sweep(p, bounds, n, [&](vid v) -> long long {
            vid old;
            #pragma omp atomic read
            old = c[v];
            vid m = old;
            for (eid q = ptr[v]; q < ptr[v + 1]; q++) {
                vid x;
                #pragma omp atomic read
                x = c[nbr[q]];
                m = std::min(m, x);
            }
            if (m < old) {
                #pragma omp atomic write
                c[v] = m;
                return 1;
            }
            return 0;
        });
        if (p.jump) changed += cc_jump(n, c);
        res.iters = it + 1;
        res.last_changes = changed;
        res.trace.push_back(changed);
        if (changed == 0) { res.converged = true; break; }
    }
    return res;
}

// ---- verifier: independent serial BFS ------------------------------------------------
// Labels are correct iff (a) every BFS component has one label and (b) different BFS
// components have different labels. Returns the number of vertices that break (a) or (b),
// so 0 = correct. Also reports the number of components and the largest one's size.
static long long cc_verify(const Graph& g, const std::vector<vid>& comp, vid& ncomp, vid& largest) {
    const vid n = g.n;
    std::vector<vid> bfs(n, -1), queue(n);
    std::vector<vid> owner(n, -1);   // owner[label] = BFS component that uses this label
    long long bad = 0;
    ncomp = 0; largest = 0;
    for (vid s = 0; s < n; s++) {
        if (bfs[s] != -1) continue;
        vid id = ncomp++;
        vid head = 0, tail = 0;
        queue[tail++] = s;
        bfs[s] = id;
        const vid lab = comp[s];
        if (lab < 0 || lab >= n) return n;
        if (owner[lab] != -1) bad++;        // label already used by another component
        owner[lab] = id;
        while (head < tail) {
            vid v = queue[head++];
            if (comp[v] != lab) bad++;     // component split into several labels
            for (eid q = g.in_ptr[v]; q < g.in_ptr[v + 1]; q++) {
                vid u = g.in_nbr[q];
                if (bfs[u] == -1) { bfs[u] = id; queue[tail++] = u; }
            }
        }
        largest = std::max(largest, tail);
    }
    return bad;
}
