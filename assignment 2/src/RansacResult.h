#pragma once

#include <vector>

// The result of RANSAC on the matches of one (query, candidate) pair
struct RansacResult {
    bool valid;                // a valid homography was found
    std::vector<double> h;     // the homography (9 values), if valid
    int numMatches;            // M: all accepted matches
    int numInliers;            // final inliers (0 if not valid)
    double medianError;        // median reprojection error of the final inliers
    int numTrials;             // RANSAC trials done
    int numDegenerate;         // trials skipped because the sample was degenerate
    bool refitUsed;            // false if the refit failed and the best 4-point H was kept
    std::vector<int> inliers;  // indices of the final inliers in the matches
};
