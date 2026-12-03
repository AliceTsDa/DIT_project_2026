#include "ResultWriter.h"

#include <cstdlib>

#include "FileUtils.h"

using namespace std;

static const int NUM_RANKS = 10;

ResultWriter::ResultWriter(const string& fileName, const string& methodName,
                           const ImageDatabase& database)
    : fileName(fileName), database(database) {
    makeFolderOf(fileName);  // e.g. creates "output/" for "output/exact.txt"
    file = fopen(fileName.c_str(), "w");
    if (file == NULL) {
        fprintf(stderr, "Error: cannot write output file %s\n", fileName.c_str());
        exit(1);
    }
    fprintf(file, "%s\n", methodName.c_str());
}

ResultWriter::~ResultWriter() {
    if (fclose(file) != 0) {
        fprintf(stderr, "Error: cannot write output file %s\n", fileName.c_str());
        exit(1);
    }
}

void ResultWriter::writeQuery(int q, int numCandidates, const vector<int>& before,
                              const vector<VerifiedCandidate>& afterSorted,
                              const QueryResult& beforeMetrics, const QueryResult& afterMetrics) {
    fprintf(file, "Query: %s\n", database.getQuerySequence(q).c_str());
    fprintf(file, "Candidates: %d\n", numCandidates);

    for (int rank = 1; rank <= NUM_RANKS; rank++) {
        if (rank <= (int)before.size()) {
            fprintf(file, "Before-Rank-%d: %s\n", rank, database.getImageId(before[rank - 1]).c_str());
        } else {
            fprintf(file, "Before-Rank-%d: -\n", rank);
        }
    }

    for (int rank = 1; rank <= NUM_RANKS; rank++) {
        if (rank > (int)afterSorted.size()) {
            fprintf(file, "After-Rank-%d: -\n", rank);
            fprintf(file, "After-Inliers-%d: 0\n", rank);
            fprintf(file, "After-MedianError-%d: NA\n", rank);
            continue;
        }
        const VerifiedCandidate& candidate = afterSorted[rank - 1];
        fprintf(file, "After-Rank-%d: %s\n", rank, database.getImageId(candidate.databaseIndex).c_str());
        if (candidate.ransac.valid) {
            fprintf(file, "After-Inliers-%d: %d\n", rank, candidate.ransac.numInliers);
            fprintf(file, "After-MedianError-%d: %.6f\n", rank, candidate.ransac.medianError);
        } else {
            fprintf(file, "After-Inliers-%d: 0\n", rank);
            fprintf(file, "After-MedianError-%d: NA\n", rank);
        }
    }

    fprintf(file, "Before-Recall@5: %.6f\n", beforeMetrics.recall5);
    fprintf(file, "Before-Recall@10: %.6f\n", beforeMetrics.recall10);
    fprintf(file, "Before-AP@10: %.6f\n", beforeMetrics.ap10);
    fprintf(file, "After-Recall@5: %.6f\n", afterMetrics.recall5);
    fprintf(file, "After-Recall@10: %.6f\n", afterMetrics.recall10);
    fprintf(file, "After-AP@10: %.6f\n", afterMetrics.ap10);
    fprintf(file, "\n");
}

void ResultWriter::writeSummary(const MetricsSummary& before, const MetricsSummary& after,
                                double candidateMs, double verificationMs,
                                const HomographyEvaluator& homographies) {
    fprintf(file, "MeanBeforeRecall@5: %.6f\n", before.meanRecall5);
    fprintf(file, "MeanBeforeRecall@10: %.6f\n", before.meanRecall10);
    fprintf(file, "MeanBeforeMAP@10: %.6f\n", before.map10);
    fprintf(file, "MeanAfterRecall@5: %.6f\n", after.meanRecall5);
    fprintf(file, "MeanAfterRecall@10: %.6f\n", after.meanRecall10);
    fprintf(file, "MeanAfterMAP@10: %.6f\n", after.map10);
    fprintf(file, "AverageCandidateTimeMs: %.6f\n", candidateMs);
    fprintf(file, "AverageVerificationTimeMs: %.6f\n", verificationMs);
    fprintf(file, "AverageTotalTimeMs: %.6f\n", candidateMs + verificationMs);
    fprintf(file, "ValidHomographyRate: %.6f\n", homographies.getValidRate());
    fprintf(file, "AccurateHomographyRate5px: %.6f\n", homographies.getAccurateRate());
    if (homographies.hasCornerError()) {
        fprintf(file, "MeanCornerErrorPx: %.6f\n", homographies.getMeanCornerError());
    } else {
        fprintf(file, "MeanCornerErrorPx: NA\n");
    }
}
