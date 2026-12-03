#include "FeatureMatcher.h"

#include <climits>

using namespace std;

FeatureMatcher::FeatureMatcher() {
    numDistances = 0;
    numStoppedEarly = 0;
}

vector<Match> FeatureMatcher::match(const DescriptorSet& query, const DescriptorSet& image,
                                    double rho) {
    return matchAll(query, image, rho, true);
}

vector<Match> FeatureMatcher::matchSimple(const DescriptorSet& query, const DescriptorSet& image,
                                          double rho) {
    return matchAll(query, image, rho, false);
}

long FeatureMatcher::getNumDistances() const {
    return numDistances;
}

long FeatureMatcher::getNumStoppedEarly() const {
    return numStoppedEarly;
}

vector<Match> FeatureMatcher::matchAll(const DescriptorSet& query, const DescriptorSet& image,
                                       double rho, bool earlyStop) {
    const int dim = DescriptorSet::DIM;
    vector<Match> matches;
    int numQuery = query.getCount();
    int numImage = image.getCount();
    if (numImage < 2) {
        return matches;
    }
    const unsigned char* queryData = query.getData().data();
    const unsigned char* imageData = image.getData().data();
    double rhoSquared = rho * rho;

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

        // Lowe: d1 < rho * d2  <=>  d1^2 < rho^2 * d2^2
        if ((double)best1 < rhoSquared * (double)best2) {
            Match match;
            match.queryIndex = i;
            match.imageIndex = bestIndex;
            match.x = query.getX(i);
            match.y = query.getY(i);
            match.u = image.getX(bestIndex);
            match.v = image.getY(bestIndex);
            matches.push_back(match);
        }
    }
    return matches;
}
