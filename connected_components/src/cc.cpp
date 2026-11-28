// cc.cpp - driver for Connected Components: loads a graph, runs one configuration for
// N trials, verifies every result with an independent BFS and appends CSV rows.
//
// Examples
//   ./bin/cc -f data/cc_small.el --sym -v V0 --print-labels
//   ./bin/cc -f data/kron18.sg -v V2 -t 4 -n 5 --csv results/cc.csv
//   ./bin/cc -f data/grid1000.el --sym --method jacobi --part static -t 4 -n 3
// Run ./bin/cc -h for all options.
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <string>
#include <vector>
#include <omp.h>
#include "graph.h"
#include "cc_kernels.h"

struct Config {
    std::string file, graph_name, csv, trace;
    std::string method = "jacobi";   // jacobi | gs
    bool serial = false, reorder = false, symmetrize = false, compact = false;
    bool check = false, print_labels = false;
    int threads = 0, trials = 5;
    CCParams p;
};

static void usage() {
    printf(
        "usage: cc -f GRAPH [options]\n"
        "  -f FILE            graph: .el (text edge list) or .sg (gapbs serialized)\n"
        "  -v V0..V4          preset: V0 serial Jacobi, V1 Jacobi, V2 Gauss-Seidel,\n"
        "                     V3 Jacobi + pointer jumping, V4 Gauss-Seidel + pointer jumping\n"
        "                     (V1-V4 use edge-balanced partitioning)\n"
        "  --method jacobi|gs override method\n"
        "  --part static|dynamic|guided|edge   override partitioning\n"
        "  --jump 0|1         pointer jumping after each sweep\n"
        "  --reorder 0|1      degree reordering\n"
        "  --chunk N          chunk for dynamic (default 1024)\n"
        "  -t N               threads (default: OMP default)\n"
        "  -n N               trials (default 5)\n"
        "  --max-iter N       iteration cap (default 1000)\n"
        "  --sym              symmetrize a .el graph     --compact   relabel .el ids to 0..n-1\n"
        "  --name NAME        graph name for the CSV (default: file name)\n"
        "  --csv FILE         append one row per trial\n"
        "  --trace FILE       append changed-labels-per-sweep of trial 0\n"
        "  --check            compare labels with serial V0\n"
        "  --print-labels     print every vertex's label (small graphs)\n");
}

