#include "Ransac.h"

#include <algorithm>
#include <cmath>

#include "Homography.h"

using namespace std;

Ransac::Ransac(double tau, int maxTrials, double confidence, bool adaptive, mt19937& generator)
    : tau(tau), maxTrials(maxTrials), confidence(confidence), adaptive(adaptive),
      generator(generator) {
}

RansacResult Ransac::run(const vector<Match>& matches) {
    RansacResult result;
    result.valid = false;
    result.numMatches = (int)matches.size();
    result.numInliers = 0;
    result.medianError = 0;
    result.numTrials = 0;
    result.numDegenerate = 0;
    result.refitUsed = false;

    int m = (int)matches.size();
    if (m < 4) {
        return result;
    }

    vector<int> bestInliers;
    double bestMedian = 0;
    vector<double> bestH;
    int limit = maxTrials;
    vector<int> sample(4);

    for (int trial = 0; trial < limit; trial++) {
        result.numTrials++;
        drawSample(m, sample);
        if (isDegenerateSample(matches, sample)) {
            result.numDegenerate++;
            continue;
        }
        vector<double> h;
        if (!fitHomography(matches, sample, h)) {
            continue;
        }
        vector<int> inliers;
        double median;
        findInliers(matches, h, inliers, median);

        bool better = (int)inliers.size() > (int)bestInliers.size() ||
                      ((int)inliers.size() == (int)bestInliers.size() && !inliers.empty() &&
                       median < bestMedian);
        if (better) {
            bestInliers = inliers;
            bestMedian = median;
            bestH = h;
            if (adaptive) {
                limit = adaptiveTrials((int)bestInliers.size(), m, confidence, maxTrials);
            }
        }
    }

    if ((int)bestInliers.size() < 4) {
        return result;
    }

    // refit on all inliers of the best hypothesis, then check all M again
    vector<double> finalH = bestH;
    vector<double> refitH;
    if (fitHomography(matches, bestInliers, refitH)) {
        finalH = refitH;
        result.refitUsed = true;
    }
    vector<int> finalInliers;
    double finalMedian;
    findInliers(matches, finalH, finalInliers, finalMedian);

    // the final inliers must contain 4 different points in each image:
    // many matches that all go to the same few keypoints are not a homography
    if ((int)finalInliers.size() < 4 || !hasFourDistinctPoints(matches, finalInliers)) {
        return result;
    }
    result.valid = true;
    result.h = finalH;
    result.numInliers = (int)finalInliers.size();
    result.medianError = finalMedian;
    result.inliers = finalInliers;
    return result;
}

void Ransac::drawSample(int numMatches, vector<int>& sample) {
    uniform_int_distribution<int> distribution(0, numMatches - 1);
    for (int i = 0; i < 4; i++) {
        bool repeated = true;
        while (repeated) {
            sample[i] = distribution(generator);
            repeated = false;
            for (int j = 0; j < i; j++) {
                if (sample[j] == sample[i]) {
                    repeated = true;
                }
            }
        }
    }
}

// Cross product (b - a) x (c - a): its sign is the orientation of the
// triangle a, b, c (counter-clockwise or clockwise)
static double cross(double ax, double ay, double bx, double by, double cx, double cy) {
    return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
}

static double distance(double ax, double ay, double bx, double by) {
    return sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by));
}

// Checks one image: px, py are the 4 points. Also gives the orientation of
// the 4 triangles (each one leaves out one point).
static bool isDegenerateQuad(const vector<double>& px, const vector<double>& py,
                             vector<double>& orientation) {
    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            if (distance(px[i], py[i], px[j], py[j]) < RANSAC_MIN_POINT_DISTANCE) {
                return true;  // repeated point
            }
        }
    }
    orientation.assign(4, 0.0);
    for (int skip = 0; skip < 4; skip++) {
        vector<int> t;
        for (int i = 0; i < 4; i++) {
            if (i != skip) {
                t.push_back(i);
            }
        }
        double c = cross(px[t[0]], py[t[0]], px[t[1]], py[t[1]], px[t[2]], py[t[2]]);
        double lengths = distance(px[t[0]], py[t[0]], px[t[1]], py[t[1]]) *
                         distance(px[t[0]], py[t[0]], px[t[2]], py[t[2]]);
        // |cross| = |b - a| * |c - a| * sin(angle at a)
        if (fabs(c) < RANSAC_MIN_SINE * lengths) {
            return true;  // (almost) collinear
        }
        orientation[skip] = c;
    }
    return false;
}

