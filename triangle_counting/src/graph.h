// graph.h - graph loading, CSR construction and degree-based reordering.
//
// The PageRank kernels use the "pull" direction (GAP spec): vertex v reads the
// scores of the vertices that link TO it.  So we store the IN-edges in CSR:
//   in_ptr[v] .. in_ptr[v+1]-1  are the positions in in_nbr[] of v's in-neighbours.
// We also keep out_deg[u] because each in-neighbour u contributes r[u]/out_deg[u].
//
// Supported inputs
//   *.el  : text edge list "src dst" per line ('#' or '%' lines are comments).
//           This is what SNAP files and `gapbs converter -e` produce.
//   *.sg  : gapbs serialized graph (`gapbs converter -b`). Fast to load.
//
// Cleaning: self-loops and duplicate edges are removed (gapbs does the same).
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>
#include <omp.h>

using vid = int32_t;   // vertex id

// How the vertex loop is split among threads (shared by all kernels).
enum class Part { STATIC, DYNAMIC, GUIDED, EDGE };
using eid = int64_t;   // edge index / offset

struct Graph {
    vid n = 0;                      // number of vertices
    eid m = 0;                      // number of directed arcs stored (= in_nbr.size())
    bool directed = true;
    std::vector<eid> in_ptr;        // size n+1
    std::vector<vid> in_nbr;        // size m
    std::vector<int32_t> out_deg;   // size n
    std::vector<int64_t> orig_id;   // orig_id[v] = id in the input file (empty = identity)

    eid in_deg(vid v) const { return in_ptr[v + 1] - in_ptr[v]; }
    int64_t original(vid v) const { return orig_id.empty() ? (int64_t)v : orig_id[v]; }
};

