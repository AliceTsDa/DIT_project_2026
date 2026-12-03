// test_matcher: a small separate test program for FeatureMatcher.
// Not part of the main program.
//
// Matches image 1 of an HPatches sequence (the query) against images 2..6
// of the same sequence and against the first MIRFlickr images, so that
// there are 50 candidates as with C = 50. For every pair it prints:
//   - the number of descriptors and accepted matches (rho = 0.8)
//   - whether the fast matcher (early stop) gives exactly the same matches
//     as the simple one
//   - for the relevant images: how many matches agree with the ground truth
//     homography H_1_j (reprojection error < 3 px). This also checks that
//     the keypoint positions and H_1_j use the same pixel coordinates.
// At the end: total matching time of the query and how much the early stop saved.
//
// Usage (from the code/ folder): ./test_matcher [sequence]   (default v_bird)

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "DescriptorSet.h"
#include "FeatureMatcher.h"
#include "Homography.h"
#include "Match.h"

using namespace std;

const string HP_PATH = "datasets/hpatches-sequences-release";
const string CACHE_DIR = "cache";
const double RHO = 0.8;
const double TAU = 3.0;
const int NUM_CANDIDATES = 50;

static double millisecondsSince(chrono::steady_clock::time_point start) {
    return chrono::duration<double>(chrono::steady_clock::now() - start).count() * 1000.0;
}

static bool readHomography(const string& fileName, vector<double>& h) {
    FILE* file = fopen(fileName.c_str(), "r");
    if (file == NULL) {
        return false;
    }
    h.assign(9, 0.0);
    bool ok = true;
    for (int i = 0; i < 9 && ok; i++) {
        ok = fscanf(file, "%lf", &h[i]) == 1;
    }
    fclose(file);
    return ok;
}

static bool sameMatches(const vector<Match>& a, const vector<Match>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (int i = 0; i < (int)a.size(); i++) {
        if (a[i].queryIndex != b[i].queryIndex || a[i].imageIndex != b[i].imageIndex) {
            return false;
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    string sequence = "v_bird";
    if (argc > 1) {
        sequence = argv[1];
    }

    DescriptorSet query;
    if (!query.load(CACHE_DIR + "/hpatches/" + sequence + "_1.bin")) {
        fprintf(stderr, "Error: no cache file for %s/1 (run from the code/ folder)\n",
                sequence.c_str());
        return 1;
    }
    printf("Query %s/1: %d descriptors, rho = %g\n\n", sequence.c_str(), query.getCount(), RHO);
    printf("%-14s %8s %8s %6s %18s %8s\n", "image", "descr", "matches", "same", "agree with GT", "ms");

    FeatureMatcher matcher;
    double totalMs = 0;
    int numPairs = 0;
    bool allSame = true;
    int mirIndex = 1;

    while (numPairs < NUM_CANDIDATES) {
        // first images 2..6 of the sequence, then MIRFlickr im1, im2, ...
        string name, cacheFile;
        bool relevant = numPairs < 5;
        if (relevant) {
            name = sequence + "/" + to_string(numPairs + 2);
            cacheFile = CACHE_DIR + "/hpatches/" + sequence + "_" + to_string(numPairs + 2) + ".bin";
        } else {
            name = "im" + to_string(mirIndex) + ".jpg";
            cacheFile = CACHE_DIR + "/mirflickr/im" + to_string(mirIndex) + ".bin";
            mirIndex++;
        }
        DescriptorSet image;
        if (!image.load(cacheFile) || image.getCount() == 0) {
            if (relevant) {
                fprintf(stderr, "Error: cannot read %s\n", cacheFile.c_str());
                return 1;
            }
            continue;  // MIRFlickr image without descriptors
        }

        chrono::steady_clock::time_point start = chrono::steady_clock::now();
        vector<Match> matches = matcher.match(query, image, RHO);
        double ms = millisecondsSince(start);
        totalMs += ms;
        numPairs++;

        // the simple matcher is checked only on some pairs (it is slow)
        string same = "-";
        if (relevant || numPairs <= 10) {
            bool equal = sameMatches(matches, matcher.matchSimple(query, image, RHO));
            same = equal ? "yes" : "NO";
            allSame = allSame && equal;
        }

        string agree = "-";
        if (relevant) {
            vector<double> h;
            string gtFile = HP_PATH + "/" + sequence + "/H_1_" + to_string(numPairs + 1);
            if (!readHomography(gtFile, h)) {
                fprintf(stderr, "Error: cannot read %s\n", gtFile.c_str());
                return 1;
            }
            int good = 0;
            for (int i = 0; i < (int)matches.size(); i++) {
                if (reprojectionError(h, matches[i]) < TAU) {
                    good++;
                }
            }
            vector<char> text(50);
            snprintf(text.data(), text.size(), "%d (%.0f%%)", good,
                     matches.empty() ? 0.0 : 100.0 * good / matches.size());
            agree = text.data();
        }

        if (relevant || numPairs <= 10 || numPairs == NUM_CANDIDATES) {
            printf("%-14s %8d %8d %6s %18s %8.1f\n", name.c_str(), image.getCount(),
                   (int)matches.size(), same.c_str(), agree.c_str(), ms);
        } else if (numPairs == 11) {
            printf("%-14s\n", "...");
        }
    }

    // only the fast matcher's own calls count here: the simple matcher also
    // adds to the counters, so they are a little mixed; good enough to see
    // the effect
    printf("\nMatching time for %d candidates: %.0f ms (%.1f ms per pair)\n",
           numPairs, totalMs, totalMs / numPairs);
    printf("Early stop: %.1f%% of the distance computations stopped early\n",
           100.0 * matcher.getNumStoppedEarly() / matcher.getNumDistances());
    printf("Fast and simple matcher give the same matches: %s\n", allSame ? "yes" : "NO");
    return allSame ? 0 : 1;
}
