#pragma once

#include <string>
#include <utility>
#include <vector>

#include "GroundTruth.h"
#include "ImageDatabase.h"
#include "VerifiedCandidate.h"

// Accuracy of the estimated homographies, over all relevant pairs
// (Q = I1, Ij), j = 2..6, of the queries: 5 pairs per query, 115 for a set
// of 23 queries.
//
// A pair is checked only when Ij is among the verified candidates and
// RANSAC gave a valid homography. Then
//   corner error = mean over the 4 corners a_i of I1 of
//                  || H_est(a_i) - H_gt(a_i) ||   (pixels of Ij)
// with the ground truth H_1_j of HPatches (only used here).
//   ValidHomographyRate       = valid estimates / all pairs
//   AccurateHomographyRate5px = valid estimates with error < 5 px / all pairs
//   MeanCornerErrorPx         = mean error of the valid estimates (NA if none)
// A pair outside the candidates, or without a valid homography, counts as a
// failure in both rates and gets no corner error.
const double ACCURATE_CORNER_ERROR = 5.0;  // pixels

class HomographyEvaluator {
public:
    static const int PAIRS_PER_QUERY = 5;

    HomographyEvaluator(const ImageDatabase& database, const GroundTruth& groundTruth);

    // The verified candidates of query q
    void addQuery(int q, const std::vector<VerifiedCandidate>& verified);

    double getValidRate() const;
    double getAccurateRate() const;
    bool hasCornerError() const;      // false: MeanCornerErrorPx is NA
    double getMeanCornerError() const;
    int getNumPairs() const;
    int getNumValid() const;
    // valid estimates whose corners could not be projected (counted as
    // valid but not accurate, without a corner error; should be 0)
    int getNumNoCornerError() const;

    // The n largest corner errors with their pair, e.g. (130.6, "v_bird 1->6"),
    // largest first (to find the failure cases for the report)
    std::vector<std::pair<double, std::string> > getLargestErrors(int n) const;

private:
    const ImageDatabase& database;
    const GroundTruth& groundTruth;
    int numPairs;
    int numValid;
    int numAccurate;
    int numNoCornerError;
    int numCornerErrors;
    double sumCornerError;
    std::vector<std::pair<double, std::string> > errors;  // every corner error and its pair
};
