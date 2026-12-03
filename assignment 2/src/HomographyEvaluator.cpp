#include "HomographyEvaluator.h"

#include <algorithm>

#include "Homography.h"

using namespace std;

HomographyEvaluator::HomographyEvaluator(const ImageDatabase& database,
                                         const GroundTruth& groundTruth)
    : database(database), groundTruth(groundTruth) {
    numPairs = 0;
    numValid = 0;
    numAccurate = 0;
    numNoCornerError = 0;
    numCornerErrors = 0;
    sumCornerError = 0;
}

void HomographyEvaluator::addQuery(int q, const vector<VerifiedCandidate>& verified) {
    // all 5 relevant pairs count, also the ones not among the candidates
    numPairs += PAIRS_PER_QUERY;

    for (int k = 0; k < (int)verified.size(); k++) {
        int index = verified[k].databaseIndex;
        if (!database.isRelevant(q, index) || !verified[k].ransac.valid) {
            continue;
        }
        numValid++;
        int j = database.getImageNumber(index);
        const vector<double>& truth = groundTruth.get(database.getQuerySequence(q), j);
        double error;
        if (!cornerError(verified[k].ransac.h, truth, database.getQueryWidth(q),
                         database.getQueryHeight(q), error)) {
            numNoCornerError++;
            continue;
        }
        numCornerErrors++;
        sumCornerError += error;
        errors.push_back(make_pair(error, database.getQuerySequence(q) + " 1->" + to_string(j)));
        if (error < ACCURATE_CORNER_ERROR) {
            numAccurate++;
        }
    }
}

double HomographyEvaluator::getValidRate() const {
    return numPairs > 0 ? (double)numValid / numPairs : 0.0;
}

double HomographyEvaluator::getAccurateRate() const {
    return numPairs > 0 ? (double)numAccurate / numPairs : 0.0;
}

bool HomographyEvaluator::hasCornerError() const {
    return numCornerErrors > 0;
}

double HomographyEvaluator::getMeanCornerError() const {
    return numCornerErrors > 0 ? sumCornerError / numCornerErrors : 0.0;
}

int HomographyEvaluator::getNumPairs() const {
    return numPairs;
}

int HomographyEvaluator::getNumValid() const {
    return numValid;
}

int HomographyEvaluator::getNumNoCornerError() const {
    return numNoCornerError;
}

vector<pair<double, string> > HomographyEvaluator::getLargestErrors(int n) const {
    vector<pair<double, string> > sorted = errors;
    sort(sorted.begin(), sorted.end());  // smallest first
    vector<pair<double, string> > result;
    for (int i = (int)sorted.size() - 1; i >= 0 && (int)result.size() < n; i--) {
        result.push_back(sorted[i]);
    }
    return result;
}
