#pragma once

#include <vector>

#include "Match.h"

// Free helper functions for homographies (normalized DLT, projection,
// errors). A homography H is a 3x3 matrix in a std::vector<double> of 9
// values, row-major (see MatrixUtils.h). It maps Q to I: (u, v) ~ H (x, y, 1).

// Normalization fails when the mean distance of the points to their
// centroid is below this (all points at the same place)
const double MIN_MEAN_DISTANCE = 1e-9;

// Projection fails when |c| of H (x, y, 1) = (a, b, c) is below this
const double MIN_DENOMINATOR = 1e-12;

// A homography counts as numerically (almost) not invertible when, scaled
// to images of about IMAGE_SCALE pixels (S^-1 H S, S = diag(s, s, 1)),
// sigma_min / sigma_max is below MIN_SINGULAR_RATIO. Such an H squeezes the
// whole image into a line or a point (seen with many wrong matches that
// all go to the same few keypoints of the other image).
const double IMAGE_SCALE = 1000.0;
const double MIN_SINGULAR_RATIO = 1e-3;

// Similarity T that moves the centroid of the points to the origin and
// scales so that their mean distance to the origin is sqrt(2).
// Returns false if there are no points or they all coincide.
bool normalizationMatrix(const std::vector<double>& xs, const std::vector<double>& ys,
                         std::vector<double>& t);

// Normalized DLT on the matches with the given indices (at least 4):
// normalize both images, solve A h = 0 with SVD, H = T'^-1 * Hn * T.
// H is scaled so that H[8] = 1 (or ||H||_F = 1 when H[8] is about 0).
// Returns false if normalization or SVD fails, or isUsableHomography(H)
// is false.
bool fitHomography(const std::vector<Match>& matches, const std::vector<int>& indices,
                   std::vector<double>& h);

// True if H is finite, invertible, not almost singular (MIN_SINGULAR_RATIO)
// and keeps the orientation: the sign of its Jacobian det(H) / c^3 at
// (0, 0) is positive. A plane seen from the front is never mirrored.
bool isUsableHomography(const std::vector<double>& h);

// (u, v) = projection of (x, y) by H. Returns false when the denominator is
// about 0 or the result is not finite.
bool project(const std::vector<double>& h, double x, double y, double& u, double& v);

// Reprojection error e = || (u, v) - project(H, x, y) || in pixels of I.
// Infinite when the projection fails, so such a match is never an inlier.
double reprojectionError(const std::vector<double>& h, const Match& match);

// Corner error of the assignment: mean distance, in pixels of the second
// image, between the 4 corners (0,0), (w,0), (w,h), (0,h) of the first image
// mapped by the estimate and by the ground truth.
// Returns false if a projection fails.
bool cornerError(const std::vector<double>& estimate, const std::vector<double>& groundTruth,
                 int width, int height, double& error);
