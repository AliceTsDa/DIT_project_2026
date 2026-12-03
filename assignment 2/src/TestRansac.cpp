// test_ransac: a small separate test program for Ransac. Not part of the
// main program.
//
// Part 1 (synthetic, PASS / FAIL):
//   - the adaptive number of trials for known w
//   - degenerate samples: repeated point, collinear points, folded quad
//   - 200 matches made with the ground truth H of v_bird 1 -> 2 (noise
//     0.5 px) plus 300 random outliers: RANSAC finds the inliers and H
// Part 2 (real data): every relevant pair (I1 -> Ij, j = 2..6) of the
//   validation sequences: matches, final inliers, median error, corner
//   error against H_1_j, and the times. A summary with the valid and
//   accurate (< 5 px) rates, as in the assignment.
// Part 3 (distractors): v_bird/1 against 45 MIRFlickr images: how many
//   inliers a wrong image gets, and the RANSAC time when the adaptive
//   stop does not help.
//
// Usage (from the code/ folder): ./test_ransac
// Exits with 1 if a synthetic check fails.

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

#include <opencv2/imgcodecs.hpp>

#include "DescriptorSet.h"
#include "FeatureMatcher.h"
#include "Homography.h"
#include "Match.h"
#include "Ransac.h"
#include "RansacResult.h"
#include "Split.h"

using namespace std;

const string HP_PATH = "datasets/hpatches-sequences-release";
const string CACHE_DIR = "cache";
const double RHO = 0.8;
const double TAU = 3.0;
const int MAX_TRIALS = 2000;
const double CONFIDENCE = 0.99;
const double ACCURATE_PX = 5.0;

static void check(int& numFailed, const string& name, bool ok, const string& details) {
    printf("%s  %-52s %s\n", ok ? "PASS" : "FAIL", name.c_str(), details.c_str());
    if (!ok) {
        numFailed++;
    }
}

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

static Match makeMatch(double x, double y, double u, double v) {
    Match match;
    match.queryIndex = 0;
    match.imageIndex = 0;
    match.x = x;
    match.y = y;
    match.u = u;
    match.v = v;
    return match;
}

// ---------- Part 1 ----------

static void testAdaptiveTrials(int& numFailed) {
    // w = 0.5: log(0.01) / log(1 - 0.0625) = 71.4 -> 72
    int t = Ransac::adaptiveTrials(50, 100, 0.99, 2000);
    check(numFailed, "adaptive trials: w = 0.5 -> 72", t == 72, "got " + to_string(t));
    t = Ransac::adaptiveTrials(0, 100, 0.99, 2000);
    check(numFailed, "adaptive trials: w = 0 -> Tmax", t == 2000, "got " + to_string(t));
    t = Ransac::adaptiveTrials(100, 100, 0.99, 2000);
    check(numFailed, "adaptive trials: w = 1 -> stop (0)", t == 0, "got " + to_string(t));
    t = Ransac::adaptiveTrials(1, 1000, 0.99, 2000);
    check(numFailed, "adaptive trials: w = 0.001 -> Tmax", t == 2000, "got " + to_string(t));
}

static void testDegenerate(int& numFailed) {
    vector<int> sample(4);
    for (int i = 0; i < 4; i++) {
        sample[i] = i;
    }
    // a good square, mapped to a slightly larger square
    vector<Match> good;
    good.push_back(makeMatch(0, 0, 10, 10));
    good.push_back(makeMatch(100, 0, 120, 10));
    good.push_back(makeMatch(100, 100, 120, 120));
    good.push_back(makeMatch(0, 100, 10, 120));
    check(numFailed, "degenerate: good square is accepted", !Ransac::isDegenerateSample(good, sample), "");

    vector<Match> repeated = good;
    repeated[3] = makeMatch(100.3, 100.2, 10, 120);  // same place as point 2 in Q
    check(numFailed, "degenerate: repeated point", Ransac::isDegenerateSample(repeated, sample), "");

    vector<Match> collinear = good;
    collinear[3] = makeMatch(10, 120, 50, 50.3);  // on the line of points 0 and 2 in I
    check(numFailed, "degenerate: collinear points in I", Ransac::isDegenerateSample(collinear, sample), "");

    vector<Match> folded = good;
    folded[2].u = 10;  // swap the last two points in I: the quad is folded
    folded[2].v = 120;
    folded[3].u = 120;
    folded[3].v = 120;
    check(numFailed, "degenerate: folded quad", Ransac::isDegenerateSample(folded, sample), "");

    // 6 matches, but only 3 different points in I
    vector<Match> few = good;
    few[3] = makeMatch(0, 100, 120, 120);
    few.push_back(makeMatch(50, 50, 10, 10));
    few.push_back(makeMatch(60, 20, 120, 10));
    vector<int> all(6);
    for (int i = 0; i < 6; i++) {
        all[i] = i;
    }
    check(numFailed, "final inliers: only 3 different points in I",
          !Ransac::hasFourDistinctPoints(few, all), "");
    check(numFailed, "final inliers: 4 different points", Ransac::hasFourDistinctPoints(good, sample), "");

    vector<double> mirror(9, 0.0);
    mirror[0] = -1;  // u = -x: a mirrored image
    mirror[4] = 1;
    mirror[8] = 1;
    check(numFailed, "usable H: mirror is rejected", !isUsableHomography(mirror), "");
    vector<double> squeeze(9, 0.0);
    squeeze[0] = 1;
    squeeze[4] = 1e-5;  // the whole image becomes a line
    squeeze[8] = 1;
    check(numFailed, "usable H: almost singular is rejected", !isUsableHomography(squeeze), "");
    vector<double> zoom(9, 0.0);
    zoom[0] = 0.3;
    zoom[4] = 0.3;
    zoom[2] = 150;
    zoom[8] = 1;
    check(numFailed, "usable H: zoom out by 3 + shift is accepted", isUsableHomography(zoom), "");
}

