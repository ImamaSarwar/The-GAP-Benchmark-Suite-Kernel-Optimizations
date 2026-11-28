// tc.cpp - driver for Triangle Counting: loads a graph (made undirected), runs one
// configuration for N trials, checks the count with an independent algorithm and
// appends one CSV row per trial.
//
// Examples
//   ./bin/tc -f data/tc_small.el --sym -v V0           (expects 12 triangles)
//   ./bin/tc -f data/kron18.sg -v V3 -t 4 -n 5 --csv results/tc_results.csv
//   ./bin/tc -f data/kron18.sg --part dynamic --reorder auto -t 4
// Run ./bin/tc -h for all options.
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include <omp.h>
#include "graph.h"
#include "tc_kernels.h"

struct Config {
    std::string file, graph_name, csv;
    bool serial = false, symmetrize = false, compact = false, verify = true;
    std::string reorder = "0";    // 0 | 1 | auto
    Part part = Part::STATIC;
    int chunk = 64, threads = 0, trials = 5;
};

static void usage() {
    printf(
        "usage: tc -f GRAPH [options]\n"
        "  -f FILE            graph: .el (text edge list) or .sg (gapbs serialized); made undirected\n"
        "  -v V0..V3          preset: V0 serial, V1 static, V2 dynamic(64), V3 dynamic + degree relabelling\n"
        "  --part static|dynamic|guided|edge   override partitioning\n"
        "  --chunk N          chunk for dynamic (default 64, as in gapbs)\n"
        "  --reorder 0|1|auto degree relabelling; auto = GAP heuristic (only if degrees are skewed)\n"
        "  -t N               threads (default: OMP default)\n"
        "  -n N               trials (default 5)\n"
        "  --sym              symmetrize a .el graph     --compact   relabel .el ids to 0..n-1\n"
        "  --name NAME        graph name for the CSV (default: file name)\n"
        "  --csv FILE         append one row per trial\n"
        "  --no-verify        skip the independent check (it runs once, not timed)\n");
}

