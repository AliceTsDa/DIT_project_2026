#include "ProductQuantizer.h"

#include <cstdio>
#include <cstdlib>

#include "KMeans.h"
#include "VectorUtils.h"

using namespace std;

ProductQuantizer::ProductQuantizer(int numParts, int numBits, int seed) {
    this->numParts = numParts;
    this->numCentres = 1 << numBits;
    this->seed = seed;
    partSize = 0;
}

void ProductQuantizer::train(const vector<vector<float> >& vectors) {
    int n = (int)vectors.size();
    int dim = (int)vectors[0].size();
    if (dim % numParts != 0) {
        fprintf(stderr, "Error: dimension %d is not divisible by -M %d\n", dim, numParts);
        exit(1);
    }
    if (numCentres > n) {
        fprintf(stderr, "Error: 2^nbits = %d codebook centres need at least %d vectors (database has %d)\n",
                numCentres, numCentres, n);
        exit(1);
    }
    partSize = dim / numParts;

    codebooks.clear();
    for (int i = 0; i < numParts; i++) {
        // part i of every vector
        vector<vector<float> > parts;
        for (int j = 0; j < n; j++) {
            parts.push_back(getPart(vectors[j], i));
        }
        // a different seed for every codebook, all from -seed
        KMeans kmeans(numCentres, CODEBOOK_ITERATIONS, seed + 1 + i, false);
        kmeans.run(parts);
        codebooks.push_back(kmeans.getCenters());
    }
}

vector<int> ProductQuantizer::encode(const vector<float>& values) const {
    vector<int> code(numParts);
    float distance;
    for (int i = 0; i < numParts; i++) {
        code[i] = nearestCenter(codebooks[i], getPart(values, i), distance);
    }
    return code;
}

vector<vector<float> > ProductQuantizer::buildLookupTable(const vector<float>& query) const {
    vector<vector<float> > table(numParts, vector<float>(numCentres));
    for (int i = 0; i < numParts; i++) {
        vector<float> part = getPart(query, i);
        for (int h = 0; h < numCentres; h++) {
            table[i][h] = squaredDistance(part, codebooks[i][h]);
        }
    }
    return table;
}

float ProductQuantizer::distance(const vector<vector<float> >& lookupTable, const vector<int>& code) {
    float sum = 0;
    for (int i = 0; i < (int)code.size(); i++) {
        sum += lookupTable[i][code[i]];
    }
    return sum;
}

int ProductQuantizer::getNumCentres() const {
    return numCentres;
}

vector<float> ProductQuantizer::getPart(const vector<float>& values, int part) const {
    int start = part * partSize;
    vector<float> result(partSize);
    for (int j = 0; j < partSize; j++) {
        result[j] = values[start + j];
    }
    return result;
}
