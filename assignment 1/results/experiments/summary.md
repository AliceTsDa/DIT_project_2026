# Experiments (K = 256, S = 500, seed = 1)

Selection on validation: fastest setting with mAP@10 >= 0.95 x Exact
(else best mAP@10). Test query times: average of 3 runs.

## Chosen parameters (validation)

| method | D | parameters | val mAP@10 | val time (ms) | exact mAP@10 | rule |
|---|---|---|---|---|---|---|
| exact | 1000 | - | 0.7695 | 0.4933 | 0.7695 | fastest >= 0.95 x exact |
| exact | 5000 | - | 0.7532 | 1.8974 | 0.7532 | fastest >= 0.95 x exact |
| exact | 10000 | - | 0.7466 | 2.6986 | 0.7466 | fastest >= 0.95 x exact |
| exact | 25000 | - | 0.7296 | 6.4587 | 0.7296 | fastest >= 0.95 x exact |
| hypercube | 1000 | -kproj 10 -w 0.2 -M 446 -probes 50 | 0.7458 | 0.2321 | 0.7695 | fastest >= 0.95 x exact |
| hypercube | 5000 | -kproj 12 -w 0.3 -M 1023 -probes 500 | 0.7264 | 0.3248 | 0.7532 | fastest >= 0.95 x exact |
| hypercube | 10000 | -kproj 10 -w 0.3 -M 2023 -probes 500 | 0.7178 | 0.6564 | 0.7466 | fastest >= 0.95 x exact |
| hypercube | 25000 | -kproj 8 -w 0.3 -M 5023 -probes 50 | 0.7049 | 1.5623 | 0.7296 | fastest >= 0.95 x exact |
| ivfflat | 1000 | -kclusters 0 -nprobe 2 | 0.7608 | 0.0858 | 0.7695 | fastest >= 0.95 x exact |
| ivfflat | 5000 | -kclusters 144 -nprobe 5 | 0.7450 | 0.3302 | 0.7532 | fastest >= 0.95 x exact |
| ivfflat | 10000 | -kclusters 0 -nprobe 5 | 0.7376 | 0.7999 | 0.7466 | fastest >= 0.95 x exact |
| ivfflat | 25000 | -kclusters 318 -nprobe 10 | 0.6963 | 2.6949 | 0.7296 | fastest >= 0.95 x exact |
| lsh | 1000 | -k 8 -L 15 -w 0.2 | 0.7664 | 0.2360 | 0.7695 | fastest >= 0.95 x exact |
| lsh | 5000 | -k 8 -L 10 -w 0.2 | 0.7302 | 0.5229 | 0.7532 | fastest >= 0.95 x exact |
| lsh | 10000 | -k 4 -L 15 -w 0.1 | 0.7333 | 1.0667 | 0.7466 | fastest >= 0.95 x exact |
| lsh | 25000 | -k 8 -L 10 -w 0.2 | 0.7018 | 2.5913 | 0.7296 | fastest >= 0.95 x exact |

## Test results

| method | D | Recall@5 | Recall@10 | mAP@10 | time (ms) | compared (%) | < 10 results | mAP illum. | mAP viewp. |
|---|---|---|---|---|---|---|---|---|---|
| exact | 1000 | 0.7217 | 0.8174 | 0.7463 | 0.4999 | 100.0 | 0 | 0.7318 | 0.7596 |
| hypercube | 1000 | 0.6348 | 0.7217 | 0.6655 | 0.2101 | 35.2 | 0 | 0.6816 | 0.6508 |
| ivfflat | 1000 | 0.7130 | 0.8000 | 0.7315 | 0.0954 | 27.8 | 0 | 0.7091 | 0.7521 |
| lsh | 1000 | 0.6783 | 0.7565 | 0.7037 | 0.2010 | 43.1 | 1 | 0.7118 | 0.6962 |
| exact | 5000 | 0.7130 | 0.7739 | 0.7191 | 1.5838 | 100.0 | 0 | 0.7269 | 0.7120 |
| hypercube | 5000 | 0.6870 | 0.7565 | 0.6962 | 0.4213 | 19.9 | 0 | 0.6784 | 0.7126 |
| ivfflat | 5000 | 0.6957 | 0.7565 | 0.7053 | 0.3825 | 23.1 | 0 | 0.6975 | 0.7124 |
| lsh | 5000 | 0.6696 | 0.7304 | 0.6920 | 0.5656 | 32.2 | 0 | 0.6966 | 0.6878 |
| exact | 10000 | 0.6957 | 0.7652 | 0.7141 | 3.6008 | 100.0 | 0 | 0.7197 | 0.7091 |
| hypercube | 10000 | 0.6696 | 0.7478 | 0.6903 | 0.6347 | 20.0 | 0 | 0.6784 | 0.7012 |
| ivfflat | 10000 | 0.6870 | 0.7565 | 0.7083 | 1.0016 | 28.8 | 0 | 0.7075 | 0.7091 |
| lsh | 10000 | 0.6870 | 0.7478 | 0.7000 | 1.1375 | 30.8 | 0 | 0.7033 | 0.6970 |
| exact | 25000 | 0.6870 | 0.7391 | 0.7060 | 7.5923 | 100.0 | 0 | 0.7130 | 0.6996 |
| hypercube | 25000 | 0.6609 | 0.7217 | 0.6786 | 1.6492 | 19.6 | 0 | 0.6667 | 0.6895 |
| ivfflat | 25000 | 0.6696 | 0.7217 | 0.6910 | 1.7978 | 18.4 | 0 | 0.7039 | 0.6792 |
| lsh | 25000 | 0.6696 | 0.7043 | 0.6838 | 2.9878 | 31.9 | 0 | 0.6857 | 0.6820 |