static void testSyntheticRansac(int& numFailed, mt19937& generator) {
    vector<double> groundTruth;
    if (!readHomography(HP_PATH + "/v_bird/H_1_2", groundTruth)) {
        fprintf(stderr, "Error: cannot read the ground truth (run from the code/ folder)\n");
        exit(1);
    }
    uniform_real_distribution<double> xs(0, 1000), ys(0, 700);
    normal_distribution<double> noise(0.0, 0.5);
    vector<Match> matches;
    for (int i = 0; i < 200; i++) {
        double x = xs(generator), y = ys(generator), u, v;
        project(groundTruth, x, y, u, v);
        matches.push_back(makeMatch(x, y, u + noise(generator), v + noise(generator)));
    }
    for (int i = 0; i < 300; i++) {
        matches.push_back(makeMatch(xs(generator), ys(generator), xs(generator), ys(generator)));
    }
    // mix them, so the inliers are not the first 200
    shuffle(matches.begin(), matches.end(), generator);

    Ransac ransac(TAU, MAX_TRIALS, CONFIDENCE, true, generator);
    RansacResult result = ransac.run(matches);
    double error = 1e9;
    if (result.valid) {
        cornerError(result.h, groundTruth, 1000, 700, error);
    }
    vector<char> details(120);
    snprintf(details.data(), details.size(), "%d inliers, %d trials, corner error %.2f px",
             result.numInliers, result.numTrials, error);
    // about 200 true inliers; a few random outliers may also fall within tau
    check(numFailed, "RANSAC: 200 inliers + 300 outliers",
          result.valid && result.numInliers >= 190 && result.numInliers <= 215 && error < 1.0,
          details.data());
    check(numFailed, "RANSAC: adaptive stop before Tmax (w = 0.4 -> ~178)",
          result.numTrials < MAX_TRIALS, "trials " + to_string(result.numTrials));

    vector<Match> three(matches.begin(), matches.begin() + 3);
    check(numFailed, "RANSAC: 3 matches -> not valid", !ransac.run(three).valid, "");
}

// ---------- Parts 2 and 3 ----------

struct PairTimes {
    double matchMs;
    double ransacMs;
};

static RansacResult matchAndVerify(const DescriptorSet& query, const DescriptorSet& image,
                                   FeatureMatcher& matcher, Ransac& ransac, int& numMatches,
                                   PairTimes& times) {
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    vector<Match> matches = matcher.match(query, image, RHO);
    times.matchMs = millisecondsSince(start);
    numMatches = (int)matches.size();
    start = chrono::steady_clock::now();
    RansacResult result = ransac.run(matches);
    times.ransacMs = millisecondsSince(start);
    return result;
}

