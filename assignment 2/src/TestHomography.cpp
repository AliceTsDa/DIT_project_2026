// test_homography: a small separate test program for our own SVD and the
// normalized DLT (MatrixUtils, Homography). Not part of the main program.
//
// Checks:
//   1. SVD of a matrix with known singular values (3, 2, 1)
//   2. SVD of a random 20 x 9 matrix: V orthogonal, ||A v_i|| = s_i
//   3. SVD of a random 8 x 9 matrix (like a RANSAC sample): a null vector
//   4. DLT from exact points made with the ground truth H of v_bird 1 -> 2
//      (4 points and 50 points): the same H comes back
//   5. DLT from 200 points with Gaussian noise (0.5 px): small corner error,
//      and 10000 fits from 4 random exact points (as in RANSAC)
//   6. Cases that must fail: coinciding points, non-finite values, too few
//
// Usage (from the code/ folder): ./test_homography
// Prints PASS / FAIL per check, exits with 1 if any check fails.

#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "Homography.h"
#include "Match.h"
#include "MatrixUtils.h"

using namespace std;

const string GT_FILE = "datasets/hpatches-sequences-release/v_bird/H_1_2";

// v_bird/1.ppm is about this size; only used to place the test points
const int WIDTH = 1000;
const int HEIGHT = 700;

static void check(int& numFailed, const string& name, bool ok, const string& details) {
    printf("%s  %-55s %s\n", ok ? "PASS" : "FAIL", name.c_str(), details.c_str());
    if (!ok) {
        numFailed++;
    }
}

static string format(const char* text, double value) {
    vector<char> buffer(100);
    snprintf(buffer.data(), buffer.size(), text, value);
    return string(buffer.data());
}

// ||A x|| for A of size rows x cols
static double normOfProduct(const vector<double>& a, int rows, int cols, const vector<double>& x) {
    double sum = 0;
    for (int r = 0; r < rows; r++) {
        double value = 0;
        for (int c = 0; c < cols; c++) {
            value += a[r * cols + c] * x[c];
        }
        sum += value * value;
    }
    return sqrt(sum);
}

static vector<double> randomMatrix(int rows, int cols, mt19937& generator) {
    uniform_real_distribution<double> distribution(-1.0, 1.0);
    vector<double> a(rows * cols);
    for (int i = 0; i < rows * cols; i++) {
        a[i] = distribution(generator);
    }
    return a;
}

static void testKnownSingularValues(int& numFailed) {
    // A = [diag(3, 2, 1); 0 0 0] * R, R a rotation. Then A = U S V^T with
    // V^T = R, so the singular values are 3, 2, 1 and the smallest right
    // singular vector is row 3 of R.
    double angle = 0.7;
    vector<double> rx(9, 0.0), rz(9, 0.0);
    rx[0] = 1;
    rx[4] = cos(angle); rx[5] = -sin(angle);
    rx[7] = sin(angle); rx[8] = cos(angle);
    rz[0] = cos(angle); rz[1] = -sin(angle);
    rz[3] = sin(angle); rz[4] = cos(angle);
    rz[8] = 1;
    vector<double> r = multiply3x3(rx, rz);

    vector<double> a(4 * 3, 0.0);
    vector<double> diagonal(3);
    diagonal[0] = 3;
    diagonal[1] = 2;
    diagonal[2] = 1;
    for (int i = 0; i < 3; i++) {
        for (int c = 0; c < 3; c++) {
            a[i * 3 + c] = diagonal[i] * r[i * 3 + c];
        }
    }

    vector<double> singularValues, v;
    bool ok = jacobiSvd(a, 4, 3, singularValues, v);
    double largestError = 0;
    if (ok) {
        // each of 3, 2, 1 must be one of the singular values
        for (int i = 0; i < 3; i++) {
            double closest = 1e9;
            for (int j = 0; j < 3; j++) {
                closest = fmin(closest, fabs(singularValues[j] - diagonal[i]));
            }
            largestError = fmax(largestError, closest);
        }
    }
    check(numFailed, "SVD: singular values 3, 2, 1", ok && largestError < 1e-12,
          format("max error %.2e", largestError));

    vector<double> h;
    ok = smallestRightSingularVector(a, 4, 3, h);
    double dot = 0;
    if (ok) {
        for (int c = 0; c < 3; c++) {
            dot += h[c] * r[2 * 3 + c];
        }
    }
    check(numFailed, "SVD: smallest right singular vector = row 3 of R", ok && fabs(fabs(dot) - 1) < 1e-12,
          format("|dot| - 1 = %.2e", fabs(dot) - 1));
}

static void testRandomSvd(int& numFailed, mt19937& generator) {
    int rows = 20, cols = 9;
    vector<double> a = randomMatrix(rows, cols, generator);
    vector<double> singularValues, v;
    bool ok = jacobiSvd(a, rows, cols, singularValues, v);

    double orthogonalityError = 0;
    double productError = 0;
    if (ok) {
        for (int i = 0; i < cols; i++) {
            vector<double> column(cols);
            for (int r = 0; r < cols; r++) {
                column[r] = v[r * cols + i];
            }
            productError = fmax(productError,
                                fabs(normOfProduct(a, rows, cols, column) - singularValues[i]));
            for (int j = 0; j < cols; j++) {
                double dot = 0;
                for (int r = 0; r < cols; r++) {
                    dot += v[r * cols + i] * v[r * cols + j];
                }
                orthogonalityError = fmax(orthogonalityError, fabs(dot - (i == j ? 1.0 : 0.0)));
            }
        }
    }
    check(numFailed, "SVD 20x9: V^T V = I", ok && orthogonalityError < 1e-12,
          format("max error %.2e", orthogonalityError));
    check(numFailed, "SVD 20x9: ||A v_i|| = s_i", ok && productError < 1e-12,
          format("max error %.2e", productError));
}

