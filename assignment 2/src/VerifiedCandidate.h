#pragma once

#include "RansacResult.h"

// One candidate image of a query after the geometric verification
struct VerifiedCandidate {
    int databaseIndex;      // index of the image in the ImageDatabase
    int originalRank;       // 0-based position in the list of the search method
    int numMatches;         // accepted SIFT matches (Lowe)
    RansacResult ransac;    // homography and inliers
    double matchTimeMs;     // two nearest neighbors (from the MatchCache: the stored time)
    double ransacTimeMs;    // ratio test + RANSAC
    bool matchesFromCache;  // the nearest neighbors were read from the MatchCache
};
