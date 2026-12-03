#pragma once

#include <string>

#include "NearestNeighbors.h"

// Cache of the expensive part of the SIFT matching: the two nearest
// descriptors (FeatureMatcher::findNeighbors) of one (query, image) pair,
// together with the time it took to compute them.
//
// They do not depend on the search method, D, C, rho, tau or T, so the
// different runs of the experiments compute every pair only once. The
// verification time of a run then uses the stored matching time (measured
// when the pair was computed) plus the live time of the ratio test and
// RANSAC.
//
// Files: <cacheDir>/matches/<query>/<image>.bin, e.g.
// cache/matches/v_bird_1/hpatches_v_bird_2.bin.
// Content: int n, then n ints bestIndex, n ints best1, n ints best2, then
// the double matching time in milliseconds.
class MatchCache {
public:
    // tag: a name for the temporary files of this run (the name of its
    // output file), so that runs at the same time never write the same
    // temporary file
    MatchCache(const std::string& cacheDir, const std::string& tag);

    // Cache names as in DescriptorCache ("hpatches/v_bird_1",
    // "mirflickr/im1"). False if the pair is not in the cache.
    bool load(const std::string& queryName, const std::string& imageName,
              NearestNeighbors& result, double& timeMs);

    // Exits on error
    void save(const std::string& queryName, const std::string& imageName,
              const NearestNeighbors& neighbors, double timeMs);

    int getNumLoaded() const;
    int getNumSaved() const;

private:
    std::string dir;
    std::string tag;
    int numLoaded;
    int numSaved;

    std::string folderOf(const std::string& queryName) const;
    std::string fileName(const std::string& queryName, const std::string& imageName) const;
};