static inline bool ends_with(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

// Build the in-CSR from an edge list with the counting method
// (count per row -> prefix sum -> place), then sort each row and drop
// self-loops and duplicates.
static Graph build_from_edges(vid n, const std::vector<vid>& src, const std::vector<vid>& dst) {
    const eid m0 = (eid)src.size();
    std::vector<eid> cnt(n + 1, 0);
    for (eid k = 0; k < m0; k++) cnt[dst[k] + 1]++;                 // 1. count
    for (vid v = 0; v < n; v++) cnt[v + 1] += cnt[v];               // 2. prefix sum
    std::vector<vid> nbr(m0);
    {
        std::vector<eid> fill(cnt.begin(), cnt.end() - 1);
        for (eid k = 0; k < m0; k++) nbr[fill[dst[k]]++] = src[k];  // 3. place
    }
    // sort + unique each row, remove self-loops; record new row lengths
    std::vector<eid> len(n);
    #pragma omp parallel for schedule(dynamic, 1024)
    for (vid v = 0; v < n; v++) {
        vid* b = nbr.data() + cnt[v];
        vid* e = nbr.data() + cnt[v + 1];
        std::sort(b, e);
        e = std::unique(b, e);
        e = std::remove(b, e, v);
        len[v] = e - b;
    }
    Graph g;
    g.n = n;
    g.in_ptr.assign(n + 1, 0);
    for (vid v = 0; v < n; v++) g.in_ptr[v + 1] = g.in_ptr[v] + len[v];
    g.m = g.in_ptr[n];
    g.in_nbr.resize(g.m);
    #pragma omp parallel for schedule(dynamic, 1024)
    for (vid v = 0; v < n; v++)
        std::copy(nbr.begin() + cnt[v], nbr.begin() + cnt[v] + len[v], g.in_nbr.begin() + g.in_ptr[v]);
    g.out_deg.assign(n, 0);
    for (eid p = 0; p < g.m; p++) g.out_deg[g.in_nbr[p]]++;
    return g;
}

// ---- text edge list -------------------------------------------------------
static Graph load_el(const std::string& path, bool symmetrize, bool compact) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) throw std::runtime_error("cannot open " + path);
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    std::vector<char> buf(sz + 1);
    if (fread(buf.data(), 1, sz, f) != (size_t)sz) throw std::runtime_error("read error " + path);
    fclose(f);
    buf[sz] = '\0';

    std::vector<int64_t> a, b;
    a.reserve(sz / 12); b.reserve(sz / 12);
    const char* p = buf.data();
    const char* end = p + sz;
    auto skip_line = [&]() { while (p < end && *p != '\n') p++; if (p < end) p++; };
    auto read_int = [&](int64_t& x) -> bool {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\r')) p++;
        if (p >= end || *p < '0' || *p > '9') return false;
        x = 0;
        while (p < end && *p >= '0' && *p <= '9') x = x * 10 + (*p++ - '0');
        return true;
    };
    while (p < end) {
        if (*p == '#' || *p == '%' || *p == '\n' || *p == '\r') { skip_line(); continue; }
        int64_t x, y;
        if (read_int(x) && read_int(y)) { a.push_back(x); b.push_back(y); }
        skip_line();   // ignore anything else on the line (e.g. weights)
    }
    buf.clear(); buf.shrink_to_fit();

    Graph tmp;
    vid n;
    std::vector<vid> src(a.size()), dst(a.size());
    if (compact) {
        // relabel the ids that actually appear to 0..n-1 (needed for SNAP graphs)
        std::vector<int64_t> ids(a);
        ids.insert(ids.end(), b.begin(), b.end());
        std::sort(ids.begin(), ids.end());
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
        n = (vid)ids.size();
        #pragma omp parallel for
        for (size_t k = 0; k < a.size(); k++) {
            src[k] = (vid)(std::lower_bound(ids.begin(), ids.end(), a[k]) - ids.begin());
            dst[k] = (vid)(std::lower_bound(ids.begin(), ids.end(), b[k]) - ids.begin());
        }
        tmp.orig_id = std::move(ids);
    } else {
        int64_t mx = -1;
        for (size_t k = 0; k < a.size(); k++) mx = std::max(mx, std::max(a[k], b[k]));
        if (mx >= INT32_MAX) throw std::runtime_error("vertex id too large; use --compact");
        n = (vid)(mx + 1);
        for (size_t k = 0; k < a.size(); k++) { src[k] = (vid)a[k]; dst[k] = (vid)b[k]; }
    }
    a.clear(); a.shrink_to_fit(); b.clear(); b.shrink_to_fit();
    if (symmetrize) {
        size_t m0 = src.size();
        src.resize(2 * m0); dst.resize(2 * m0);
        for (size_t k = 0; k < m0; k++) { src[m0 + k] = dst[k]; dst[m0 + k] = src[k]; }
    }
    Graph g = build_from_edges(n, src, dst);
    g.directed = !symmetrize;
    g.orig_id = std::move(tmp.orig_id);
    return g;
}

// ---- gapbs serialized graph (.sg) -------------------------------------------
// Layout written by gapbs WriterBase::WriteSerializedGraph:
//   bool directed; int64 num_arcs; int64 num_nodes;
//   int64 out_offsets[n+1]; int32 out_neigh[num_arcs];
//   if directed: int64 in_offsets[n+1]; int32 in_neigh[num_arcs];
static Graph load_sg(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) throw std::runtime_error("cannot open " + path);
    fseek(f, 0, SEEK_END);
    long long fsz = ftell(f);
    fseek(f, 0, SEEK_SET);
    bool directed;
    int64_t m, n;
    if (fread(&directed, sizeof(bool), 1, f) != 1 || fread(&m, 8, 1, f) != 1 || fread(&n, 8, 1, f) != 1)
        throw std::runtime_error("bad .sg header");
    long long expect = 1 + 8 + 8 + (long long)(directed ? 2 : 1) * ((n + 1) * 8 + m * 4);
    if (expect != fsz)
        throw std::runtime_error(".sg size mismatch (weighted graph or different format?) " + path);
    std::vector<int64_t> off(n + 1);
    std::vector<int32_t> nb(m);
    auto rd = [&](void* p, size_t bytes) {
        if (fread(p, 1, bytes, f) != bytes) throw std::runtime_error("short read " + path);
    };
    rd(off.data(), (n + 1) * 8);
    rd(nb.data(), m * 4);
    std::vector<int32_t> outdeg(n);
    for (int64_t v = 0; v < n; v++) outdeg[v] = (int32_t)(off[v + 1] - off[v]);
    if (directed) {             // replace with the in-CSR
        rd(off.data(), (n + 1) * 8);
        rd(nb.data(), m * 4);
    }
    fclose(f);
    Graph g;
    g.n = (vid)n; g.m = m; g.directed = directed;
    g.in_ptr.assign(off.begin(), off.end());
    g.in_nbr = std::move(nb);
    g.out_deg = std::move(outdeg);
    return g;
}

