#pragma once

#include <cstdio>
#include <string>
#include <vector>

#include "HomographyEvaluator.h"
#include "ImageDatabase.h"
#include "MetricsSummary.h"
#include "QueryResult.h"
#include "VerifiedCandidate.h"

// Writes the output file in the format of the assignment:
//
//   <METHOD NAME>
//   Query: <sequence_id>
//   Candidates: <int>
//   Before-Rank-1: <image_id> ... Before-Rank-10
//   After-Rank-1: <image_id>
//   After-Inliers-1: <int>
//   After-MedianError-1: <double|NA>
//   ... up to rank 10
//   Before-Recall@5, Before-Recall@10, Before-AP@10,
//   After-Recall@5, After-Recall@10, After-AP@10: <double>
//   (one block per query, then)
//   MeanBeforeRecall@5, MeanBeforeRecall@10, MeanBeforeMAP@10,
//   MeanAfterRecall@5, MeanAfterRecall@10, MeanAfterMAP@10,
//   AverageCandidateTimeMs, AverageVerificationTimeMs, AverageTotalTimeMs,
//   ValidHomographyRate, AccurateHomographyRate5px: <double>
//   MeanCornerErrorPx: <double|NA>
//
// An image without a valid homography has 0 inliers and median error NA.
// Missing ranks (fewer than 10 results) are written as "-" (0 inliers, NA).
// The file is written while the queries run: open, one writeQuery per
// query, then writeSummary.
class ResultWriter {
public:
    // Creates the file (and its folder). Exits on error.
    ResultWriter(const std::string& fileName, const std::string& methodName,
                 const ImageDatabase& database);
    ~ResultWriter();

    // before: ranking of the search method; afterSorted: the verified
    // candidates in the order by inliers
    void writeQuery(int q, int numCandidates, const std::vector<int>& before,
                    const std::vector<VerifiedCandidate>& afterSorted,
                    const QueryResult& beforeMetrics, const QueryResult& afterMetrics);

    void writeSummary(const MetricsSummary& before, const MetricsSummary& after,
                      double candidateMs, double verificationMs,
                      const HomographyEvaluator& homographies);

private:
    FILE* file;
    std::string fileName;
    const ImageDatabase& database;

    // no copies: two objects would close the same file
    ResultWriter(const ResultWriter& other);
};
