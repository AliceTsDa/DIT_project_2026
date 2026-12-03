#pragma once

#include <vector>

// The two nearest descriptors of an image I for every descriptor i of a
// query Q (squared Euclidean distances on the stored bytes).
// Empty when I has fewer than 2 descriptors.
struct NearestNeighbors {
    std::vector<int> bestIndex;  // index in I of the nearest descriptor
    std::vector<int> best1;      // its squared distance d1^2
    std::vector<int> best2;      // squared distance of the second nearest d2^2
};
