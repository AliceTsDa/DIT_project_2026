#pragma once

#include <string>
#include <vector>

#include "IvfFlatSearch.h"
#include "ProductQuantizer.h"

// Inverted File with Product Quantization (IVFPQ, course slides 48-49).
//
// build():  the IVF centroids and lists as in IVFFlat. For every vector x
//           the residual r(x) = x - c(x) (c(x) = its centroid); the residuals
//           train the Product Quantizer, and every vector is stored only as
//           the PQ code of its residual.
// search(): for each of the nprobe closest centroids c_j: residual of the
//           query r(q) = q - c_j, its lookup table, and the ADC of every
//           vector of list j. The topN smallest ADC are returned; the true
//           distance is never computed (no re-ranking, as in the slides).
class IvfPqSearch : public IvfFlatSearch {
public:
    // numClusters = 0 means ceil(sqrt(n)); numParts = M; numBits = nbits
    IvfPqSearch(int numClusters, int nprobe, int numParts, int numBits, int seed);

    std::string getName() const;
    void build(const std::vector<std::vector<float> >& vectors);
    std::vector<int> search(const std::vector<float>& query, int topN);

private:
    ProductQuantizer quantizer;
    std::vector<std::vector<int> > codes;  // codes[i] = PQ code of vector i
};