static void apply_preset(Config& c, const std::string& v) {
    c.serial = false; c.method = "jacobi"; c.p.jump = false; c.p.part = Part::EDGE;
    if (v == "V0") c.serial = true;
    else if (v == "V1") {}
    else if (v == "V2") c.method = "gs";
    else if (v == "V3") c.p.jump = true;
    else if (v == "V4") { c.method = "gs"; c.p.jump = true; }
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
static std::string version_label(const Config& c) {
    if (c.serial) return c.p.jump ? "V0+J" : "V0";
    if (c.method == "gs") return c.p.jump ? "V4" : "V2";
    return c.p.jump ? "V3" : "V1";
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
        else if (a == "--method") { c.method = next(); c.serial = false;
            if (c.method != "jacobi" && c.method != "gs") { fprintf(stderr, "bad --method\n"); exit(1); } }
        else if (a == "--part") { c.p.part = parse_part(next()); c.serial = false; }
        else if (a == "--jump") c.p.jump = std::stoi(next()) != 0;
        else if (a == "--reorder") c.reorder = std::stoi(next()) != 0;
        else if (a == "--chunk") c.p.chunk = std::stoi(next());
        else if (a == "-t") c.threads = std::stoi(next());
        else if (a == "-n") c.trials = std::stoi(next());
        else if (a == "--max-iter") c.p.max_iter = std::stoi(next());
        else if (a == "--sym") c.symmetrize = true;
        else if (a == "--compact") c.compact = true;
        else if (a == "--name") c.graph_name = next();
        else if (a == "--csv") c.csv = next();
        else if (a == "--trace") c.trace = next();
        else if (a == "--check") c.check = true;
        else if (a == "--print-labels") c.print_labels = true;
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
    const std::string ver = version_label(c);
    const char* sched = c.serial ? "serial" : part_name(c.p.part);

    double t0 = omp_get_wtime();
    Graph g = load_graph(c.file, c.symmetrize, c.compact);
    if (g.directed) {
        printf("graph is directed: symmetrizing (CC = weakly connected components)\n");
        g = symmetrized(g);
    }
    eid maxdeg = 0;
    for (vid v = 0; v < g.n; v++) maxdeg = std::max(maxdeg, g.in_deg(v));
    printf("loaded %s in %.2f s (not timed): n = %d, arcs = %lld, max degree %lld\n", c.file.c_str(),
           omp_get_wtime() - t0, g.n, (long long)g.m, (long long)maxdeg);
    printf("config: %s method=%s schedule=%s jump=%d reorder=%d threads=%d max_iter=%d\n", ver.c_str(),
           c.serial ? "jacobi" : c.method.c_str(), sched, (int)c.p.jump, (int)c.reorder, c.threads,
           c.p.max_iter);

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

    std::vector<vid> ref;
    if (c.check) { CCParams rp = c.p; rp.jump = false; cc_serial_jacobi(g, rp, ref); }

    bool need_header = !c.csv.empty() && file_empty(c.csv);
    FILE* csv = c.csv.empty() ? nullptr : fopen(c.csv.c_str(), "a");
    if (need_header && csv)
        fprintf(csv, "kernel,graph,version,method,threads,schedule,reorder,jump,run,iterations,converged,"
                     "last_changes,time_ms,preprocess_ms,total_ms,components,largest,verify_errors,verify_ok,"
                     "same_as_serial,max_iter,n,arcs\n");

    std::vector<double> times;
    std::vector<int> iters;
    std::vector<vid> labels, final_labels(g.n);
    vid ncomp = 0, largest = 0;
    for (int trial = 0; trial < c.trials; trial++) {
        double a = omp_get_wtime();
        CCResult res;
        if (c.serial) res = cc_serial_jacobi(run_g, c.p, labels);
        else if (c.method == "gs") res = cc_gauss_seidel(run_g, c.p, bounds, labels);
        else res = cc_jacobi(run_g, c.p, bounds, labels);
        double kernel_ms = (omp_get_wtime() - a) * 1e3;

        double map_ms = 0;
        if (c.reorder) {   // label = a new id -> translate both vertex and label to original ids
            double b = omp_get_wtime();
            #pragma omp parallel for
            for (vid v = 0; v < g.n; v++) final_labels[new2old[v]] = new2old[labels[v]];
            map_ms = (omp_get_wtime() - b) * 1e3;
        } else {
            final_labels = labels;
        }
        double pre_ms = reorder_ms + map_ms;
        long long bad = cc_verify(g, final_labels, ncomp, largest);
        int same = -1;
        if (c.check) {   // same partition as serial (labels may differ after reordering)
            vid nc2, lg2;
            same = (cc_verify(g, ref, nc2, lg2) == 0 && bad == 0) ? 1 : 0;
        }
        times.push_back(kernel_ms);
        iters.push_back(res.iters);
        printf("trial %d: %4d iterations %s, last changes %lld, kernel %.2f ms, total %.2f ms, "
               "components %d (largest %d), verify %s\n",
               trial, res.iters, res.converged ? "converged" : "NOT CONVERGED (hit cap)", res.last_changes,
               kernel_ms, kernel_ms + pre_ms, ncomp, largest,
               bad == 0 ? "ok" : (std::to_string(bad) + " errors").c_str());
        if (csv)
            fprintf(csv, "cc,%s,%s,%s,%d,%s,%d,%d,%d,%d,%s,%lld,%.4f,%.4f,%.4f,%d,%d,%lld,%d,%d,%d,%d,%lld\n",
                    c.graph_name.c_str(), ver.c_str(), c.serial ? "jacobi" : c.method.c_str(), c.threads, sched,
                    (int)c.reorder, (int)c.p.jump, trial, res.iters, res.converged ? "yes" : "no",
                    res.last_changes, kernel_ms, pre_ms, kernel_ms + pre_ms, ncomp, largest, bad, (int)(bad == 0),
                    same, c.p.max_iter, g.n, (long long)g.m);
        if (trial == 0 && !c.trace.empty()) {
            bool th = file_empty(c.trace);
            FILE* tf = fopen(c.trace.c_str(), "a");
            if (tf) {
                if (th) fprintf(tf, "kernel,graph,version,method,threads,schedule,reorder,jump,iteration,changes\n");
                for (size_t k = 0; k < res.trace.size(); k++)
                    fprintf(tf, "cc,%s,%s,%s,%d,%s,%d,%d,%zu,%lld\n", c.graph_name.c_str(), ver.c_str(),
                            c.serial ? "jacobi" : c.method.c_str(), c.threads, sched, (int)c.reorder,
                            (int)c.p.jump, k + 1, res.trace[k]);
                fclose(tf);
            }
        }
    }
    if (csv) fclose(csv);

    std::vector<double> st = times;
    std::sort(st.begin(), st.end());
    std::vector<int> si = iters;
    std::sort(si.begin(), si.end());
    printf("summary: median kernel %.2f ms | iterations min %d median %d max %d | components %d, largest %d\n",
           st[st.size() / 2], si.front(), si[si.size() / 2], si.back(), ncomp, largest);
    if (c.print_labels)
        for (vid v = 0; v < g.n; v++)
            printf("label %lld %lld\n", (long long)g.original(v), (long long)g.original(final_labels[v]));
    return 0;
}