static void apply_preset(Config& c, const std::string& v) {
    c.serial = false; c.reorder = "0"; c.part = Part::STATIC;
    if (v == "V0") c.serial = true;
    else if (v == "V1") {}
    else if (v == "V2") c.part = Part::DYNAMIC;
    else if (v == "V3") { c.part = Part::DYNAMIC; c.reorder = "1"; }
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
static std::string version_label(const Config& c, bool relabelled) {
    if (c.serial) return relabelled ? "V0+R" : "V0";
    if (!relabelled) {
        if (c.part == Part::STATIC) return "V1";
        if (c.part == Part::DYNAMIC) return "V2";
        return std::string("V2-") + part_name(c.part);
    }
    if (c.part == Part::DYNAMIC) return "V3";
    return std::string("V3-") + part_name(c.part);
}

static Config parse(int argc, char** argv) {
    Config c;
    for (int i = 1; i < argc; i++)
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
        else if (a == "--part") { c.part = parse_part(next()); c.serial = false; }
        else if (a == "--chunk") c.chunk = std::stoi(next());
        else if (a == "--reorder") { c.reorder = next();
            if (c.reorder != "0" && c.reorder != "1" && c.reorder != "auto") { fprintf(stderr, "bad --reorder\n"); exit(1); } }
        else if (a == "-t") c.threads = std::stoi(next());
        else if (a == "-n") c.trials = std::stoi(next());
        else if (a == "--sym") c.symmetrize = true;
        else if (a == "--compact") c.compact = true;
        else if (a == "--name") c.graph_name = next();
        else if (a == "--csv") c.csv = next();
        else if (a == "--no-verify") c.verify = false;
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

int main(int argc, char** argv) {
    Config c = parse(argc, argv);
    omp_set_num_threads(c.threads);

    double t0 = omp_get_wtime();
    Graph g = load_graph(c.file, c.symmetrize, c.compact);
    if (g.directed) {
        printf("graph is directed: symmetrizing (triangles of the undirected graph)\n");
        g = symmetrized(g);
    }
    eid maxdeg = 0;
    for (vid v = 0; v < g.n; v++) maxdeg = std::max(maxdeg, g.in_deg(v));
    printf("loaded %s in %.2f s (not timed): n = %d, undirected edges = %lld, max degree %lld\n",
           c.file.c_str(), omp_get_wtime() - t0, g.n, (long long)(g.m / 2), (long long)maxdeg);

    const bool heuristic = worth_relabelling(g);
    const bool relabel = c.reorder == "1" || (c.reorder == "auto" && heuristic);
    const std::string ver = version_label(c, relabel);
    const char* sched = c.serial ? "serial" : part_name(c.part);
    printf("GAP relabelling heuristic says: %s | this run: reorder=%s -> %s\n",
           heuristic ? "relabel (skewed degrees)" : "don't relabel", c.reorder.c_str(),
           relabel ? "relabelled" : "not relabelled");
    printf("config: %s schedule=%s threads=%d\n", ver.c_str(), sched, c.threads);

    uint64_t expected = 0;
    double verify_ms = 0;
    if (c.verify) {
        double a = omp_get_wtime();
        expected = tc_verify_count(g);
        verify_ms = (omp_get_wtime() - a) * 1e3;
        printf("independent check (forward algorithm): %llu triangles (%.1f ms, not timed)\n",
               (unsigned long long)expected, verify_ms);
    }

    bool need_header = !c.csv.empty() && file_empty(c.csv);
    FILE* csv = c.csv.empty() ? nullptr : fopen(c.csv.c_str(), "a");
    if (need_header && csv)
        fprintf(csv, "kernel,graph,version,threads,schedule,reorder,heuristic_says_relabel,run,triangles,"
                     "time_ms,preprocess_ms,total_ms,verify_ok,n,edges\n");

    std::vector<double> times, totals;
    uint64_t count = 0;
    bool all_ok = true;
    for (int trial = 0; trial < c.trials; trial++) {
        // GAP rule for TC: relabelling is part of the measured time, so it is redone and
        // timed in every trial (reported separately as preprocess_ms).
        double pre_ms = 0;
        Graph gr;
        std::vector<vid> new2old;
        std::vector<vid> bounds;
        if (relabel) {
            double a = omp_get_wtime();
            gr = reorder_by_outdeg(g, new2old);
            pre_ms = (omp_get_wtime() - a) * 1e3;
        }
        const Graph& run_g = relabel ? gr : g;
        if (!c.serial && c.part == Part::EDGE) bounds = edge_balanced_bounds(run_g, c.threads);

        double a = omp_get_wtime();
        count = c.serial ? tc_serial(run_g) : tc_parallel(run_g, c.part, c.chunk, bounds);
        double kernel_ms = (omp_get_wtime() - a) * 1e3;

        bool ok = !c.verify || count == expected;
        all_ok = all_ok && ok;
        times.push_back(kernel_ms);
        totals.push_back(kernel_ms + pre_ms);
        printf("trial %d: %llu triangles, kernel %.2f ms, relabel %.2f ms, total %.2f ms, check %s\n", trial,
               (unsigned long long)count, kernel_ms, pre_ms, kernel_ms + pre_ms,
               c.verify ? (ok ? "ok" : "MISMATCH") : "skipped");
        if (csv)
            fprintf(csv, "tc,%s,%s,%d,%s,%d,%d,%d,%llu,%.4f,%.4f,%.4f,%d,%d,%lld\n", c.graph_name.c_str(),
                    ver.c_str(), c.threads, sched, (int)relabel, (int)heuristic, trial, (unsigned long long)count,
                    kernel_ms, pre_ms, kernel_ms + pre_ms, c.verify ? (int)ok : -1, g.n, (long long)(g.m / 2));
    }
    if (csv) fclose(csv);
    std::sort(times.begin(), times.end());
    std::sort(totals.begin(), totals.end());
    printf("summary: %llu triangles | median kernel %.2f ms | median total %.2f ms | check %s\n",
           (unsigned long long)count, times[times.size() / 2], totals[totals.size() / 2],
           c.verify ? (all_ok ? "ok" : "FAILED") : "skipped");
    return all_ok ? 0 : 2;
}
