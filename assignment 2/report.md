# Geometric Verification and Re-ranking with SIFT and RANSAC — Experimental Study

K23γ: Software Development for Algorithmic Problems, programming assignment 2,
winter semester 2026–27.

## 1. Summary

The top C candidates of the five search methods of assignment 1 (BoVW vectors,
K = 256) are verified geometrically: SIFT descriptors are matched with Lowe's
ratio test, a homography is estimated with our own RANSAC / normalized DLT /
SVD, and the C candidates are re-ranked by the number of final inliers.
Parameters were chosen on the validation set (ρ = 0.8, **τ = 5**, Tmax = 2000,
p = 0.99, adaptive on) and the final evaluation was done on the test set
(23 queries, 115 relevant pairs) for D ∈ {1000, 5000, 10000, 25000} and
C ∈ {20, 50, 100}.

Main results (test set, C = 100):

| method | D | mAP@10 before → after | valid H | < 5 px | verification |
|---|---|---|---|---|---|
| Exact | 1000 | 0.721 → **0.915** | 0.948 | 0.826 | 53.0 s |
| Hypercube | 1000 | 0.674 → 0.913 | 0.913 | 0.835 | 52.2 s |
| IVFPQ | 1000 | 0.670 → 0.871 | 0.904 | 0.791 | 49.5 s |
| IVFFlat | 1000 | 0.696 → 0.864 | 0.896 | 0.791 | 50.6 s |
| LSH | 1000 | 0.671 → 0.835 | 0.835 | 0.757 | 50.6 s |
| Exact | 25000 | 0.684 → 0.793 | 0.817 | 0.765 | 38.8 s |
| Hypercube | 25000 | 0.645 → 0.809 | 0.809 | 0.765 | 40.2 s |
| IVFFlat | 25000 | 0.684 → 0.802 | 0.826 | 0.774 | 38.2 s |
| IVFPQ | 25000 | 0.663 → 0.783 | 0.791 | 0.757 | 33.7 s |
| LSH | 25000 | 0.661 → 0.783 | 0.783 | 0.748 | 39.4 s |

- Re-ranking improves mAP@10 for **every** method, D and C (up to +0.24).
  It cannot recover relevant images outside the top C, so a larger C helps:
  for Exact at D = 1000, mAP@10 after is 0.852 / 0.908 / 0.915 for
  C = 20 / 50 / 100.
- The cost is the verification, not the search: the candidates take 0.1–8 ms
  per query, the verification 12–53 s, of which **≈ 99 %** is SIFT matching
  and only ≈ 1 % RANSAC. Verification time grows linearly with C.
- After verification the differences between the search methods become
  small: they only differ in which relevant images reach the top C.
- About 75–84 % of the 115 relevant pairs get a homography with corner
  error < 5 px. The mean corner error required by the assignment is not a
  robust number: a few wrong but valid homographies (v_there, up to 35 494 px)
  dominate it (Section 6).

## 2. Method

