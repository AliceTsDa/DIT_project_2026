#include "GroundTruth.h"

#include <cstdio>
#include <cstdlib>

using namespace std;

GroundTruth::GroundTruth(const string& hpPath, const vector<string>& sequences) {
    for (int s = 0; s < (int)sequences.size(); s++) {
        vector<vector<double> > list;
        for (int j = 2; j <= 6; j++) {
            vector<double> h;
            readFile(hpPath + "/" + sequences[s] + "/H_1_" + to_string(j), h);
            list.push_back(h);
        }
        homographies[sequences[s]] = list;
    }
}

const vector<double>& GroundTruth::get(const string& sequence, int j) const {
    map<string, vector<vector<double> > >::const_iterator it = homographies.find(sequence);
    if (it == homographies.end() || j < 2 || j > 6) {
        fprintf(stderr, "Error: no ground truth homography for %s 1->%d\n", sequence.c_str(), j);
        exit(1);
    }
    return it->second[j - 2];
}

void GroundTruth::readFile(const string& fileName, vector<double>& h) {
    FILE* file = fopen(fileName.c_str(), "r");
    if (file == NULL) {
        fprintf(stderr, "Error: cannot read %s\n", fileName.c_str());
        exit(1);
    }
    h.assign(9, 0.0);
    for (int i = 0; i < 9; i++) {
        if (fscanf(file, "%lf", &h[i]) != 1) {
            fprintf(stderr, "Error: %s must contain 9 numbers\n", fileName.c_str());
            exit(1);
        }
    }
    fclose(file);
}
