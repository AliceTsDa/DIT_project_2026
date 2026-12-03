#pragma once

#include <vector>

// Product Quantization (course slides 48-49).
//
// A vector of dimension K is split into M parts of K/M values:
//   r = [r_1 | r_2 | ... | r_M]
// For every part i there is a codebook: s = 2^nbits centres c_{i,1..s},
// found with k-means on part i of the training vectors. A vector is then
// stored only as its M codebook indices (its "code"):
//   code_i(r) = index of the centre of codebook i nearest to r_i.
//
// Distances to a query part are put in a lookup table once per query:
//   LUT[i][h] = || r_i(q) - c_{i,h} ||^2
// and the (squared) Asymmetric Distance Computation of a stored code is
//   ADC(q, x) = sum over i of LUT[i][code_i(x)].
class ProductQuantizer {
public:
    // k-means of the codebooks is not cached, so keep it short (as for IVF)
    static const int CODEBOOK_ITERATIONS = 25;

    // numParts = M (must divide the dimension), numBits = nbits
    ProductQuantizer(int numParts, int numBits, int seed);

    // Trains the M codebooks on the given vectors (the IVF residuals)
    void train(const std::vector<std::vector<float> >& vectors);

    // The M codebook indices of a vector
    std::vector<int> encode(const std::vector<float>& values) const;

    // LUT[i][h] for a query vector (M rows, s columns)
    std::vector<std::vector<float> > buildLookupTable(const std::vector<float>& query) const;

    // ADC: sum of LUT[i][code[i]]
    static float distance(const std::vector<std::vector<float> >& lookupTable,
                          const std::vector<int>& code);

    int getNumCentres() const;  // s = 2^nbits

private:
    int numParts;    // M
    int numCentres;  // s
    int partSize;    // K / M
    int seed;

    // codebooks[i][h] = centre h of part i (partSize values)
    std::vector<std::vector<std::vector<float> > > codebooks;

    // Part "part" of a vector: values part*partSize ... part*partSize + partSize - 1
    std::vector<float> getPart(const std::vector<float>& values, int part) const;
};
