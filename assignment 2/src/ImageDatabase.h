#pragma once

#include <string>
#include <vector>

#include "Parameters.h"
#include "Split.h"
#include "VectorCache.h"

// The queries and the search database of one run.
//
// Queries:  image I1 of every sequence of the query set (-set).
// Database: images I2..I6 of the same sequences, then the first D MIRFlickr
//           images that have at least one SIFT descriptor (distractors).
//
// A database image is relevant to a query when it comes from the same
// HPatches sequence. MIRFlickr images are never relevant.
//
// For the geometric verification it also keeps, for every image, its path
// and cache name (to load its SIFT keypoints), and the size of every query
// image (for the corner error).
class ImageDatabase {
public:
    ImageDatabase();

    void build(const Parameters& params, const Split& split, VectorCache& cache);

    // Database
    int getSize() const;
    int getNumHpatches() const;
    int getNumMirflickr() const;
    const std::vector<std::vector<float> >& getVectors() const;
    const std::vector<float>& getVector(int i) const;
    const std::string& getImageId(int i) const;        // "v_bird/2" or "im123.jpg"
    const std::string& getImageSequence(int i) const;  // "v_bird", or "" for MIRFlickr
    int getImageNumber(int i) const;                   // j of "v_bird/j", or 0 for MIRFlickr
    const std::string& getImagePath(int i) const;
    const std::string& getImageCacheName(int i) const; // e.g. "hpatches/v_bird_2"

    // Queries
    int getNumQueries() const;
    const std::vector<float>& getQueryVector(int q) const;
    const std::string& getQuerySequence(int q) const;  // e.g. "v_bird"
    const std::string& getQueryPath(int q) const;
    const std::string& getQueryCacheName(int q) const; // e.g. "hpatches/v_bird_1"
    int getQueryWidth(int q) const;                    // size of the query image in pixels
    int getQueryHeight(int q) const;

    bool isRelevant(int q, int i) const;

    // MIRFlickr images skipped because they have no descriptors
    const std::vector<std::string>& getSkippedMirflickr() const;

private:
    std::vector<std::vector<float> > vectors;
    std::vector<std::string> imageIds;
    std::vector<std::string> imageSequences;
    std::vector<int> imageNumbers;
    std::vector<std::string> imagePaths;
    std::vector<std::string> imageCacheNames;
    int numHpatches;

    std::vector<std::vector<float> > queryVectors;
    std::vector<std::string> querySequences;
    std::vector<std::string> queryPaths;
    std::vector<std::string> queryCacheNames;
    std::vector<int> queryWidths;
    std::vector<int> queryHeights;

    std::vector<std::string> skippedMirflickr;

    void addHpatches(const Parameters& params, const Split& split, VectorCache& cache);
    void addMirflickr(const Parameters& params, VectorCache& cache);
};