static void testRelevantPairs(mt19937& generator) {
    Split split("split.txt");
    const vector<string>& sequences = split.getSequences("validation");
    FeatureMatcher matcher;
    Ransac ransac(TAU, MAX_TRIALS, CONFIDENCE, true, generator);

    printf("\nRelevant pairs of the validation set (rho %g, tau %g, Tmax %d, p %g, adaptive)\n",
           RHO, TAU, MAX_TRIALS, CONFIDENCE);
    printf("%-22s %7s %8s %8s %10s %9s %8s %8s\n", "pair", "matches", "inliers", "median",
           "corner px", "trials", "match ms", "ransac ms");

    int numPairs = 0, numValid = 0, numAccurate = 0;
    double sumCorner = 0, sumMatchMs = 0, sumRansacMs = 0;
    int sumTrials = 0;
    for (int s = 0; s < (int)sequences.size(); s++) {
        const string& sequence = sequences[s];
        DescriptorSet query;
        query.load(CACHE_DIR + "/hpatches/" + sequence + "_1.bin");
        cv::Mat image1 = cv::imread(HP_PATH + "/" + sequence + "/1.ppm", cv::IMREAD_GRAYSCALE);
        if (query.getCount() == 0 || image1.empty()) {
            fprintf(stderr, "Error: cannot read %s/1\n", sequence.c_str());
            exit(1);
        }
        for (int j = 2; j <= 6; j++) {
            DescriptorSet image;
            vector<double> groundTruth;
            if (!image.load(CACHE_DIR + "/hpatches/" + sequence + "_" + to_string(j) + ".bin") ||
                !readHomography(HP_PATH + "/" + sequence + "/H_1_" + to_string(j), groundTruth)) {
                fprintf(stderr, "Error: cannot read %s/%d\n", sequence.c_str(), j);
                exit(1);
            }
            int numMatches;
            PairTimes times;
            RansacResult result = matchAndVerify(query, image, matcher, ransac, numMatches, times);

            numPairs++;
            sumMatchMs += times.matchMs;
            sumRansacMs += times.ransacMs;
            sumTrials += result.numTrials;
            string corner = "-";
            string median = "NA";
            if (result.valid) {
                numValid++;
                double error;
                if (cornerError(result.h, groundTruth, image1.cols, image1.rows, error)) {
                    sumCorner += error;
                    if (error < ACCURATE_PX) {
                        numAccurate++;
                    }
                    vector<char> text(30);
                    snprintf(text.data(), text.size(), "%.2f", error);
                    corner = text.data();
                }
                vector<char> text(30);
                snprintf(text.data(), text.size(), "%.2f", result.medianError);
                median = text.data();
            }
            string pair = sequence + " 1->" + to_string(j);
            printf("%-22s %7d %8d %8s %10s %9d %8.1f %8.1f\n", pair.c_str(), numMatches,
                   result.numInliers, median.c_str(), corner.c_str(), result.numTrials,
                   times.matchMs, times.ransacMs);
        }
    }
    printf("\nPairs: %d, valid: %d (%.1f%%), accurate < %g px: %d (%.1f%%)\n", numPairs, numValid,
           100.0 * numValid / numPairs, ACCURATE_PX, numAccurate, 100.0 * numAccurate / numPairs);
    if (numValid > 0) {
        printf("Mean corner error of the valid estimates: %.2f px\n", sumCorner / numValid);
    }
    printf("Per pair: matching %.1f ms, RANSAC %.1f ms, %.0f trials\n", sumMatchMs / numPairs,
           sumRansacMs / numPairs, (double)sumTrials / numPairs);
}

static void testDistractors(mt19937& generator) {
    DescriptorSet query;
    query.load(CACHE_DIR + "/hpatches/v_bird_1.bin");
    FeatureMatcher matcher;
    Ransac ransac(TAU, MAX_TRIALS, CONFIDENCE, true, generator);

    int numImages = 0, numValid = 0, maxInliers = 0;
    double sumInliers = 0, sumRansacMs = 0, sumTrials = 0;
    int mirIndex = 1;
    while (numImages < 45) {
        DescriptorSet image;
        string file = CACHE_DIR + "/mirflickr/im" + to_string(mirIndex) + ".bin";
        mirIndex++;
        if (!image.load(file) || image.getCount() == 0) {
            continue;
        }
        int numMatches;
        PairTimes times;
        RansacResult result = matchAndVerify(query, image, matcher, ransac, numMatches, times);
        numImages++;
        sumInliers += result.numInliers;
        sumRansacMs += times.ransacMs;
        sumTrials += result.numTrials;
        if (result.valid) {
            numValid++;
        }
        if (result.numInliers > maxInliers) {
            maxInliers = result.numInliers;
        }
    }
    printf("\nDistractors: v_bird/1 against %d MIRFlickr images\n", numImages);
    printf("  valid H: %d, inliers: mean %.1f, max %d\n", numValid, sumInliers / numImages,
           maxInliers);
    printf("  per image: RANSAC %.1f ms, %.0f trials\n", sumRansacMs / numImages,
           sumTrials / numImages);
}

int main() {
    int numFailed = 0;
    mt19937 generator(1);

    testAdaptiveTrials(numFailed);
    testDegenerate(numFailed);
    testSyntheticRansac(numFailed, generator);

    testRelevantPairs(generator);
    testDistractors(generator);

    printf("\n%d synthetic check(s) failed\n", numFailed);
    return numFailed == 0 ? 0 : 1;
}
