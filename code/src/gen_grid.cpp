// gen_grid.cpp - writes an R x C 2-D grid graph as a text edge list (each edge once;
// load it with --sym). Vertex (r, c) has id r*C + c. Diameter = (R-1) + (C-1), so a
// 1000 x 1000 grid needs ~2000 label-propagation sweeps: a high-diameter test graph.
// Usage: ./bin/gen_grid 1000 1000 data/grid1000.el [shuffle]
//   shuffle: give vertices random ids (fixed seed). With natural ids the row-by-row
//   numbering matches the sweep order, which flatters Gauss-Seidel and pointer jumping;
//   real high-diameter graphs (road networks) have no such convenient numbering.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>
#include <string>
#include <vector>
int main(int argc, char** argv) {
    if (argc != 4 && argc != 5) { fprintf(stderr, "usage: gen_grid ROWS COLS out.el [shuffle]\n"); return 1; }
    long R = atol(argv[1]), C = atol(argv[2]);
    bool shuffle = argc == 5 && std::string(argv[4]) == "shuffle";
    std::vector<long> id(R * C);
    std::iota(id.begin(), id.end(), 0L);
    if (shuffle) { std::mt19937_64 rng(12345); std::shuffle(id.begin(), id.end(), rng); }
    FILE* f = fopen(argv[3], "w");
    if (!f) { perror("open"); return 1; }
    fprintf(f, "# %ld x %ld grid, undirected, each edge listed once%s\n", R, C, shuffle ? ", shuffled ids" : "");
    for (long r = 0; r < R; r++)
        for (long c = 0; c < C; c++) {
            long v = r * C + c;
            if (c + 1 < C) fprintf(f, "%ld %ld\n", id[v], id[v + 1]);
            if (r + 1 < R) fprintf(f, "%ld %ld\n", id[v], id[v + C]);
        }
    fclose(f);
    printf("wrote %s: %ld vertices, %ld edges, diameter %ld\n", argv[3], R * C,
           R * (C - 1) + C * (R - 1), (R - 1) + (C - 1));
    return 0;
}