static void testNullVector(int& numFailed, mt19937& generator) {
    vector<double> a = randomMatrix(8, 9, generator);
    vector<double> h;
    bool ok = smallestRightSingularVector(a, 8, 9, h);
    double residual = ok ? normOfProduct(a, 8, 9, h) : 1e9;
    check(numFailed, "SVD 8x9: ||A h|| = 0 for the null vector", ok && residual < 1e-12,
          format("||A h|| = %.2e", residual));
}

static bool readGroundTruth(vector<double>& h) {
    FILE* file = fopen(GT_FILE.c_str(), "r");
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

// n matches: random points of image 1 and their projection by H plus
// Gaussian noise
static vector<Match> makeMatches(const vector<double>& h, int n, double noise,
                                 mt19937& generator) {
    uniform_real_distribution<double> xDistribution(0, WIDTH);
    uniform_real_distribution<double> yDistribution(0, HEIGHT);
    normal_distribution<double> noiseDistribution(0.0, noise > 0 ? noise : 1.0);
    vector<Match> matches;
    for (int i = 0; i < n; i++) {
        Match match;
        match.queryIndex = i;
        match.imageIndex = i;
        match.x = xDistribution(generator);
        match.y = yDistribution(generator);
        project(h, match.x, match.y, match.u, match.v);
        if (noise > 0) {
            match.u += noiseDistribution(generator);
            match.v += noiseDistribution(generator);
        }
        matches.push_back(match);
    }
    return matches;
}

static vector<int> allIndices(int n) {
    vector<int> indices(n);
    for (int i = 0; i < n; i++) {
        indices[i] = i;
    }
    return indices;
}

static void testDlt(int& numFailed, const vector<double>& groundTruth, int n, double noise, double maxCornerError,
                    mt19937& generator) {
    vector<Match> matches = makeMatches(groundTruth, n, noise, generator);
    vector<double> h;
    bool ok = fitHomography(matches, allIndices(n), h);
    double error = 1e9;
    if (ok) {
        ok = cornerError(h, groundTruth, WIDTH, HEIGHT, error);
    }
    vector<char> name(100);
    snprintf(name.data(), name.size(), "DLT v_bird 1->2: %d points, noise %.1f px", n, noise);
    check(numFailed, name.data(), ok && error < maxCornerError, format("corner error %.2e px", error));
}

// Like RANSAC: many fits from 4 random exact points, all must succeed
static void testManyMinimalFits(int& numFailed, const vector<double>& groundTruth, int numFits,
                                mt19937& generator) {
    int numOk = 0;
    double worstError = 0;
    for (int i = 0; i < numFits; i++) {
        vector<Match> matches = makeMatches(groundTruth, 4, 0.0, generator);
        vector<double> h;
        double error;
        if (fitHomography(matches, allIndices(4), h) &&
            cornerError(h, groundTruth, WIDTH, HEIGHT, error)) {
            numOk++;
            worstError = fmax(worstError, error);
        }
    }
    vector<char> details(100);
    snprintf(details.data(), details.size(), "%d / %d fitted, worst corner error %.2e px",
             numOk, numFits, worstError);
    check(numFailed, "DLT v_bird 1->2: many random 4-point fits", numOk == numFits && worstError < 1e-3,
          details.data());
}

static void testFailures(int& numFailed, const vector<double>& groundTruth, mt19937& generator) {
    vector<double> h;

    vector<Match> same = makeMatches(groundTruth, 4, 0.0, generator);
    for (int i = 1; i < 4; i++) {
        same[i] = same[0];
    }
    check(numFailed, "DLT fails: 4 coinciding points", !fitHomography(same, allIndices(4), h), "");

    vector<Match> bad = makeMatches(groundTruth, 4, 0.0, generator);
    bad[2].u = NAN;
    check(numFailed, "DLT fails: a NaN coordinate", !fitHomography(bad, allIndices(4), h), "");

    vector<Match> few = makeMatches(groundTruth, 3, 0.0, generator);
    check(numFailed, "DLT fails: only 3 matches", !fitHomography(few, allIndices(3), h), "");

    vector<double> singular(9, 0.0);
    singular[0] = 1;
    singular[4] = 1;  // third row 0: not invertible
    vector<double> unused;
    check(numFailed, "invert3x3 fails: singular matrix", !invert3x3(singular, unused), "");

    double u, v;
    vector<double> toInfinity(9, 0.0);
    toInfinity[0] = 1;
    toInfinity[4] = 1;
    toInfinity[6] = 1;  // c = x, so (0, 5) maps to infinity
    check(numFailed, "project fails: denominator 0", !project(toInfinity, 0, 5, u, v), "");
}

int main() {
    int numFailed = 0;
    mt19937 generator(1);

    testKnownSingularValues(numFailed);
    testRandomSvd(numFailed, generator);
    testNullVector(numFailed, generator);

    vector<double> groundTruth;
    if (!readGroundTruth(groundTruth)) {
        fprintf(stderr, "Error: cannot read %s (run from the code/ folder)\n", GT_FILE.c_str());
        return 1;
    }
    testDlt(numFailed, groundTruth, 4, 0.0, 1e-6, generator);
    testDlt(numFailed, groundTruth, 50, 0.0, 1e-6, generator);
    testDlt(numFailed, groundTruth, 200, 0.5, 1.0, generator);
    testManyMinimalFits(numFailed, groundTruth, 10000, generator);
    testFailures(numFailed, groundTruth, generator);

    printf("\n%d check(s) failed\n", numFailed);
    return numFailed == 0 ? 0 : 1;
}
