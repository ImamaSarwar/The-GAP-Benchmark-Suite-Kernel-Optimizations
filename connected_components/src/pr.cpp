// pr.cpp - driver: loads a graph, runs one PageRank configuration for N trials,
// verifies the result and appends one CSV row per trial.
//
// Examples
//   ./bin/pr -f data/g6.el -v V0 --dangling 1 --tol 1e-10 --print-scores
//   ./bin/pr -f data/kron18.sg -v V3 -t 8 -n 5 --csv results/pr.csv
//   ./bin/pr -f data/kron18.sg --method gs --part dynamic --reorder 1 -t 4 -n 5 --csv results/pr.csv
// Run ./bin/pr -h for all options.
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include <omp.h>
#include "graph.h"
#include "pr_kernels.h"

struct Config {
    std::string file, graph_name, csv, trace, preset;
    std::string method = "jacobi";   // jacobi | gs
    bool serial = false;             // V0
    bool reorder = false;
    bool symmetrize = false, compact = false;
    bool check = false, print_scores = false;
    int threads = 0, trials = 5, top = 10;
    PRParams p;
};

static void usage() {
    printf(
        "usage: pr -f GRAPH [options]\n"
        "  -f FILE            graph: .el (text edge list) or .sg (gapbs serialized)\n"
        "  -v V0..V5          preset version (V0 serial, V1 static, V2 dynamic, V3 edge-balanced,\n"
        "                     V4 edge-balanced+reorder, V5 Gauss-Seidel edge-balanced)\n"
        "  --method jacobi|gs override method\n"
        "  --part static|dynamic|guided|edge   override partitioning\n"
        "  --reorder 0|1      override degree reordering\n"
        "  --chunk N          chunk for dynamic (default 1024)\n"
        "  -t N               threads (default: OMP default)\n"
        "  -n N               trials (default 5)\n"
        "  --d X              damping (default 0.85)\n"
        "  --tol X            tolerance (default 1e-4)\n"
        "  --max-iter N       iteration cap (default 1000)\n"
        "  --dangling 0|1     add dangling-page term (default 0, as in GAP spec)\n"
        "  --sym              symmetrize a .el graph     --compact   relabel .el ids to 0..n-1\n"
        "  --name NAME        graph name for the CSV (default: file name)\n"
        "  --csv FILE         append one row per trial\n"
        "  --trace FILE       append residual-per-iteration of trial 0\n"
        "  --check            compare scores with serial V0 (L1 and top-10 overlap)\n"
        "  --top K            print top K vertices (default 10)\n"
        "  --print-scores     print every score (small graphs)\n");
}

static void apply_preset(Config& c, const std::string& v) {
    c.preset = v;
    c.serial = false; c.method = "jacobi"; c.reorder = false; c.p.part = Part::STATIC;
    if (v == "V0") c.serial = true;
    else if (v == "V1") c.p.part = Part::STATIC;
    else if (v == "V2") c.p.part = Part::DYNAMIC;
    else if (v == "V3") c.p.part = Part::EDGE;
    else if (v == "V4") { c.p.part = Part::EDGE; c.reorder = true; }
    else if (v == "V5") { c.method = "gs"; c.p.part = Part::EDGE; }
    else { fprintf(stderr, "unknown version %s\n", v.c_str()); exit(1); }
}

static Part parse_part(const std::string& s) {
    if (s == "static") return Part::STATIC;
    if (s == "dynamic") return Part::DYNAMIC;
    if (s == "guided") return Part::GUIDED;
    if (s == "edge") return Part::EDGE;
    fprintf(stderr, "unknown --part %s\n", s.c_str()); exit(1);
}
static const char* part_name(Part p) {
    switch (p) {
        case Part::STATIC: return "static";
        case Part::DYNAMIC: return "dynamic";
        case Part::GUIDED: return "guided";
        default: return "edge";
    }
}

// Version label derived from the actual configuration, so the CSV is unambiguous.
static std::string version_label(const Config& c) {
    if (c.serial) return "V0";
    if (c.method == "gs") return "V5";
    if (!c.reorder) {
        if (c.p.part == Part::STATIC) return "V1";
        if (c.p.part == Part::DYNAMIC) return "V2";
        if (c.p.part == Part::GUIDED) return "V2-guided";
        return "V3";
    }
    if (c.p.part == Part::EDGE) return "V4";
    return std::string("V4-") + part_name(c.p.part);   // reorder with a non-edge schedule
}

