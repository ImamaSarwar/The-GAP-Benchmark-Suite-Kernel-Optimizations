# Connected Components timing (median of trials)

time_ms = kernel only; total_ms adds reordering + mapping labels back. Speedup is not defined where serial V0 hit the cap.

| graph | version | method | jump | schedule | reorder | threads | time_ms | total_ms | iterations | converged | speedup_vs_V0 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| grid1000 | V0 | jacobi | 0 | serial | 0 | 1 | 13975.33 | 13975.33 | 1000.0 | no | V0 hit cap |
| grid1000 | V1 | jacobi | 0 | dynamic | 0 | 1 | 14680.21 | 14680.21 | 1000.0 | no | V0 hit cap |
| grid1000 | V1 | jacobi | 0 | dynamic | 0 | 2 | 8056.85 | 8056.85 | 1000.0 | no | V0 hit cap |
| grid1000 | V1 | jacobi | 0 | dynamic | 0 | 4 | 6099.11 | 6099.11 | 1000.0 | no | V0 hit cap |
| grid1000 | V1 | jacobi | 0 | static | 0 | 1 | 13883.18 | 13883.18 | 1000.0 | no | V0 hit cap |
| grid1000 | V1 | jacobi | 0 | static | 0 | 2 | 7734.37 | 7734.37 | 1000.0 | no | V0 hit cap |
| grid1000 | V1 | jacobi | 0 | static | 0 | 4 | 11048.36 | 11048.36 | 1000.0 | no | V0 hit cap |
| grid1000 | V2 | gs | 0 | dynamic | 0 | 1 | 53.54 | 53.54 | 2.0 | yes | V0 hit cap |
| grid1000 | V2 | gs | 0 | dynamic | 0 | 2 | 113.08 | 113.08 | 6.0 | yes | V0 hit cap |
| grid1000 | V2 | gs | 0 | dynamic | 0 | 4 | 197.34 | 197.34 | 25.0 | yes | V0 hit cap |
| grid1000 | V2 | gs | 0 | static | 0 | 1 | 41.77 | 41.77 | 2.0 | yes | V0 hit cap |
| grid1000 | V2 | gs | 0 | static | 0 | 2 | 43.44 | 43.44 | 3.0 | yes | V0 hit cap |
| grid1000 | V2 | gs | 0 | static | 0 | 4 | 78.46 | 78.46 | 5.0 | yes | V0 hit cap |
| grid1000 | V3 | jacobi | 1 | dynamic | 0 | 1 | 46.57 | 46.57 | 2.0 | yes | V0 hit cap |
| grid1000 | V3 | jacobi | 1 | dynamic | 0 | 2 | 37.36 | 37.36 | 3.0 | yes | V0 hit cap |
| grid1000 | V3 | jacobi | 1 | dynamic | 0 | 4 | 45.82 | 45.82 | 4.0 | yes | V0 hit cap |
| grid1000 | V3 | jacobi | 1 | static | 0 | 1 | 39.37 | 39.37 | 2.0 | yes | V0 hit cap |
| grid1000 | V3 | jacobi | 1 | static | 0 | 2 | 34.6 | 34.6 | 3.0 | yes | V0 hit cap |
| grid1000 | V3 | jacobi | 1 | static | 0 | 4 | 47.01 | 47.01 | 4.0 | yes | V0 hit cap |
| grid1000 | V4 | gs | 1 | dynamic | 0 | 1 | 55.16 | 55.16 | 2.0 | yes | V0 hit cap |
| grid1000 | V4 | gs | 1 | dynamic | 0 | 2 | 50.37 | 50.37 | 3.0 | yes | V0 hit cap |
| grid1000 | V4 | gs | 1 | dynamic | 0 | 4 | 48.64 | 48.64 | 4.0 | yes | V0 hit cap |
| grid1000 | V4 | gs | 1 | static | 0 | 1 | 52.68 | 52.68 | 2.0 | yes | V0 hit cap |
| grid1000 | V4 | gs | 1 | static | 0 | 2 | 34.82 | 34.82 | 2.0 | yes | V0 hit cap |
| grid1000 | V4 | gs | 1 | static | 0 | 4 | 47.13 | 47.13 | 3.0 | yes | V0 hit cap |
| gridshuf1000 | V0 | jacobi | 0 | serial | 0 | 1 | 44562.34 | 44562.34 | 1000.0 | no | V0 hit cap |
| gridshuf1000 | V1 | jacobi | 0 | dynamic | 0 | 1 | 44243.5 | 44243.5 | 1000.0 | no | V0 hit cap |
| gridshuf1000 | V1 | jacobi | 0 | dynamic | 0 | 2 | 25538.47 | 25538.47 | 1000.0 | no | V0 hit cap |
| gridshuf1000 | V1 | jacobi | 0 | dynamic | 0 | 4 | 13252.69 | 13252.69 | 1000.0 | no | V0 hit cap |
| gridshuf1000 | V1 | jacobi | 0 | static | 0 | 1 | 44856.12 | 44856.12 | 1000.0 | no | V0 hit cap |
| gridshuf1000 | V1 | jacobi | 0 | static | 0 | 2 | 24299.13 | 24299.13 | 1000.0 | no | V0 hit cap |
| gridshuf1000 | V1 | jacobi | 0 | static | 0 | 4 | 14715.94 | 14715.94 | 1000.0 | no | V0 hit cap |
| gridshuf1000 | V2 | gs | 0 | dynamic | 0 | 1 | 27628.43 | 27628.43 | 471.0 | yes | V0 hit cap |
| gridshuf1000 | V2 | gs | 0 | dynamic | 0 | 2 | 14251.38 | 14251.38 | 471.0 | yes | V0 hit cap |
| gridshuf1000 | V2 | gs | 0 | dynamic | 0 | 4 | 7639.35 | 7639.35 | 472.0 | yes | V0 hit cap |
| gridshuf1000 | V2 | gs | 0 | static | 0 | 1 | 27166.44 | 27166.44 | 471.0 | yes | V0 hit cap |
| gridshuf1000 | V2 | gs | 0 | static | 0 | 2 | 13582.36 | 13582.36 | 467.0 | yes | V0 hit cap |
| gridshuf1000 | V2 | gs | 0 | static | 0 | 4 | 9649.54 | 9649.54 | 468.0 | yes | V0 hit cap |
| gridshuf1000 | V3 | jacobi | 1 | dynamic | 0 | 1 | 33781.46 | 33781.46 | 711.0 | yes | V0 hit cap |
| gridshuf1000 | V3 | jacobi | 1 | dynamic | 0 | 2 | 16912.62 | 16912.62 | 711.0 | yes | V0 hit cap |
| gridshuf1000 | V3 | jacobi | 1 | dynamic | 0 | 4 | 10253.78 | 10253.78 | 711.0 | yes | V0 hit cap |
| gridshuf1000 | V3 | jacobi | 1 | static | 0 | 1 | 32327.01 | 32327.01 | 711.0 | yes | V0 hit cap |
| gridshuf1000 | V3 | jacobi | 1 | static | 0 | 2 | 16777.33 | 16777.33 | 711.0 | yes | V0 hit cap |
| gridshuf1000 | V3 | jacobi | 1 | static | 0 | 4 | 10874.39 | 10874.39 | 711.0 | yes | V0 hit cap |
| gridshuf1000 | V4 | gs | 1 | dynamic | 0 | 1 | 11060.42 | 11060.42 | 184.0 | yes | V0 hit cap |
| gridshuf1000 | V4 | gs | 1 | dynamic | 0 | 2 | 6406.14 | 6406.14 | 182.0 | yes | V0 hit cap |
| gridshuf1000 | V4 | gs | 1 | dynamic | 0 | 4 | 3167.64 | 3167.64 | 184.0 | yes | V0 hit cap |
| gridshuf1000 | V4 | gs | 1 | static | 0 | 1 | 11522.75 | 11522.75 | 184.0 | yes | V0 hit cap |
| gridshuf1000 | V4 | gs | 1 | static | 0 | 2 | 6249.44 | 6249.44 | 188.0 | yes | V0 hit cap |
| gridshuf1000 | V4 | gs | 1 | static | 0 | 4 | 4098.23 | 4098.23 | 207.0 | yes | V0 hit cap |
| kron18 | V0 | jacobi | 0 | serial | 0 | 1 | 374.63 | 374.63 | 7.0 | yes | 1.0 |
| kron18 | V1 | jacobi | 0 | dynamic | 0 | 1 | 491.31 | 491.31 | 7.0 | yes | 0.76 |
| kron18 | V1 | jacobi | 0 | dynamic | 0 | 2 | 161.55 | 161.55 | 7.0 | yes | 2.32 |
| kron18 | V1 | jacobi | 0 | dynamic | 0 | 4 | 116.47 | 116.47 | 7.0 | yes | 3.22 |
| kron18 | V1 | jacobi | 0 | dynamic | 1 | 1 | 268.12 | 2283.19 | 6.0 | yes | 1.4 |
| kron18 | V1 | jacobi | 0 | dynamic | 1 | 2 | 108.73 | 700.46 | 6.0 | yes | 3.45 |
| kron18 | V1 | jacobi | 0 | dynamic | 1 | 4 | 66.01 | 549.72 | 6.0 | yes | 5.68 |
| kron18 | V1 | jacobi | 0 | edge | 0 | 1 | 554.87 | 554.87 | 7.0 | yes | 0.68 |
| kron18 | V1 | jacobi | 0 | edge | 0 | 2 | 157.72 | 157.72 | 7.0 | yes | 2.38 |
| kron18 | V1 | jacobi | 0 | edge | 0 | 4 | 144.34 | 144.34 | 7.0 | yes | 2.6 |
| kron18 | V1 | jacobi | 0 | edge | 1 | 1 | 180.31 | 2736.38 | 6.0 | yes | 2.08 |
| kron18 | V1 | jacobi | 0 | edge | 1 | 2 | 102.97 | 650.37 | 6.0 | yes | 3.64 |
| kron18 | V1 | jacobi | 0 | edge | 1 | 4 | 64.02 | 519.6 | 6.0 | yes | 5.85 |
| kron18 | V1 | jacobi | 0 | static | 0 | 1 | 373.55 | 373.55 | 7.0 | yes | 1.0 |
| kron18 | V1 | jacobi | 0 | static | 0 | 2 | 168.39 | 168.39 | 7.0 | yes | 2.22 |
| kron18 | V1 | jacobi | 0 | static | 0 | 4 | 112.37 | 112.37 | 7.0 | yes | 3.33 |
| kron18 | V1 | jacobi | 0 | static | 1 | 1 | 377.83 | 1411.12 | 6.0 | yes | 0.99 |
| kron18 | V1 | jacobi | 0 | static | 1 | 2 | 172.77 | 706.72 | 6.0 | yes | 2.17 |
| kron18 | V1 | jacobi | 0 | static | 1 | 4 | 193.05 | 672.49 | 6.0 | yes | 1.94 |
| kron18 | V2 | gs | 0 | dynamic | 0 | 1 | 225.25 | 225.25 | 4.0 | yes | 1.66 |
| kron18 | V2 | gs | 0 | dynamic | 0 | 2 | 117.96 | 117.96 | 4.0 | yes | 3.18 |
| kron18 | V2 | gs | 0 | dynamic | 0 | 4 | 90.3 | 90.3 | 4.0 | yes | 4.15 |
| kron18 | V2 | gs | 0 | dynamic | 1 | 1 | 77.77 | 811.55 | 2.0 | yes | 4.82 |
| kron18 | V2 | gs | 0 | dynamic | 1 | 2 | 35.5 | 554.58 | 2.0 | yes | 10.55 |
| kron18 | V2 | gs | 0 | dynamic | 1 | 4 | 41.9 | 663.73 | 3.0 | yes | 8.94 |
| kron18 | V2 | gs | 0 | edge | 0 | 1 | 236.96 | 236.96 | 4.0 | yes | 1.58 |
| kron18 | V2 | gs | 0 | edge | 0 | 2 | 106.74 | 106.74 | 4.0 | yes | 3.51 |
| kron18 | V2 | gs | 0 | edge | 0 | 4 | 102.78 | 102.78 | 4.0 | yes | 3.65 |
| kron18 | V2 | gs | 0 | edge | 1 | 1 | 73.32 | 974.94 | 2.0 | yes | 5.11 |
| kron18 | V2 | gs | 0 | edge | 1 | 2 | 51.62 | 569.68 | 3.0 | yes | 7.26 |
| kron18 | V2 | gs | 0 | edge | 1 | 4 | 49.11 | 454.58 | 3.0 | yes | 7.63 |
| kron18 | V2 | gs | 0 | static | 0 | 1 | 186.88 | 186.88 | 4.0 | yes | 2.0 |
| kron18 | V2 | gs | 0 | static | 0 | 2 | 122.97 | 122.97 | 4.0 | yes | 3.05 |
| kron18 | V2 | gs | 0 | static | 0 | 4 | 94.13 | 94.13 | 4.0 | yes | 3.98 |
| kron18 | V2 | gs | 0 | static | 1 | 1 | 69.38 | 1021.76 | 2.0 | yes | 5.4 |
| kron18 | V2 | gs | 0 | static | 1 | 2 | 84.59 | 516.69 | 3.0 | yes | 4.43 |
| kron18 | V2 | gs | 0 | static | 1 | 4 | 180.62 | 652.49 | 4.0 | yes | 2.07 |
| kron18 | V3 | jacobi | 1 | dynamic | 0 | 1 | 140.8 | 140.8 | 4.0 | yes | 2.66 |
| kron18 | V3 | jacobi | 1 | dynamic | 0 | 2 | 86.9 | 86.9 | 4.0 | yes | 4.31 |
| kron18 | V3 | jacobi | 1 | dynamic | 0 | 4 | 69.65 | 69.65 | 4.0 | yes | 5.38 |
| kron18 | V3 | jacobi | 1 | dynamic | 1 | 1 | 71.94 | 970.53 | 2.0 | yes | 5.21 |
| kron18 | V3 | jacobi | 1 | dynamic | 1 | 2 | 52.35 | 540.45 | 3.0 | yes | 7.16 |
| kron18 | V3 | jacobi | 1 | dynamic | 1 | 4 | 45.99 | 557.49 | 3.0 | yes | 8.15 |
| kron18 | V3 | jacobi | 1 | edge | 0 | 1 | 264.84 | 264.84 | 4.0 | yes | 1.41 |
| kron18 | V3 | jacobi | 1 | edge | 0 | 2 | 99.99 | 99.99 | 4.0 | yes | 3.75 |
| kron18 | V3 | jacobi | 1 | edge | 0 | 4 | 78.96 | 78.96 | 4.0 | yes | 4.74 |
| kron18 | V3 | jacobi | 1 | edge | 1 | 1 | 31.26 | 1020.44 | 2.0 | yes | 11.98 |
| kron18 | V3 | jacobi | 1 | edge | 1 | 2 | 52.98 | 626.17 | 3.0 | yes | 7.07 |
| kron18 | V3 | jacobi | 1 | edge | 1 | 4 | 37.45 | 479.98 | 3.0 | yes | 10.0 |
| kron18 | V3 | jacobi | 1 | static | 0 | 1 | 224.93 | 224.93 | 4.0 | yes | 1.67 |
| kron18 | V3 | jacobi | 1 | static | 0 | 2 | 78.51 | 78.51 | 4.0 | yes | 4.77 |
| kron18 | V3 | jacobi | 1 | static | 0 | 4 | 63.23 | 63.23 | 4.0 | yes | 5.93 |
| kron18 | V3 | jacobi | 1 | static | 1 | 1 | 63.51 | 1110.13 | 2.0 | yes | 5.9 |
| kron18 | V3 | jacobi | 1 | static | 1 | 2 | 83.96 | 503.21 | 3.0 | yes | 4.46 |
| kron18 | V3 | jacobi | 1 | static | 1 | 4 | 109.04 | 620.69 | 3.0 | yes | 3.44 |
| kron18 | V4 | gs | 1 | dynamic | 0 | 1 | 230.5 | 230.5 | 4.0 | yes | 1.63 |
| kron18 | V4 | gs | 1 | dynamic | 0 | 2 | 116.25 | 116.25 | 4.0 | yes | 3.22 |
| kron18 | V4 | gs | 1 | dynamic | 0 | 4 | 64.44 | 64.44 | 4.0 | yes | 5.81 |
| kron18 | V4 | gs | 1 | dynamic | 1 | 1 | 68.27 | 1023.03 | 2.0 | yes | 5.49 |
| kron18 | V4 | gs | 1 | dynamic | 1 | 2 | 49.91 | 577.72 | 2.0 | yes | 7.51 |
| kron18 | V4 | gs | 1 | dynamic | 1 | 4 | 24.33 | 469.62 | 2.0 | yes | 15.4 |
| kron18 | V4 | gs | 1 | edge | 0 | 1 | 211.45 | 211.45 | 4.0 | yes | 1.77 |
| kron18 | V4 | gs | 1 | edge | 0 | 2 | 180.13 | 180.13 | 4.0 | yes | 2.08 |
| kron18 | V4 | gs | 1 | edge | 0 | 4 | 96.34 | 96.34 | 4.0 | yes | 3.89 |
| kron18 | V4 | gs | 1 | edge | 1 | 1 | 80.17 | 1074.03 | 2.0 | yes | 4.67 |
| kron18 | V4 | gs | 1 | edge | 1 | 2 | 53.43 | 601.14 | 2.0 | yes | 7.01 |
| kron18 | V4 | gs | 1 | edge | 1 | 4 | 31.47 | 468.24 | 2.0 | yes | 11.91 |
| kron18 | V4 | gs | 1 | static | 0 | 1 | 217.17 | 217.17 | 4.0 | yes | 1.73 |
| kron18 | V4 | gs | 1 | static | 0 | 2 | 122.08 | 122.08 | 4.0 | yes | 3.07 |
| kron18 | V4 | gs | 1 | static | 0 | 4 | 66.05 | 66.05 | 4.0 | yes | 5.67 |
| kron18 | V4 | gs | 1 | static | 1 | 1 | 94.73 | 1044.51 | 2.0 | yes | 3.95 |
| kron18 | V4 | gs | 1 | static | 1 | 2 | 90.72 | 562.01 | 2.0 | yes | 4.13 |
| kron18 | V4 | gs | 1 | static | 1 | 4 | 131.36 | 559.63 | 3.0 | yes | 2.85 |
| urand18 | V0 | jacobi | 0 | serial | 0 | 1 | 265.54 | 265.54 | 6.0 | yes | 1.0 |
| urand18 | V1 | jacobi | 0 | dynamic | 0 | 1 | 288.59 | 288.59 | 6.0 | yes | 0.92 |
| urand18 | V1 | jacobi | 0 | dynamic | 0 | 2 | 156.73 | 156.73 | 6.0 | yes | 1.69 |
| urand18 | V1 | jacobi | 0 | dynamic | 0 | 4 | 91.94 | 91.94 | 6.0 | yes | 2.89 |
| urand18 | V1 | jacobi | 0 | dynamic | 1 | 1 | 253.05 | 1081.35 | 6.0 | yes | 1.05 |
| urand18 | V1 | jacobi | 0 | dynamic | 1 | 2 | 133.86 | 639.05 | 6.0 | yes | 1.98 |
| urand18 | V1 | jacobi | 0 | dynamic | 1 | 4 | 83.8 | 468.44 | 6.0 | yes | 3.17 |
| urand18 | V1 | jacobi | 0 | edge | 0 | 1 | 293.04 | 293.04 | 6.0 | yes | 0.91 |
| urand18 | V1 | jacobi | 0 | edge | 0 | 2 | 156.41 | 156.41 | 6.0 | yes | 1.7 |
| urand18 | V1 | jacobi | 0 | edge | 0 | 4 | 108.22 | 108.22 | 6.0 | yes | 2.45 |
| urand18 | V1 | jacobi | 0 | edge | 1 | 1 | 267.36 | 1032.1 | 6.0 | yes | 0.99 |
| urand18 | V1 | jacobi | 0 | edge | 1 | 2 | 143.59 | 644.4 | 6.0 | yes | 1.85 |
| urand18 | V1 | jacobi | 0 | edge | 1 | 4 | 89.67 | 409.13 | 6.0 | yes | 2.96 |
| urand18 | V1 | jacobi | 0 | static | 0 | 1 | 281.99 | 281.99 | 6.0 | yes | 0.94 |
| urand18 | V1 | jacobi | 0 | static | 0 | 2 | 160.26 | 160.26 | 6.0 | yes | 1.66 |
| urand18 | V1 | jacobi | 0 | static | 0 | 4 | 114.2 | 114.2 | 6.0 | yes | 2.33 |
| urand18 | V1 | jacobi | 0 | static | 1 | 1 | 205.94 | 1010.7 | 6.0 | yes | 1.29 |
| urand18 | V1 | jacobi | 0 | static | 1 | 2 | 149.21 | 661.44 | 6.0 | yes | 1.78 |
| urand18 | V1 | jacobi | 0 | static | 1 | 4 | 105.53 | 581.6 | 6.0 | yes | 2.52 |
| urand18 | V2 | gs | 0 | dynamic | 0 | 1 | 205.03 | 205.03 | 3.0 | yes | 1.3 |
| urand18 | V2 | gs | 0 | dynamic | 0 | 2 | 103.72 | 103.72 | 3.0 | yes | 2.56 |
| urand18 | V2 | gs | 0 | dynamic | 0 | 4 | 54.74 | 54.74 | 3.0 | yes | 4.85 |
| urand18 | V2 | gs | 0 | dynamic | 1 | 1 | 213.1 | 1152.02 | 3.0 | yes | 1.25 |
| urand18 | V2 | gs | 0 | dynamic | 1 | 2 | 92.29 | 600.04 | 3.0 | yes | 2.88 |
| urand18 | V2 | gs | 0 | dynamic | 1 | 4 | 60.53 | 343.04 | 3.0 | yes | 4.39 |
| urand18 | V2 | gs | 0 | edge | 0 | 1 | 192.16 | 192.16 | 3.0 | yes | 1.38 |
| urand18 | V2 | gs | 0 | edge | 0 | 2 | 106.35 | 106.35 | 3.0 | yes | 2.5 |
| urand18 | V2 | gs | 0 | edge | 0 | 4 | 79.31 | 79.31 | 3.0 | yes | 3.35 |
| urand18 | V2 | gs | 0 | edge | 1 | 1 | 191.76 | 1052.49 | 3.0 | yes | 1.38 |
| urand18 | V2 | gs | 0 | edge | 1 | 2 | 87.25 | 562.27 | 3.0 | yes | 3.04 |
| urand18 | V2 | gs | 0 | edge | 1 | 4 | 64.24 | 404.57 | 3.0 | yes | 4.13 |
| urand18 | V2 | gs | 0 | static | 0 | 1 | 198.28 | 198.28 | 3.0 | yes | 1.34 |
| urand18 | V2 | gs | 0 | static | 0 | 2 | 91.57 | 91.57 | 3.0 | yes | 2.9 |
| urand18 | V2 | gs | 0 | static | 0 | 4 | 69.02 | 69.02 | 3.0 | yes | 3.85 |
| urand18 | V2 | gs | 0 | static | 1 | 1 | 176.68 | 1035.53 | 3.0 | yes | 1.5 |
| urand18 | V2 | gs | 0 | static | 1 | 2 | 102.36 | 510.08 | 3.0 | yes | 2.59 |
| urand18 | V2 | gs | 0 | static | 1 | 4 | 57.32 | 439.87 | 3.0 | yes | 4.63 |
| urand18 | V3 | jacobi | 1 | dynamic | 0 | 1 | 270.17 | 270.17 | 5.0 | yes | 0.98 |
| urand18 | V3 | jacobi | 1 | dynamic | 0 | 2 | 133.4 | 133.4 | 5.0 | yes | 1.99 |
| urand18 | V3 | jacobi | 1 | dynamic | 0 | 4 | 74.72 | 74.72 | 5.0 | yes | 3.55 |
| urand18 | V3 | jacobi | 1 | dynamic | 1 | 1 | 196.23 | 1083.68 | 4.0 | yes | 1.35 |
| urand18 | V3 | jacobi | 1 | dynamic | 1 | 2 | 95.7 | 570.18 | 4.0 | yes | 2.77 |
| urand18 | V3 | jacobi | 1 | dynamic | 1 | 4 | 63.88 | 437.01 | 4.0 | yes | 4.16 |
| urand18 | V3 | jacobi | 1 | edge | 0 | 1 | 270.08 | 270.08 | 5.0 | yes | 0.98 |
| urand18 | V3 | jacobi | 1 | edge | 0 | 2 | 143.56 | 143.56 | 5.0 | yes | 1.85 |
| urand18 | V3 | jacobi | 1 | edge | 0 | 4 | 101.39 | 101.39 | 5.0 | yes | 2.62 |
| urand18 | V3 | jacobi | 1 | edge | 1 | 1 | 207.51 | 1106.34 | 4.0 | yes | 1.28 |
| urand18 | V3 | jacobi | 1 | edge | 1 | 2 | 100.12 | 588.83 | 4.0 | yes | 2.65 |
| urand18 | V3 | jacobi | 1 | edge | 1 | 4 | 59.36 | 384.64 | 4.0 | yes | 4.47 |
| urand18 | V3 | jacobi | 1 | static | 0 | 1 | 256.95 | 256.95 | 5.0 | yes | 1.03 |
| urand18 | V3 | jacobi | 1 | static | 0 | 2 | 109.15 | 109.15 | 5.0 | yes | 2.43 |
| urand18 | V3 | jacobi | 1 | static | 0 | 4 | 88.92 | 88.92 | 5.0 | yes | 2.99 |
| urand18 | V3 | jacobi | 1 | static | 1 | 1 | 236.23 | 1134.23 | 4.0 | yes | 1.12 |
| urand18 | V3 | jacobi | 1 | static | 1 | 2 | 106.5 | 527.04 | 4.0 | yes | 2.49 |
| urand18 | V3 | jacobi | 1 | static | 1 | 4 | 60.29 | 387.09 | 4.0 | yes | 4.4 |
| urand18 | V4 | gs | 1 | dynamic | 0 | 1 | 178.25 | 178.25 | 3.0 | yes | 1.49 |
| urand18 | V4 | gs | 1 | dynamic | 0 | 2 | 101.17 | 101.17 | 3.0 | yes | 2.62 |
| urand18 | V4 | gs | 1 | dynamic | 0 | 4 | 77.01 | 77.01 | 3.0 | yes | 3.45 |
| urand18 | V4 | gs | 1 | dynamic | 1 | 1 | 168.71 | 1007.44 | 3.0 | yes | 1.57 |
| urand18 | V4 | gs | 1 | dynamic | 1 | 2 | 88.09 | 590.0 | 3.0 | yes | 3.01 |
| urand18 | V4 | gs | 1 | dynamic | 1 | 4 | 55.93 | 436.48 | 3.0 | yes | 4.75 |
| urand18 | V4 | gs | 1 | edge | 0 | 1 | 189.13 | 189.13 | 3.0 | yes | 1.4 |
| urand18 | V4 | gs | 1 | edge | 0 | 2 | 102.99 | 102.99 | 3.0 | yes | 2.58 |
| urand18 | V4 | gs | 1 | edge | 0 | 4 | 84.49 | 84.49 | 3.0 | yes | 3.14 |
| urand18 | V4 | gs | 1 | edge | 1 | 1 | 167.79 | 1030.83 | 3.0 | yes | 1.58 |
| urand18 | V4 | gs | 1 | edge | 1 | 2 | 91.72 | 572.97 | 3.0 | yes | 2.9 |
| urand18 | V4 | gs | 1 | edge | 1 | 4 | 77.4 | 553.76 | 3.0 | yes | 3.43 |
| urand18 | V4 | gs | 1 | static | 0 | 1 | 185.06 | 185.06 | 3.0 | yes | 1.43 |
| urand18 | V4 | gs | 1 | static | 0 | 2 | 103.41 | 103.41 | 3.0 | yes | 2.57 |
| urand18 | V4 | gs | 1 | static | 0 | 4 | 82.53 | 82.53 | 3.0 | yes | 3.22 |
| urand18 | V4 | gs | 1 | static | 1 | 1 | 153.5 | 847.46 | 3.0 | yes | 1.73 |
| urand18 | V4 | gs | 1 | static | 1 | 2 | 94.96 | 562.19 | 3.0 | yes | 2.8 |
| urand18 | V4 | gs | 1 | static | 1 | 4 | 73.99 | 385.87 | 3.0 | yes | 3.59 |
