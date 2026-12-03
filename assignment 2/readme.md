Sdi1900193

Αλίκη Τσαμοπούλου Δαμιανή
Alice Tsamopoulou Damiani

Φοιτήτρια με αναπηρία
Μέλος της μονάδας προσβασιμότητας του ΕΚΠΑ

# Geometric verification and re-ranking with SIFT and RANSAC

K23γ – Software Development for Algorithmic Problems, assignment 2 (2026–27).

The program extends the image search of assignment 1. For every query it

1. finds the top C candidate images with one of the five search methods of
   assignment 1 (BoVW vectors, `-exact`, `-lsh`, `-hypercube`, `-ivfflat`,
   `-ivfpq`);
2. matches the SIFT descriptors of the query to those of every candidate
   (brute force, Lowe's ratio test);
3. estimates a homography per candidate with RANSAC (our own normalized DLT
   and SVD, degeneracy checks, refit on the inliers);
4. re-ranks the C candidates by the number of final inliers;
5. evaluates the ranking before and after, and the accuracy of the
   homographies against the HPatches ground truth.

OpenCV is used only to read images and extract SIFT keypoints and
descriptors. Matching, DLT, SVD and RANSAC are our own code
(no `cv::findHomography`, no `cv::BFMatcher`, no Eigen).

## Requirements

- Linux (tested on Linux Mint 21.3, based on Ubuntu 22.04), `g++` with
  C++17 (tested with g++ 11.4), `make`.
- OpenCV 4 with headers, found through `pkg-config opencv4`
  (Ubuntu: `sudo apt install libopencv-dev`).
- The datasets (see below).

## Build

```bash
make                  # optimized program: ./verify
make debug            # debug program: ./verify_debug (-O0 -g)
make test_homography  # tests of our SVD and the normalized DLT
make test_matcher     # test of the descriptor matching
make test_ransac      # tests of RANSAC (synthetic and the 115 validation pairs)
make clean
```

The program is built with `-O2 -ftree-vectorize`: g++ 11 does not vectorize
loops at `-O2`, and this flag makes the descriptor matching about 2.5 times
faster. No CPU-specific flags are used.

## Data

Put the datasets in `datasets/` next to the program (or give other paths
with `-hp` and `-mir`):

```
datasets/hpatches-sequences-release/<sequence>/1.ppm ... 6.ppm, H_1_2 ... H_1_6
datasets/mirflickr/im1.jpg ... im25000.jpg
```

- HPatches: https://huggingface.co/datasets/vbalnt/hpatches/resolve/main/hpatches-sequences-release.zip
- MIRFlickr-25K: https://press.liacs.nl/mirflickr/mirflickr25k.v3b/mirflickr25k.zip

`split.txt` (70 train / 23 validation / 23 test sequences) is included.
File names are built directly from `split.txt` and from `im1.jpg …
im25000.jpg`; no directory is listed.

## Run

```bash
./verify [common flags] <method> [method flags] [verification flags]
```

The example of the assignment:

```bash
./verify -hp datasets/hpatches-sequences-release -mir datasets/mirflickr \
  -split split.txt -vocab 256 -S 500 -D 10000 \
  -set validation -ivfflat -kclusters 16 \
  -nprobe 5 -C 50 -rho 0.8 -tau 3 \
  -T 2000 -p 0.99 -adaptive 1 \
  -seed 1 -o results.txt
```

Every flag except the method is optional (`-kclusters` is required for
`-ivfflat` and `-ivfpq`). Running without arguments prints the usage.
Errors (unknown flag, missing or wrong value, …) print a message and exit
with code 1.

### Common flags (as in assignment 1)

| Flag | Meaning | Default |
|---|---|---|
| `-hp <path>` | HPatches folder | `datasets/hpatches-sequences-release` |
| `-mir <path>` | MIRFlickr-25K folder | `datasets/mirflickr` |
| `-split <file>` | split file | `split.txt` |
| `-vocab <int>` | K, number of visual words | 256 |
| `-S <int>` | max SIFT descriptors per training image for the k-means | 500 |
| `-D <int>` | number of MIRFlickr images (distractors) | 1000 |
| `-set <validation\|test>` | query set | `validation` |
| `-o <file>` | output file (its folder is created if needed) | `output/output.txt` |
| `-seed <int>` | seed of all random choices (also of the vocabulary) | 1 |
| `-cache <dir>` | cache folder (**extra flag**, see Cache) | `cache` |

Default paths are relative to the folder of the program, so `./verify` from
`code/` and `./code/verify` from the folder above both work. Paths given
with flags are relative to the current folder.

### Method flags (as in assignment 1)

| Method | Flags (defaults) |
|---|---|
| `-exact` | – |
| `-lsh` | `-k` (4), `-L` (5), `-w` (0.05), extra `-maxcand` (0 = no limit) |
| `-hypercube` | `-kproj` (10), `-w` (0.05), `-M` (500), `-probes` (10) |
| `-ivfflat` | `-kclusters` (**required**), `-nprobe` (5) |
| `-ivfpq` | `-kclusters` (**required**), `-nprobe` (5), `-M` (16), `-nbits` (8) |

### Verification flags

| Flag | Meaning | Default |
|---|---|---|
| `-C <int>` | candidates to verify (≥ 10) | 50 |
| `-rho <double>` | Lowe's ratio, 0 < ρ < 1 | 0.8 |
| `-tau <double>` | inlier threshold in pixels | 3 |
| `-T <int>` | maximum RANSAC trials Tmax | 2000 |
| `-p <double>` | wanted probability for the adaptive number of trials | 0.99 |
| `-adaptive <0\|1>` | adaptive number of trials | 1 |

**Extra flags for the experiments** (not in the assignment; without them
the program behaves exactly as specified):

| Flag | Meaning | Default |
|---|---|---|
| `-Clist <int,int,...>` | increasing values of C, e.g. `20,50,100`. One run searches and verifies the largest C; every smaller C uses the first C of these candidates. One output file per C: `out.txt` → `out_C20.txt`, `out_C50.txt`, … | not used |
| `-matchcache <0\|1>` | reuse the nearest neighbors of the SIFT matching from `cache/matches/` (see Timing) | 0 |

## Usage examples

All commands are run from `code/` after `make`.

```bash
./verify -exact                                   # validation, D = 1000, C = 50, all defaults
./verify -set test -D 25000 -C 100 -o output/exact.txt -exact
./verify -set validation -D 10000 -C 20 -o output/ivfflat.txt -ivfflat -kclusters 202 -nprobe 10
./verify -set test -D 1000 -tau 5 -o output/lsh.txt -lsh -k 6 -L 5 -w 0.2

# final parameters of the experiments (chosen on validation), test set, all C at once
./verify -set test -D 5000 -tau 5 -Clist 20,50,100 -matchcache 1 \
  -o output/hypercube.txt -hypercube -kproj 8 -w 0.4 -M 2046 -probes 500
```

The experiments use `run_verify.sh` (see Scripts):

```bash
./run_verify.sh all both                               # every method, both sets, all D, C = 20,50,100
./run_verify.sh all test 20,50,100 0.8 5 2000 0.99 1   # the final test runs (τ = 5)
./run_verify.sh exact validation 50 0.7                # one value of rho
DS="1000" ./run_verify.sh ivfflat validation           # only D = 1000
```

Debugging:

```bash
make debug
gdb --args ./verify_debug -D 1000 -C 10 -o output/debug.txt -exact
```

## What the program does

1. Reads the parameters and `split.txt`, builds or loads the vocabulary and
   the BoVW vectors, builds the index of the method (all as in
   assignment 1, nothing of this is timed).
2. For every query (image 1 of every sequence of `-set`):
   1. **Candidates** (timed: candidate time): the top C of the method. A
      method that returns fewer than C images verifies only those; these
      queries are counted.
   2. **Keypoints** of the query and the candidates from the cache (not
      timed).
   3. **Verification** (timed: verification time) for every candidate:
      - *Matching*: for every query descriptor its two nearest descriptors
        in the candidate (squared Euclidean distance on the stored bytes,
        brute force with an early stop that gives the same result). The
        match is kept when d1 < ρ·d2 (compared as d1² < ρ²·d2²). A
        candidate with fewer than 2 descriptors gets no matches.
      - *RANSAC* on the M accepted matches (fewer than 4: not valid):
        - every trial draws 4 different matches; a degenerate sample is
          skipped (it still counts as a trial);
        - H from the 4 matches with the normalized DLT: Hartley
          normalization (centroid at the origin, mean distance √2) in both
          images, the 2×9 rows of A per match, h = right singular vector of
          the smallest singular value (our one-sided Jacobi SVD),
          H = T′⁻¹ Hn T, scaled so that H₃₃ = 1;
        - inliers: reprojection error ‖p′ − π(H p)‖ < τ; the best
          hypothesis has the most inliers, on a tie the smaller median
          error of its inliers;
        - adaptive (`-adaptive 1`): after every new best hypothesis
          T = min(Tmax, ⌈log(1 − p) / log(1 − ŵ⁴)⌉) with ŵ = inliers / M;
          ŵ = 0 keeps Tmax, ŵ = 1 stops;
        - refit: the normalized DLT on all inliers of the best hypothesis,
          then all M matches are checked again, giving the final inliers
          (if the refit fails, the best 4-point H is kept).
      - *Re-ranking*: by the number of final inliers (descending), then the
        smaller median error, then the original order. An image without a
        valid homography has 0 inliers; these images keep their original
        order at the end.
   4. Evaluation of the ranking before (the method's top 10) and after.
3. Writes the output file and prints tables on stdout: before, re-ranked by
   the number of SIFT matches (for comparison, not in the output file) and
   after, overall and for illumination (`i_`) / viewpoint (`v_`).

### Checks and thresholds

| Check | Where | Value |
|---|---|---|
| repeated point | sample, in Q and in I | points closer than 1 px (`RANSAC_MIN_POINT_DISTANCE`) |
| collinear triple | sample, all 4 triples, in Q and in I | sine of the angle < 0.01 (`RANSAC_MIN_SINE`) |
| folded quadruple | sample | a triangle has a different orientation in Q and in I |
| normalization | DLT | mean distance to the centroid > 1e-9 (`MIN_MEAN_DISTANCE`) |
| finite, invertible | every H | all entries finite; \|det H\| ≥ 1e-12·‖H‖³ (`MIN_RELATIVE_DETERMINANT`) |
| orientation | every H | det(H)·H₃₃ > 0 (no mirrored image) |
| almost singular | every H | σmin/σmax ≥ 1e-3 (`MIN_SINGULAR_RATIO`) for S⁻¹HS, S = diag(1000, 1000, 1) (`IMAGE_SCALE`) |
| projection | every projection | \|denominator\| > 1e-12 (`MIN_DENOMINATOR`), else infinite error |
| valid result | final | ≥ 4 final inliers with 4 different points (1 px apart) in Q and in I |
| SVD | Jacobi | tolerance 1e-12, at most 60 sweeps, a column with norm ≤ 1e-14·‖A‖ counts as zero |

All computations are in double precision.

### Evaluation

- Recall@5, Recall@10, AP@10 and their means, before and after, as in
  assignment 1 (denominator 5; missing positions are not relevant).
- Homography accuracy over the 5 relevant pairs (I1, Ij), j = 2…6, of every
  query (115 pairs per set):
  - corner error = mean distance, in pixels of Ij, between the 4 corners
    (0,0), (w,0), (w,h), (0,h) of I1 mapped by the estimate and by the
    ground truth H_1_j of HPatches (used only here);
  - `ValidHomographyRate` = valid estimates / 115,
    `AccurateHomographyRate5px` = valid estimates with corner error < 5 px
    / 115, `MeanCornerErrorPx` = mean over the valid estimates (NA if
    none). A relevant image outside the top C, or without a valid
    homography, is a failure in both rates and has no corner error.
- stdout also shows the split of the verification time (nearest neighbors
  vs ratio test + RANSAC) and the 5 largest corner errors per C.

### Timing

Candidate time and verification time are measured separately with
`std::chrono::steady_clock`, in ms per query. Not timed: reading images,
SIFT extraction, vocabulary, vectors, index, loading keypoints from the
cache.

With `-matchcache 1` the two nearest neighbors (index, d1², d2²) of every
query descriptor are stored per (query, image) pair in
`cache/matches/<query>/`, together with the matching time measured when
they were computed. They do not depend on the method, D, C, ρ, τ or T, so
the experiments compute every pair only once. A run then reports, as its
verification time, the stored matching time plus the ratio test, RANSAC
and sorting measured live. Without the flag (the default) everything is
computed and timed live.

RANSAC of the k-th candidate of query q uses its own random stream, seeded
with (seed, q, k), so the result of a candidate does not depend on how many
candidates were verified before it. That is why `-Clist` gives exactly the
results of separate runs with each C.

### Output file

```
<METHOD NAME>
Query: <sequence_id>
Candidates: <int>
Before-Rank-1: <image_id>
...
Before-Rank-10: <image_id>
After-Rank-1: <image_id>
After-Inliers-1: <int>
After-MedianError-1: <double|NA>
...
After-Rank-10: <image_id>
After-Inliers-10: <int>
After-MedianError-10: <double|NA>
Before-Recall@5: <double>
Before-Recall@10: <double>
Before-AP@10: <double>
After-Recall@5: <double>
After-Recall@10: <double>
After-AP@10: <double>

...
MeanBeforeRecall@5: <double>
MeanBeforeRecall@10: <double>
MeanBeforeMAP@10: <double>
MeanAfterRecall@5: <double>
MeanAfterRecall@10: <double>
MeanAfterMAP@10: <double>
AverageCandidateTimeMs: <double>
AverageVerificationTimeMs: <double>
AverageTotalTimeMs: <double>
ValidHomographyRate: <double>
AccurateHomographyRate5px: <double>
MeanCornerErrorPx: <double|NA>
```

`image_id` is `v_bird/2` for HPatches and `im123.jpg` for MIRFlickr. An
image without a valid homography has `After-Inliers: 0` and
`After-MedianError: NA`. A missing rank (fewer than 10 results) is written
as `-` (0 inliers, NA) and counts as not relevant.

Note on D = 25000: 15 MIRFlickr images have no SIFT descriptor; they are
skipped and the program reports the real number of images (database size
25100 instead of 25115).

## Cache

Everything that does not depend on the parameters being studied is
computed once and saved in the cache folder (`-cache`, default `cache/`),
ignored by git:

```
cache/hpatches/<sequence>_<n>.bin            SIFT keypoints: positions and descriptors
cache/mirflickr/im<n>.bin
cache/vocab/vocab_K<K>_S<S>_seed<seed>.bin   vocabulary
cache/vectors/K<K>_S<S>_seed<seed>/...       image vectors
cache/matches/<query>/<image>.bin            nearest neighbors of the matching (-matchcache 1)
```

A missing or damaged file is computed again. Files are written to a
temporary name and renamed, so a stopped run (or two runs at the same
time) never leaves a half-written file. `-seed` also seeds the vocabulary:
another seed builds a new vocabulary and new vectors (~20 min).

`update_cache` (`make update_cache`) was a one-off program that rewrote
the descriptor cache of assignment 1 in the new format with keypoint
positions; it checks that the descriptors stay identical.

## Scripts

All scripts can be started from any folder (they work in `code/`).

| Script | Purpose |
|---|---|
| `run_verify.sh [method\|all] [set\|both] [C list] [rho] [tau] [T] [p] [adaptive]` | runs `verify` for all D with the parameters of every method chosen in assignment 1, with the match cache; outputs in `results/verify/<method>/` (`<set>_D<D>_<setting>_C<C>.txt`, log, `summary_<set>_<setting>.txt`). Env: `DS` (list of D), `MATCHCACHE` (0 or 1) |
| `check_cache.sh` | is every descriptor cache file there and complete |
| `cache_counts.sh` | number of descriptors of every cached image |
| `vocab_info.sh` | the cached vocabularies |

## Tests

```bash
./test_homography   # SVD on known matrices, null vectors, DLT on v_bird with the ground truth, failure cases
./test_matcher      # fast matcher == simple matcher; agreement with the ground truth
./test_ransac       # synthetic RANSAC checks; the 115 validation pairs; distractors
```

## Files (`src/`)

| File | Contents |
|---|---|
| `Main.cpp` | the steps above |
| `Parameters` | command line flags, defaults, checks |
| `Split` | reads `split.txt` |
| `SiftExtractor` | reads an image in grayscale, extracts SIFT keypoints (OpenCV) |
| `DescriptorSet` | keypoint positions and descriptors of one image (1 byte per value), binary save / load |
| `DescriptorCache` | keypoints from the cache, or extracted and cached |
| `KMeans`, `Vocabulary`, `BowEncoder`, `VectorCache`, `VectorUtils` | BoVW vectors (assignment 1) |
| `ImageDatabase` | queries, database, image ids and paths, relevance, query image sizes |
| `SearchMethod`, `ExactSearch`, `LshSearch`, `LshTable`, `HashFunction`, `HypercubeSearch`, `BitFlipper`, `IvfFlatSearch`, `IvfPqSearch`, `ProductQuantizer` | the search methods (assignment 1) |
| `Match.h` | one match: indices and coordinates in Q and I |
| `NearestNeighbors.h` | the two nearest descriptors of every query descriptor |
| `FeatureMatcher` | nearest neighbors (brute force, early stop) and Lowe's ratio test |
| `MatchCache` | cache of the nearest neighbors per (query, image) pair |
| `MatrixUtils` | one-sided Jacobi SVD, 3×3 product, determinant, inverse |
| `Homography` | normalization, DLT, usability checks, projection, reprojection and corner error |
| `Ransac`, `RansacResult.h` | RANSAC with degeneracy checks, adaptive trials and refit |
| `GeometricVerifier`, `VerifiedCandidate.h` | matching + RANSAC for every candidate, the rankings by inliers and by matches |
| `GroundTruth` | reads the HPatches homographies H_1_j |
| `Evaluator`, `QueryResult.h`, `MetricsSummary.h` | Recall@5, Recall@10, AP@10 and their means |
| `HomographyEvaluator` | corner error, valid and accurate rates |
| `ResultWriter` | writes the output file |
| `FileUtils` | folders, safe writing of cache files |
| `UpdateCache.cpp` | the one-off `update_cache` program |
| `TestHomography.cpp`, `TestMatcher.cpp`, `TestRansac.cpp` | the test programs |

Other: `Makefile`, `split.txt`, `results/verify/` (outputs of the
experiments), `output/` (runs without `-o`, not in git), `report.tex`
(the experimental study for the IEEE Conference Template, compiled with
pdfLaTeX on Overleaf) and `report.md` (the same text in Markdown).

The parameters of the search methods in `run_verify.sh` are the ones
chosen in assignment 1 (`assignment1/code/results/experiments/chosen.csv`).