static Config parse(int argc, char** argv) {
    Config c;
    for (int i = 1; i < argc; i++)   // preset first, so later flags override it
        if (std::string(argv[i]) == "-v" && i + 1 < argc) apply_preset(c, argv[i + 1]);
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) { fprintf(stderr, "missing value for %s\n", a.c_str()); exit(1); }
            return argv[++i];
        };
        if (a == "-h" || a == "--help") { usage(); exit(0); }
        else if (a == "-f") c.file = next();
        else if (a == "-v") next();
        else if (a == "--method") { c.method = next(); c.serial = false;
            if (c.method != "jacobi" && c.method != "gs") { fprintf(stderr, "bad --method\n"); exit(1); } }
        else if (a == "--part") { c.p.part = parse_part(next()); c.serial = false; }
        else if (a == "--reorder") c.reorder = std::stoi(next()) != 0;
        else if (a == "--chunk") c.p.chunk = std::stoi(next());
        else if (a == "-t") c.threads = std::stoi(next());
        else if (a == "-n") c.trials = std::stoi(next());
        else if (a == "--d") c.p.d = std::stod(next());
        else if (a == "--tol") c.p.tol = std::stod(next());
        else if (a == "--max-iter") c.p.max_iter = std::stoi(next());
        else if (a == "--dangling") c.p.dangling = std::stoi(next()) != 0;
        else if (a == "--sym") c.symmetrize = true;
        else if (a == "--compact") c.compact = true;
        else if (a == "--name") c.graph_name = next();
        else if (a == "--csv") c.csv = next();
        else if (a == "--trace") c.trace = next();
        else if (a == "--check") c.check = true;
        else if (a == "--top") c.top = std::stoi(next());
        else if (a == "--print-scores") c.print_scores = true;
        else { fprintf(stderr, "unknown option %s\n", a.c_str()); usage(); exit(1); }
    }
    if (c.file.empty()) { usage(); exit(1); }
    if (c.graph_name.empty()) {
        std::string s = c.file;
        size_t sl = s.find_last_of('/');
        if (sl != std::string::npos) s = s.substr(sl + 1);
        size_t dot = s.find_last_of('.');
        if (dot != std::string::npos) s = s.substr(0, dot);
        c.graph_name = s;
    }
    if (c.serial) c.threads = 1;
    if (c.threads <= 0) c.threads = omp_get_max_threads();
    return c;
}

static bool file_empty(const std::string& path) {
    FILE* f = fopen(path.c_str(), "r");
    if (!f) return true;
    fseek(f, 0, SEEK_END);
    bool e = ftell(f) == 0;
    fclose(f);
    return e;
}

static void print_degree_stats(const Graph& g) {
    std::vector<eid> L(g.n);
    eid empty = 0;
    for (vid v = 0; v < g.n; v++) { L[v] = g.in_deg(v); if (!L[v]) empty++; }
    std::sort(L.begin(), L.end());
    vid dang = 0;
    int32_t maxout = 0;
    for (vid v = 0; v < g.n; v++) { if (!g.out_deg[v]) dang++; maxout = std::max(maxout, g.out_deg[v]); }
    auto q = [&](double f) { return L[std::min<vid>(g.n - 1, (vid)(f * g.n))]; };
    printf("graph: n = %d, arcs = %lld, %s, dangling (outdeg 0) = %d\n", g.n, (long long)g.m,
           g.directed ? "directed" : "undirected", dang);
    printf("in-degree: mean %.2f, median %lld, 99%% %lld, 99.9%% %lld, max %lld, zero %lld | max out-degree %d\n",
           (double)g.m / g.n, (long long)q(0.5), (long long)q(0.99), (long long)q(0.999),
           (long long)L[g.n - 1], (long long)empty, maxout);
}