// True if among the points (px, py) of the given matches there are at least
// 4 that are pairwise at least RANSAC_MIN_POINT_DISTANCE apart. Keeps up to
// 4 such points and compares every other point only with them.
static bool fourDistinct(const vector<double>& px, const vector<double>& py) {
    vector<int> kept;
    for (int i = 0; i < (int)px.size() && (int)kept.size() < 4; i++) {
        bool isNew = true;
        for (int k = 0; k < (int)kept.size(); k++) {
            if (distance(px[i], py[i], px[kept[k]], py[kept[k]]) < RANSAC_MIN_POINT_DISTANCE) {
                isNew = false;
            }
        }
        if (isNew) {
            kept.push_back(i);
        }
    }
    return (int)kept.size() == 4;
}

bool Ransac::hasFourDistinctPoints(const vector<Match>& matches, const vector<int>& indices) {
    int n = (int)indices.size();
    vector<double> xs(n), ys(n), us(n), vs(n);
    for (int i = 0; i < n; i++) {
        const Match& match = matches[indices[i]];
        xs[i] = match.x;
        ys[i] = match.y;
        us[i] = match.u;
        vs[i] = match.v;
    }
    return fourDistinct(xs, ys) && fourDistinct(us, vs);
}

bool Ransac::isDegenerateSample(const vector<Match>& matches, const vector<int>& sample) {
    vector<double> xs(4), ys(4), us(4), vs(4);
    for (int i = 0; i < 4; i++) {
        const Match& match = matches[sample[i]];
        xs[i] = match.x;
        ys[i] = match.y;
        us[i] = match.u;
        vs[i] = match.v;
    }
    vector<double> orientationQ, orientationI;
    if (isDegenerateQuad(xs, ys, orientationQ) || isDegenerateQuad(us, vs, orientationI)) {
        return true;
    }
    // a homography of a plane seen from the front keeps the orientation
    // of every triangle; a sign change means a folded quad
    for (int i = 0; i < 4; i++) {
        if ((orientationQ[i] > 0) != (orientationI[i] > 0)) {
            return true;
        }
    }
    return false;
}

int Ransac::adaptiveTrials(int numInliers, int numMatches, double confidence, int maxTrials) {
    if (numInliers <= 0 || numMatches <= 0) {
        return maxTrials;  // w = 0: no information, keep Tmax
    }
    if (numInliers >= numMatches) {
        return 0;  // w = 1: every sample is all-inlier, stop now
    }
    double w = (double)numInliers / numMatches;
    // log1p(-x) = log(1 - x), accurate also when w^4 is tiny
    double denominator = log1p(-pow(w, 4));
    if (denominator >= 0) {
        return maxTrials;  // w^4 too small to change anything
    }
    double needed = ceil(log(1.0 - confidence) / denominator);
    if (needed >= maxTrials) {
        return maxTrials;
    }
    return (int)needed;
}

void Ransac::findInliers(const vector<Match>& matches, const vector<double>& h,
                         vector<int>& inliers, double& medianError) const {
    inliers.clear();
    vector<double> errors;
    for (int i = 0; i < (int)matches.size(); i++) {
        double error = reprojectionError(h, matches[i]);
        if (error < tau) {
            inliers.push_back(i);
            errors.push_back(error);
        }
    }
    medianError = 0;
    int n = (int)errors.size();
    if (n > 0) {
        sort(errors.begin(), errors.end());
        if (n % 2 == 1) {
            medianError = errors[n / 2];
        } else {
            medianError = (errors[n / 2 - 1] + errors[n / 2]) / 2.0;
        }
    }
}
