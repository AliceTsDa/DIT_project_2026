#pragma once

#include <random>
#include <string>
#include <vector>

#include "DescriptorSet.h"
#include "FeatureMatcher.h"
#include "MatchCache.h"
#include "Ransac.h"
#include "VerifiedCandidate.h"

// Geometric verification and re-ranking of the candidates of one query.
//
// For every candidate: SIFT matches with Lowe's ratio test, then a
// homography with RANSAC. Then two new rankings of the candidates:
//   - by inliers (the result of the assignment): more final inliers first;
//     on a tie, the smaller median error; then the original order. An
//     image without a valid homography counts as 0 inliers, so these
//     images go last and keep their original order.
//   - by matches (for the comparison in the report): more accepted
//     matches first, then the original order.
//
// RANSAC of the k-th candidate of query q uses its own random stream,
// seeded with (seed, q, k). So the result of a candidate does not depend
// on how many candidates were verified before it: the first 20 candidates
// of a run with C = 100 give exactly the results of a run with C = 20.
class GeometricVerifier {
public:
    // cache: the MatchCache to use, or NULL for none
    GeometricVerifier(double rho, double tau, int maxTrials, double confidence, bool adaptive,
                      int seed, MatchCache* cache);

    // candidates[k] is the database index of the k-th result of the search
    // method, candidateNames[k] its cache name and candidateDescriptors[k]
    // its keypoints. Every candidate gets its own times.
    std::vector<VerifiedCandidate> verify(int queryIndex, const std::string& queryName,
                                          const DescriptorSet& query,
                                          const std::vector<int>& candidates,
                                          const std::vector<std::string>& candidateNames,
                                          const std::vector<DescriptorSet>& candidateDescriptors);

    // The candidates in the order by inliers (for the output file)
    static std::vector<VerifiedCandidate> sortByInliers(const std::vector<VerifiedCandidate>& verified);

    // Database indices in the new order
    static std::vector<int> rankByInliers(const std::vector<VerifiedCandidate>& verified);
    static std::vector<int> rankByMatches(const std::vector<VerifiedCandidate>& verified);

private:
    double rho;
    int seed;
    MatchCache* cache;
    FeatureMatcher matcher;
    std::mt19937 generator;  // before ransac: ransac keeps a reference to it
    Ransac ransac;

    NearestNeighbors findNeighbors(const std::string& queryName, const std::string& imageName,
                                   const DescriptorSet& query, const DescriptorSet& image,
                                   double& timeMs, bool& fromCache);
};