int main(int argc, char** argv) {
    Config c = parse(argc, argv);
    omp_set_num_threads(c.threads);
    const std::string ver = version_label(c);
    const char* sched = c.serial ? "serial" : part_name(c.p.part);

    double t0 = omp_get_wtime();
    Graph g = load_graph(c.file, c.symmetrize, c.compact);
    printf("loaded %s in %.2f s (not timed in results)\n", c.file.c_str(), omp_get_wtime() - t0);
    print_degree_stats(g);
    printf("config: %s method=%s schedule=%s reorder=%d threads=%d d=%.3f tol=%.1e max_iter=%d dangling=%d\n",
           ver.c_str(), c.serial ? "jacobi" : c.method.c_str(), sched, (int)c.reorder, c.threads, c.p.d,
           c.p.tol, c.p.max_iter, (int)c.p.dangling);

    // V4/V5: reordering is part of the measured cost (GAP rule), reported separately.
    Graph gr;
    std::vector<vid> new2old;
    double reorder_ms = 0;
    if (c.reorder) {
        double a = omp_get_wtime();
        gr = reorder_by_outdeg(g, new2old);
        reorder_ms = (omp_get_wtime() - a) * 1e3;
        printf("reordering took %.2f ms\n", reorder_ms);
    }
    const Graph& run_g = c.reorder ? gr : g;
    std::vector<vid> bounds;
    if (!c.serial && c.p.part == Part::EDGE) bounds = edge_balanced_bounds(run_g, c.threads);

    std::vector<double> ref;   // serial reference for --check
    if (c.check) {
        PRParams rp = c.p;
        pr_serial_jacobi(g, rp, ref);
    }

    bool need_header = !c.csv.empty() && file_empty(c.csv);
    FILE* csv = c.csv.empty() ? nullptr : fopen(c.csv.c_str(), "a");
    if (need_header && csv)
        fprintf(csv, "kernel,graph,version,method,threads,schedule,reorder,run,iterations,converged,"
                     "final_residual,time_ms,preprocess_ms,total_ms,verify_residual,verify_ok,"
                     "l1_vs_serial,d,tol,max_iter,dangling,n,arcs\n");

    std::vector<double> times, scores, final_scores;
    std::vector<int> iters;
    for (int trial = 0; trial < c.trials; trial++) {
        double a = omp_get_wtime();
        PRResult res;
        if (c.serial) res = pr_serial_jacobi(run_g, c.p, scores);
        else if (c.method == "gs") res = pr_gauss_seidel(run_g, c.p, bounds, scores);
        else res = pr_jacobi(run_g, c.p, bounds, scores);
        double kernel_ms = (omp_get_wtime() - a) * 1e3;

        // map scores back to original labels (counted as preprocessing cost)
        double map_ms = 0;
        if (c.reorder) {
            double b = omp_get_wtime();
            final_scores.resize(g.n);
            #pragma omp parallel for
            for (vid v = 0; v < g.n; v++) final_scores[new2old[v]] = scores[v];
            map_ms = (omp_get_wtime() - b) * 1e3;
        } else {
            final_scores = scores;
        }
        double pre_ms = reorder_ms + map_ms;
        double vres = pr_verify_residual(g, c.p, final_scores);
        bool vok = vres < c.p.tol;
        double l1 = -1;
        if (c.check) {
            l1 = 0;
            for (vid v = 0; v < g.n; v++) l1 += std::fabs(final_scores[v] - ref[v]);
        }
        times.push_back(kernel_ms);
        iters.push_back(res.iters);
        printf("trial %d: %4d iterations %s, residual %.3e, kernel %.2f ms, total %.2f ms, verify %.3e (%s)%s\n",
               trial, res.iters, res.converged ? "converged" : "NOT CONVERGED (hit cap)", res.residual,
               kernel_ms, kernel_ms + pre_ms, vres, vok ? "ok" : "FAIL",
               c.check ? (std::string(", L1 vs serial ") + std::to_string(l1)).c_str() : "");
        if (csv)
            fprintf(csv, "pr,%s,%s,%s,%d,%s,%d,%d,%d,%s,%.6e,%.4f,%.4f,%.4f,%.6e,%d,%.6e,%g,%g,%d,%d,%d,%lld\n",
                    c.graph_name.c_str(), ver.c_str(), c.serial ? "jacobi" : c.method.c_str(), c.threads,
                    sched, (int)c.reorder, trial, res.iters, res.converged ? "yes" : "no", res.residual,
                    kernel_ms, pre_ms, kernel_ms + pre_ms, vres, (int)vok, l1, c.p.d, c.p.tol, c.p.max_iter,
                    (int)c.p.dangling, g.n, (long long)g.m);
        if (trial == 0 && !c.trace.empty()) {
            bool th = file_empty(c.trace);
            FILE* tf = fopen(c.trace.c_str(), "a");
            if (tf) {
                if (th) fprintf(tf, "kernel,graph,version,method,threads,schedule,reorder,d,iteration,residual\n");
                for (size_t k = 0; k < res.trace.size(); k++)
                    fprintf(tf, "pr,%s,%s,%s,%d,%s,%d,%g,%zu,%.6e\n", c.graph_name.c_str(), ver.c_str(),
                            c.serial ? "jacobi" : c.method.c_str(), c.threads, sched, (int)c.reorder, c.p.d,
                            k + 1, res.trace[k]);
                fclose(tf);
            }
        }
    }
    if (csv) fclose(csv);

    std::vector<double> st = times;
    std::sort(st.begin(), st.end());
    std::vector<int> si = iters;
    std::sort(si.begin(), si.end());
    printf("summary: median kernel %.2f ms | iterations min %d median %d max %d\n",
           st[st.size() / 2], si.front(), si[si.size() / 2], si.back());

    // top-K of the last trial, in original vertex ids
    double total = 0;
    for (double x : final_scores) total += x;
    printf("sum of scores = %.10f\n", total);
    std::vector<vid> idx(g.n);
    std::iota(idx.begin(), idx.end(), 0);
    int K = std::min<int>(c.top, g.n);
    std::partial_sort(idx.begin(), idx.begin() + K, idx.end(),
                      [&](vid x, vid y) { return final_scores[x] > final_scores[y]; });
    printf("top %d (original id : score)\n", K);
    for (int k = 0; k < K; k++) printf("  %2d. %lld : %.8f\n", k + 1, (long long)g.original(idx[k]), final_scores[idx[k]]);
    if (c.check) {
        std::vector<vid> ri(g.n);
        std::iota(ri.begin(), ri.end(), 0);
        std::partial_sort(ri.begin(), ri.begin() + K, ri.end(), [&](vid x, vid y) { return ref[x] > ref[y]; });
        int overlap = 0;
        for (int k = 0; k < K; k++)
            if (std::find(ri.begin(), ri.begin() + K, idx[k]) != ri.begin() + K) overlap++;
        printf("top-%d overlap with serial V0: %d/%d\n", K, overlap, K);
    }
    if (c.print_scores)
        for (vid v = 0; v < g.n; v++) printf("score %lld %.6f\n", (long long)g.original(v), final_scores[v]);
    return 0;
}