**Matching.** For every descriptor of the query Q we find its two nearest
descriptors in the candidate I by brute force (squared Euclidean distance on
the stored bytes 0–255, in integers). The match is kept when d1 < ρ·d2,
compared as d1² < ρ²·d2². The inner loop works in blocks of 16 values and
stops as soon as the partial sum reaches the current second-best distance;
this gives exactly the same matches (checked against a simple version and
against OpenCV's BFMatcher on 4 pairs) while about 65 % of the distance
computations stop early.

**Homography.** Normalized DLT: in each image the points are moved to their
centroid and scaled to mean distance √2 (matrices T, T′); every match gives 2
rows of A (2m × 9); h is the right singular vector of the smallest singular
value of A, from our own one-sided Jacobi SVD (A itself, not AᵀA, so the
condition number is not squared); H = T′⁻¹HₙT, scaled so H₃₃ = 1. On the
ground-truth pair v_bird 1→2 the DLT recovers the corners within 10⁻⁶ px
from 4 or 50 exact points, and 10 000 random 4-point fits all succeed.

**RANSAC.** Each trial draws 4 different matches. Mandatory checks on the
sample, in Q and in I: repeated points (< 1 px), collinear triples (sine of
the angle < 0.01) and folded quadruples (a triangle changes orientation).
Every H must be finite, numerically invertible (|det H| ≥ 10⁻¹²‖H‖³), keep
the orientation (det(H)·H₃₃ > 0), and not be almost singular (σmin/σmax ≥
10⁻³ after rescaling pixels to units of 1000 px). Projections with a
denominator near 0 give an infinite error. Inliers have reprojection error
< τ; the best hypothesis has the most inliers, on a tie the smaller median
error. With `-adaptive 1` the limit becomes min(Tmax, ⌈log(1−p)/log(1−ŵ⁴)⌉),
ŵ = inliers/M (ŵ = 0 keeps Tmax, ŵ = 1 stops). Finally a refit on all
inliers and a re-check of all M matches. A result is valid with ≥ 4 final
inliers that contain 4 different points in each image; without this last
check, wrong matches of many query keypoints to the same 1–4 keypoints of a
distractor gave collapsed "valid" homographies.

**Re-ranking.** By final inliers (descending), then median error, then the
original rank; images without a valid H get 0 inliers and keep their
original order at the end. For comparison the program also ranks by the
number of accepted matches (stdout only, as announced).

**Timing.** Candidate time and verification time (matching, RANSAC,
sorting) are measured separately in ms per query; reading images, SIFT,
BoVW, vectors and index are not timed. To make the 120 required runs
feasible (≈ 20 h of matching on our machine, an i5-2500), two exact
shortcuts were used:

- *C prefix*: the top 20 and top 50 are the first 20 and 50 of the top 100,
  and RANSAC of the k-th candidate of query q uses its own random stream
  seeded with (seed, q, k). So one run with C = 100 gives exactly the
  results of the runs with C = 20 and 50 (checked byte by byte; only the
  measured times differ by noise). The verification time of each C is the
  sum over its first C candidates.
- *Match cache*: the two nearest neighbors of every query descriptor do not
  depend on the method, D, C, ρ, τ or T. They are stored per (query, image)
  pair together with the matching time measured when they were computed;
  later runs report this stored time plus the live ratio test, RANSAC and
  sorting. Results with and without the cache are identical.

## 3. Experimental setup

- **Data**: HPatches with the split of the assignment (70 train / 23
  validation / 23 test sequences); queries are image 1 of each sequence, the
  database images 2–6 of the sequences of the set plus D MIRFlickr images
  (at D = 25000, 15 images without SIFT descriptors are skipped, so 24985 are used).
- **Search methods**: the final parameters of assignment 1 for every D
  (e.g. IVFFlat at D = 25000: 318 clusters, nprobe 10).
- **Grid**: 5 methods × 4 D × 3 C × 2 sets, plus parameter sweeps on
  validation with Exact, D = 1000, C = 50.
- **Queries with fewer than C candidates**: only LSH, 1–2 queries on test
  (e.g. 2 at D = 1000, C = 100); all other runs returned C candidates.

## 4. Choice of parameters (validation)

Exact, D = 1000, C = 50, p = 0.99. Matching takes 27.7 s per query for all
settings; the last column is the ratio test + RANSAC.

| setting | mAP@10 after | valid | < 5 px | corner px | RANSAC ms |
|---|---|---|---|---|---|
| ρ 0.8, τ 3, Tmax 2000 (default) | 0.913 | 0.913 | 0.722 | 3.26 | 259 |
| ρ 0.7 | 0.913 | 0.913 | 0.687 | 4.87 | 160 |
| ρ 0.75 | 0.913 | 0.913 | 0.722 | 3.47 | 218 |
| ρ 0.85 | 0.893 | 0.896 | 0.678 | 15.82 | 306 |
| τ 1 | 0.912 | 0.913 | 0.652 | 5.78 | 288 |
| τ 2 | 0.913 | 0.913 | 0.722 | 3.88 | 259 |
| **τ 5** | 0.913 | 0.913 | **0.765** | **2.81** | 259 |
| Tmax 500 | 0.892 | 0.896 | 0.687 | 10.35 | 81 |
| Tmax 1000 | 0.904 | 0.904 | 0.696 | 3.66 | 163 |
| Tmax 5000 | 0.913 | 0.913 | 0.722 | 3.23 | 597 |
| adaptive 0, Tmax 2000 | 0.913 | 0.913 | 0.783 | 2.73 | 697 |

- **ρ**: a stricter ratio (0.7) removes matches and makes RANSAC faster, but
  leaves too few correct matches on hard pairs (lower accuracy); 0.85 lets in
  so many wrong matches that some relevant pairs fail. ρ = 0.8 is the best
  compromise.
- **τ**: τ = 1 is too strict for the SIFT localization error (fewer inliers,
  worse refit); τ = 5 gives the most accurate homographies (76.5 % < 5 px)
  at the same mAP and time. Chosen: **τ = 5**.
- **Tmax**: below 2000 RANSAC misses the correct model on hard pairs (mAP
  0.892 at Tmax = 500); above 2000 nothing improves, only time.
- **adaptive**: with p = 0.99 the adaptive stop ends as soon as one
  all-inlier sample is likely; running all Tmax trials finds slightly
  better models (78 % < 5 px) for 2.7× the RANSAC time. Since the
  assignment fixes p and studies ρ, τ, Tmax, the default (adaptive on) is
  kept; on test, adaptive off was not consistently better (e.g. Exact,
  D = 25000, C = 100: 0.739 vs 0.765 < 5 px).
- The ranking by matches is almost as good as the ranking by inliers
  (validation: 0.896 vs 0.913 at C = 50; 0.932 vs 0.964 at C = 100). RANSAC
  helps mostly where a distractor has many matches but no consistent
  geometry.

## 5. Results on the test set

mAP@10 before / by matches / after, Exact (left) and IVFFlat (right):

| D | C | Exact | IVFFlat |
|---|---|---|---|
| 1000 | 20 | 0.721 / 0.843 / 0.852 | 0.696 / 0.800 / 0.813 |
| 1000 | 50 | 0.721 / 0.907 / 0.908 | 0.696 / 0.863 / 0.864 |
| 1000 | 100 | 0.721 / 0.911 / 0.915 | 0.696 / 0.859 / 0.864 |
| 5000 | 100 | 0.696 / 0.889 / 0.890 | 0.662 / 0.837 / 0.838 |
| 10000 | 100 | 0.692 / 0.863 / 0.861 | 0.683 / 0.854 / 0.852 |
| 25000 | 20 | 0.684 / 0.757 / 0.754 | 0.684 / 0.757 / 0.754 |
| 25000 | 50 | 0.684 / 0.786 / 0.786 | 0.684 / 0.786 / 0.786 |
| 25000 | 100 | 0.684 / 0.792 / 0.793 | 0.684 / 0.802 / 0.802 |

- **Effect of C**: the gain grows with C because more relevant images enter
  the list (Recall@10 after ≤ Recall@C before). From C = 50 to 100 the gain
  is small at D = 1000 (most relevant images are already in the top 50) but
  larger at D = 5000–10000.
- **Effect of D**: with more distractors fewer relevant images reach the top
  C, so the result after re-ranking drops (0.915 → 0.793 for Exact).
- **Methods**: Exact and Hypercube give the best results at D = 1000; at
  D = 25000 all methods end between 0.78 and 0.81. A worse search method
  loses a little at verification, but much less than before (e.g. LSH at
  D = 25000 is at 99 % of Exact after re-ranking).
- **Illumination vs viewpoint** (Exact, C = 100): illumination 0.695 → 0.946
  (D = 1000) and 0.678 → 0.782 (D = 25000); viewpoint 0.745 → 0.887 and
  0.689 → 0.804. Illumination sequences gain more at small D: their images
  are geometrically identical, so the homography is almost the identity and
  RANSAC finds hundreds of inliers. Viewpoint pairs with strong perspective
  get fewer matches.
- **Times of the two stages** (Exact, D = 1000, C = 100, per query):
  candidates 0.39 ms; verification 53.0 s = matching 52.5 s + RANSAC 0.54 s.
  At D = 25000 the verification is shorter (38.8 s) because more candidates
  are small MIRFlickr images instead of large HPatches images.

## 6. Homography accuracy

| method | D = 1000 valid / < 5 px | D = 25000 valid / < 5 px |
|---|---|---|
| Exact | 0.948 / 0.826 | 0.817 / 0.765 |
| Hypercube | 0.913 / 0.835 | 0.809 / 0.765 |
| IVFFlat | 0.896 / 0.791 | 0.826 / 0.774 |
| IVFPQ | 0.904 / 0.791 | 0.791 / 0.757 |
| LSH | 0.835 / 0.757 | 0.783 / 0.748 |

(test, C = 100, out of 115 pairs.) The valid rate is limited mostly by
retrieval: a relevant image outside the top C counts as a failure. Of the
valid estimates, 87–96 % are accurate.

**The mean corner error.** At D = 1000 the mean corner error is 351 px
(Exact), 371 px (IVFFlat) and 387 px (IVFPQ), at D = 25000 1.8–27 px, while
the large majority of the estimates are below 5 px. The reason is a handful
of homographies that satisfy every validity condition but are wrong: in
v_there 1→6 a corner is mapped 35 494 px away from the ground truth, and
1→3/4/5 are hundreds to thousands of pixels off. One such pair among ~100
valid ones moves the mean by hundreds of pixels. It also depends on the
random stream: on test, Exact, D = 10000, C = 50, three different RANSAC
streams gave means of 30, 32 and 453 px with the same rates. The rates
(valid, < 5 px) are therefore the reliable measures of accuracy; the mean
should be read together with them.

## 7. Successful and failed verification

**Success: i_village (test, Exact, D = 1000).** Before re-ranking only one
relevant image is in the top 10 (AP@10 0.10); dirtywall and indiana images
look similar in the BoVW space. After re-ranking all five i_village images
are at ranks 1–5 with 455 / 90 / 83 / 75 / 73 inliers and median errors
0.35–0.67 px (AP@10 1.00); the best distractor has 9 inliers. Similar:
v_soldiers (AP@10 0.24 → 1.00, 75–195 inliers) and i_bologna (0.33 → 1.00).

**Failure: v_there (test).** A strong viewpoint change. Only v_there/2
gets many inliers (199). Images 3–6 get few correct matches; RANSAC then
finds a homography with only a few inliers that fit almost perfectly
(e.g. v_there/3 at D = 10000: 9 inliers, median error 0.0005 px) because
they lie in a small region, and it extrapolates far wrong at the corners.
Meanwhile distractors reach 11–14 inliers, so re-ranking pushes the
relevant images down: AP@10 drops from 0.64 to 0.24.
This is the typical failure of inlier counting: a small number of
consistent wrong matches is not distinguishable from a small number of
correct ones.

**Failure: i_nuts (validation).** No relevant image in the top 10 before or
after re-ranking (Exact, D = 1000, C = 50): its relevant images are not
among the candidates, so re-ranking cannot help. With C = 100 two of them
enter the list and re-ranking moves both into the top 10, which shows the
value of a larger C. Even when RANSAC is forced
on its five relevant pairs (test program), the estimates have corner errors
of 183–349 px for three of them: few and repetitive matches on a textured
surface.

## 8. Conclusions

Geometric verification turns an approximate BoVW search into a precise one:
mAP@10 rises by 0.07–0.24 for every method, and after verification the
choice of the search method matters much less than before. The price is
time: brute-force SIFT matching of a query against C candidates costs
12–53 s, three to five orders of magnitude more than the candidate search,
while RANSAC itself is cheap (≈ 1 %). So C is the main quality/time knob;
C = 50 gives most of the gain at two thirds of the cost of C = 100 at
small D. For the
homographies, τ = 5 px and Tmax = 2000 gave the most accurate results;
the remaining errors come from strong viewpoint changes, where a few
consistent wrong matches are accepted as a valid but wrong homography.
