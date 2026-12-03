#pragma once

#include <map>
#include <string>
#include <vector>

// The ground truth homographies of HPatches: for a sequence, H_1_j maps
// image 1 to image j (j = 2..6), read from <hp>/<sequence>/H_1_<j>
// (3 lines of 3 numbers). Used only for the evaluation, never for the search.
class GroundTruth {
public:
    // Reads H_1_2 ... H_1_6 of every given sequence. Exits on any error.
    GroundTruth(const std::string& hpPath, const std::vector<std::string>& sequences);

    // H_1_j of the sequence (9 values, row-major)
    const std::vector<double>& get(const std::string& sequence, int j) const;

private:
    // sequence -> [H_1_2, H_1_3, H_1_4, H_1_5, H_1_6]
    std::map<std::string, std::vector<std::vector<double> > > homographies;

    static void readFile(const std::string& fileName, std::vector<double>& h);
};
