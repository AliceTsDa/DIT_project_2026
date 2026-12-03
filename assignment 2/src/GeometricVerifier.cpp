#include "GeometricVerifier.h"

#include <algorithm>
#include <chrono>

#include "Match.h"

using namespace std;

GeometricVerifier::GeometricVerifier(double rho, double tau, int maxTrials, double confidence,
                                     bool adaptive, int seed, MatchCache* cache)
    : rho(rho), seed(seed), cache(cache), generator(seed),
      ransac(tau, maxTrials, confidence, adaptive, generator) {
}

static double millisecondsSince(chrono::steady_clock::time_point start) {
    return chrono::duration<double, milli>(chrono::steady_clock::now() - start).count();
}

// True if cached neighbors fit this pair of images (a cache file of other
// keypoints is not used)
static bool fitsImages(const NearestNeighbors& neighbors, const DescriptorSet& query,
                       const DescriptorSet& image) {
    int n = (int)neighbors.bestIndex.size();
    if (image.getCount() < 2) {
        return n == 0;
    }
    if (n != query.getCount()) {
        return false;
    }
    for (int i = 0; i < n; i++) {
        if (neighbors.bestIndex[i] < 0 || neighbors.bestIndex[i] >= image.getCount()) {
            return false;
        }
    }
    return true;
}

NearestNeighbors GeometricVerifier::findNeighbors(const string& queryName, const string& imageName,
                                                  const DescriptorSet& query,
                                                  const DescriptorSet& image, double& timeMs,
                                                  bool& fromCache) {
    NearestNeighbors neighbors;
    if (cache != NULL && cache->load(queryName, imageName, neighbors, timeMs) &&
        fitsImages(neighbors, query, image)) {
        fromCache = true;
        return neighbors;
    }
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    neighbors = matcher.findNeighbors(query, image);
    timeMs = millisecondsSince(start);
    fromCache = false;
    if (cache != NULL) {
        cache->save(queryName, imageName, neighbors, timeMs);
    }
    return neighbors;
}

vector<VerifiedCandidate> GeometricVerifier::verify(int queryIndex, const string& queryName,
                                                    const DescriptorSet& query,
                                                    const vector<int>& candidates,
                                                    const vector<string>& candidateNames,
                                                    const vector<DescriptorSet>& candidateDescriptors) {
    vector<VerifiedCandidate> verified;
    for (int k = 0; k < (int)candidates.size(); k++) {
        VerifiedCandidate candidate;
        candidate.databaseIndex = candidates[k];
        candidate.originalRank = k;

        const DescriptorSet& image = candidateDescriptors[k];
        NearestNeighbors neighbors = findNeighbors(queryName, candidateNames[k], query, image,
                                                   candidate.matchTimeMs,
                                                   candidate.matchesFromCache);

        chrono::steady_clock::time_point start = chrono::steady_clock::now();
        vector<Match> matches = FeatureMatcher::ratioTest(query, image, neighbors, rho);
        // own random stream for every (query, candidate)
        seed_seq sequence{seed, queryIndex, k};
        generator.seed(sequence);
        candidate.numMatches = (int)matches.size();
        candidate.ransac = ransac.run(matches);
        candidate.ransacTimeMs = millisecondsSince(start);

        verified.push_back(candidate);
    }
    return verified;
}

// Inliers used for the ranking: 0 without a valid homography
static int rankingInliers(const VerifiedCandidate& c) {
    return c.ransac.valid ? c.ransac.numInliers : 0;
}

// a before b in the ranking by inliers
static bool compareByInliers(const VerifiedCandidate& a, const VerifiedCandidate& b) {
    int inliersA = rankingInliers(a);
    int inliersB = rankingInliers(b);
    if (inliersA != inliersB) {
        return inliersA > inliersB;
    }
    if (inliersA > 0 && a.ransac.medianError != b.ransac.medianError) {
        return a.ransac.medianError < b.ransac.medianError;
    }
    return a.originalRank < b.originalRank;
}

// a before b in the ranking by matches
static bool compareByMatches(const VerifiedCandidate& a, const VerifiedCandidate& b) {
    if (a.numMatches != b.numMatches) {
        return a.numMatches > b.numMatches;
    }
    return a.originalRank < b.originalRank;
}

static vector<int> databaseIndices(const vector<VerifiedCandidate>& sorted) {
    vector<int> result;
    for (int k = 0; k < (int)sorted.size(); k++) {
        result.push_back(sorted[k].databaseIndex);
    }
    return result;
}

vector<VerifiedCandidate> GeometricVerifier::sortByInliers(const vector<VerifiedCandidate>& verified) {
    vector<VerifiedCandidate> sorted = verified;
    sort(sorted.begin(), sorted.end(), compareByInliers);
    return sorted;
}

vector<int> GeometricVerifier::rankByInliers(const vector<VerifiedCandidate>& verified) {
    return databaseIndices(sortByInliers(verified));
}

vector<int> GeometricVerifier::rankByMatches(const vector<VerifiedCandidate>& verified) {
    vector<VerifiedCandidate> sorted = verified;
    sort(sorted.begin(), sorted.end(), compareByMatches);
    return databaseIndices(sorted);
}
