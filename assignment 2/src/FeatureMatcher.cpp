#include "FeatureMatcher.h"

#include <climits>

using namespace std;

FeatureMatcher::FeatureMatcher() {
    numDistances = 0;
    numStoppedEarly = 0;
}

vector<Match> FeatureMatcher::match(const DescriptorSet& query, const DescriptorSet& image,
                                    double rho) {
    return ratioTest(query, image, neighborsAll(query, image, true), rho);
}

vector<Match> FeatureMatcher::matchSimple(const DescriptorSet& query, const DescriptorSet& image,
                                          double rho) {
    return ratioTest(query, image, neighborsAll(query, image, false), rho);
}

NearestNeighbors FeatureMatcher::findNeighbors(const DescriptorSet& query,
                                               const DescriptorSet& image) {
    return neighborsAll(query, image, true);
}

long FeatureMatcher::getNumDistances() const {
    return numDistances;
}

long FeatureMatcher::getNumStoppedEarly() const {
    return numStoppedEarly;
}

NearestNeighbors FeatureMatcher::neighborsAll(const DescriptorSet& query,
                                              const DescriptorSet& image, bool earlyStop) {
    const int dim = DescriptorSet::DIM;
    NearestNeighbors result;
    int numQuery = query.getCount();
    int numImage = image.getCount();
    if (numImage < 2) {
        return result;
    }
    const unsigned char* queryData = query.getData().data();
    const unsigned char* imageData = image.getData().data();
    result.bestIndex.resize(numQuery);
    result.best1.resize(numQuery);
    result.best2.resize(numQuery);

    for (int i = 0; i < numQuery; i++) {
        const unsigned char* q = queryData + i * dim;
        // squared distances of the nearest and second nearest (at most
        // 128 * 255^2, fits in an int)
        int best1 = INT_MAX;
        int best2 = INT_MAX;
        int bestIndex = -1;

        for (int j = 0; j < numImage; j++) {
            const unsigned char* d = imageData + j * dim;
            int sum = 0;
            int k = 0;
            while (k < dim) {
                for (int t = 0; t < BLOCK; t++) {
                    int diff = (int)q[k + t] - (int)d[k + t];
                    sum += diff * diff;
                }
                k += BLOCK;
                if (earlyStop && sum >= best2) {
                    break;  // cannot be one of the two nearest
                }
            }
            numDistances++;
            if (k < dim) {
                numStoppedEarly++;
            }

            if (sum < best1) {
                best2 = best1;
                best1 = sum;
                bestIndex = j;
            } else if (sum < best2) {
                best2 = sum;
            }
        }

        result.bestIndex[i] = bestIndex;
        result.best1[i] = best1;
        result.best2[i] = best2;
    }
    return result;
}

vector<Match> FeatureMatcher::ratioTest(const DescriptorSet& query, const DescriptorSet& image,
                                        const NearestNeighbors& neighbors, double rho) {
    vector<Match> matches;
    double rhoSquared = rho * rho;
    for (int i = 0; i < (int)neighbors.bestIndex.size(); i++) {
        // Lowe: d1 < rho * d2  <=>  d1^2 < rho^2 * d2^2
        if ((double)neighbors.best1[i] < rhoSquared * (double)neighbors.best2[i]) {
            int j = neighbors.bestIndex[i];
            Match match;
            match.queryIndex = i;
            match.imageIndex = j;
            match.x = query.getX(i);
            match.y = query.getY(i);
            match.u = image.getX(j);
            match.v = image.getY(j);
            matches.push_back(match);
        }
    }
    return matches;
}