static Graph load_graph(const std::string& path, bool symmetrize, bool compact) {
    if (ends_with(path, ".sg")) return load_sg(path);
    return load_el(path, symmetrize, compact);
}

// ---- V4: degree-based reordering --------------------------------------------
// New label 0 = vertex with the highest out-degree, 1 = next, ...
// In pull-based PR a vertex's score is read once per OUT-edge, so this packs the
// most frequently read scores into a small, cache-friendly region of memory.
// new2old[newid] = oldid. Neighbour lists are re-labelled and re-sorted.
static Graph reorder_by_outdeg(const Graph& g, std::vector<vid>& new2old) {
    const vid n = g.n;
    new2old.resize(n);
    std::iota(new2old.begin(), new2old.end(), 0);
    std::stable_sort(new2old.begin(), new2old.end(),
                     [&](vid x, vid y) { return g.out_deg[x] > g.out_deg[y]; });
    std::vector<vid> old2new(n);
    #pragma omp parallel for
    for (vid v = 0; v < n; v++) old2new[new2old[v]] = v;

    Graph h;
    h.n = n; h.m = g.m; h.directed = g.directed;
    h.in_ptr.assign(n + 1, 0);
    for (vid v = 0; v < n; v++) h.in_ptr[v + 1] = h.in_ptr[v] + g.in_deg(new2old[v]);
    h.in_nbr.resize(g.m);
    h.out_deg.resize(n);
    #pragma omp parallel for schedule(dynamic, 1024)
    for (vid v = 0; v < n; v++) {
        vid o = new2old[v];
        h.out_deg[v] = g.out_deg[o];
        eid q = h.in_ptr[v];
        for (eid p = g.in_ptr[o]; p < g.in_ptr[o + 1]; p++) h.in_nbr[q++] = old2new[g.in_nbr[p]];
        std::sort(h.in_nbr.begin() + h.in_ptr[v], h.in_nbr.begin() + h.in_ptr[v + 1]);
    }
    return h;
}

// ---- V3: edge-balanced partitioning -----------------------------------------
// Thread t gets vertices [bounds[t], bounds[t+1]).  Cost of a vertex is taken as
// (in-degree + 1): the +1 is the fixed per-vertex work, which matters for graphs
// like Kron that have many zero-degree vertices.  The prefix sum of the cost is
// simply in_ptr[v] + v, so each boundary is a binary search over v.
static std::vector<vid> edge_balanced_bounds(const Graph& g, int T) {
    std::vector<vid> b(T + 1);
    const eid total = g.m + g.n;
    b[0] = 0; b[T] = g.n;
    for (int t = 1; t < T; t++) {
        eid target = total * t / T;
        vid lo = 0, hi = g.n;                 // first v with in_ptr[v]+v >= target
        while (lo < hi) {
            vid mid = lo + (hi - lo) / 2;
            if (g.in_ptr[mid] + mid < target) lo = mid + 1; else hi = mid;
        }
        b[t] = lo;
    }
    return b;
}

// ---- make an undirected copy (CC needs both edge directions) -------------------
// Our CSR keeps only in-edges; for a directed graph, add every edge reversed too.
static inline Graph symmetrized(const Graph& g) {
    std::vector<vid> src(2 * g.m), dst(2 * g.m);
    eid k = 0;
    for (vid v = 0; v < g.n; v++)
        for (eid p = g.in_ptr[v]; p < g.in_ptr[v + 1]; p++) {
            vid u = g.in_nbr[p];
            src[k] = u; dst[k] = v; k++;
            src[k] = v; dst[k] = u; k++;
        }
    Graph h = build_from_edges(g.n, src, dst);
    h.directed = false;
    h.orig_id = g.orig_id;
    return h;
}
