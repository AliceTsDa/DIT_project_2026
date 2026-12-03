#pragma once

#include <random>
#include <vector>

#include "Match.h"
#include "RansacResult.h"

// RANSAC estimation of a homography from the matches of one image pair.
//
//   1. Fewer than 4 matches: no valid homography.
//   2. Each trial draws 4 different matches. A degenerate sample (see
//      isDegenerateSample) is skipped, but still counts as a trial.
//   3. H from the 4 matches with the normalized DLT (an H that is almost
//      singular or mirrors the image is rejected, see isUsableHomography in
//      Homography.h). Inliers: matches with
//      reprojection error < tau. The best hypothesis has the most inliers;
//      on a tie, the smaller median error of its inliers.
//   4. Adaptive (optional): after every new best hypothesis, with
//      w = inliers / M, the number of trials becomes
//      min(Tmax, ceil(log(1 - p) / log(1 - w^4))).
//      w = 0 keeps Tmax; w = 1 stops at once.
//   5. Refit: the normalized DLT on all inliers of the best hypothesis,
//      then all M matches are checked again, giving the final inliers. If
//      the refit fails, the best 4-point hypothesis is kept.
//   6. Valid when there are at least 4 final inliers with 4 different
//      points in each image (many wrong matches often all go to the same
//      few keypoints of the other image).
//
// Degeneracy checks: two points closer than this (pixels) count as the same
// point; three points count as collinear when the sine of the angle at the
// first point is below RANSAC_MIN_SINE
const double RANSAC_MIN_POINT_DISTANCE = 1.0;
const double RANSAC_MIN_SINE = 0.01;

class Ransac {
public:
    // The generator is shared with the caller, so that one seed gives
    // the same results for the whole run
    Ransac(double tau, int maxTrials, double confidence, bool adaptive,
           std::mt19937& generator);

    RansacResult run(const std::vector<Match>& matches);

    // True if the 4 matches cannot give a good homography: repeated
    // points, 3 (almost) collinear points, or a triangle whose orientation
    // differs between the two images (the quad would be folded), in Q or in I
    static bool isDegenerateSample(const std::vector<Match>& matches,
                                   const std::vector<int>& sample);

    // True if the matches with these indices have at least 4 different
    // points (RANSAC_MIN_POINT_DISTANCE apart) in Q and in I
    static bool hasFourDistinctPoints(const std::vector<Match>& matches,
                                      const std::vector<int>& indices);

    // Number of trials needed so that, with probability confidence, at
    // least one sample has only inliers (w = numInliers / numMatches),
    // at most maxTrials
    static int adaptiveTrials(int numInliers, int numMatches, double confidence, int maxTrials);

private:
    double tau;
    int maxTrials;
    double confidence;
    bool adaptive;
    std::mt19937& generator;

    void drawSample(int numMatches, std::vector<int>& sample);

    // Indices of the matches with error < tau and the median of their errors
    void findInliers(const std::vector<Match>& matches, const std::vector<double>& h,
                     std::vector<int>& inliers, double& medianError) const;
};
