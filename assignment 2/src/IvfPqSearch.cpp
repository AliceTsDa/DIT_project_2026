#include "IvfPqSearch.h"

#include <algorithm>
#include <cstdio>
#include <utility>

using namespace std;

IvfPqSearch::IvfPqSearch(int numClusters, int nprobe, int numParts, int numBits, int seed)
    : IvfFlatSearch(numClusters, nprobe, seed), quantizer(numParts, numBits, seed) {
}

string IvfPqSearch::getName() const {
    return "IVFPQ";
}

void IvfPqSearch::build(const vector<vector<float> >& vectors) {
    buildLists(vectors);
    int n = (int)vectors.size();
    int dim = (int)vectors[0].size();

    // residual of every vector to the centroid of its list
    vector<vector<float> > residuals(n, vector<float>(dim));
    for (int c = 0; c < (int)lists.size(); c++) {
        for (const auto& index : lists[c]) {
            for (int j = 0; j < dim; j++) {
                residuals[index][j] = vectors[index][j] - centroids[c][j];
            }
        }
    }

    quantizer.train(residuals);

    codes.clear();
    for (int i = 0; i < n; i++) {
        codes.push_back(quantizer.encode(residuals[i]));
    }
    printf("  PQ: %d centres per codebook, codes of %d values per vector\n",
           quantizer.getNumCentres(), (int)codes[0].size());
}

vector<int> IvfPqSearch::search(const vector<float>& query, int topN) {
    int dim = (int)query.size();
    vector<float> residual(dim);

    // (ADC, index) of every vector in the probed lists
    vector<pair<float, int> > scored;
    for (const auto& c : closestCentroids(query)) {
        for (int j = 0; j < dim; j++) {
            residual[j] = query[j] - centroids[c][j];
        }
        vector<vector<float> > table = quantizer.buildLookupTable(residual);
        for (const auto& index : lists[c]) {
            scored.push_back(make_pair(ProductQuantizer::distance(table, codes[index]), index));
        }
    }
    countCandidates((int)scored.size());

    int take = min(topN, (int)scored.size());
    partial_sort(scored.begin(), scored.begin() + take, scored.end());

    vector<int> result;
    for (int i = 0; i < take; i++) {
        result.push_back(scored[i].second);
    }
    return result;
}
