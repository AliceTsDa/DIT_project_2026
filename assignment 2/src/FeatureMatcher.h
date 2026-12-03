#pragma once

#include <vector>

#include "DescriptorSet.h"
#include "Match.h"

// Matches the SIFT descriptors of the query Q to those of a candidate image I.
//
// For every descriptor of Q we find its two nearest descriptors in I
// (Euclidean distance, brute force) and keep the nearest one only when
// d1 < rho * d2 (Lowe's ratio test). We compare squared distances,
// d1^2 < rho^2 * d2^2, so no square root is needed.
//
// Speed: the distances are computed in integers on the stored bytes, in
// blocks of BLOCK values. After each block we stop when the partial sum
// already reaches the current second-best distance: that descriptor
// cannot be one of the two nearest. The result is the same as without
// the early stop.
class FeatureMatcher {
public:
    static const int BLOCK = 16;  // DescriptorSet::DIM must be a multiple of it

    FeatureMatcher();

    // Accepted matches of Q (query) in I (image), in the order of Q's
    // descriptors. Empty if I has fewer than 2 descriptors.
    std::vector<Match> match(const DescriptorSet& query, const DescriptorSet& image,
                             double rho);

    // Same result, without the early stop (slower; for testing)
    std::vector<Match> matchSimple(const DescriptorSet& query, const DescriptorSet& image,
                                   double rho);

    // Total number of full or partial distance computations, and how many
    // stopped early (to see how much the early stop saves)
    long getNumDistances() const;
    long getNumStoppedEarly() const;

private:
    long numDistances;
    long numStoppedEarly;

    std::vector<Match> matchAll(const DescriptorSet& query, const DescriptorSet& image,
                                double rho, bool earlyStop);
};
