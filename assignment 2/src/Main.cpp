// Geometric verification and re-ranking with SIFT and RANSAC (assignment 2).
// Reads the parameters and the split, builds (or loads) the vocabulary, the
// queries and the database of image vectors, and builds the index of the
// chosen search method (all as in assignment 1). Then for every query:
//   1. the search method gives the top C candidates (timed: candidate time)
//   2. the SIFT keypoints of the query and the candidates are loaded from
//      the cache (not timed)
//   3. SIFT matching, RANSAC and the re-ranking (timed: verification time)
// SIFT descriptors, vocabulary and vectors are all cached. Optionally also
// the nearest neighbors of the matching (-matchcache 1), and several values
// of C from one run (-Clist 20,50,100).

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "BowEncoder.h"
#include "DescriptorCache.h"
#include "DescriptorSet.h"
#include "Evaluator.h"
#include "ExactSearch.h"
#include "GeometricVerifier.h"
#include "GroundTruth.h"
#include "HomographyEvaluator.h"
#include "HypercubeSearch.h"
#include "IvfFlatSearch.h"
#include "IvfPqSearch.h"
#include "LshSearch.h"
#include "MatchCache.h"
#include "ImageDatabase.h"
#include "MetricsSummary.h"
#include "Parameters.h"
#include "ResultWriter.h"
#include "SearchMethod.h"
#include "Split.h"
#include "VectorCache.h"
#include "VerifiedCandidate.h"
#include "Vocabulary.h"

using namespace std;

static double secondsSince(chrono::steady_clock::time_point start) {
    return chrono::duration<double>(chrono::steady_clock::now() - start).count();
}

// Smallest, largest and average cluster, and how many are empty
static void printClusterSizes(const vector<int>& sizes) {
    int smallest = sizes[0];
    int largest = sizes[0];
    int empty = 0;
    long total = 0;
    for (const auto& size : sizes) {
        if (size < smallest) {
            smallest = size;
        }
        if (size > largest) {
            largest = size;
        }
        if (size == 0) {
            empty++;
        }
        total += size;
    }
    printf("  cluster sizes: min %d, max %d, avg %.1f, empty %d\n",
           smallest, largest, (double)total / sizes.size(), empty);
}

// Checks that every vector has values >= 0 that sum to 1, and prints how
// many of its K values are non-zero (how many different visual words).
static void checkVectors(const string& name, const vector<vector<float> >& vectors) {
    double worstSumError = 0;
    int negative = 0;
    long nonZero = 0;
    int minNonZero = 0;
    int maxNonZero = 0;

    for (int i = 0; i < (int)vectors.size(); i++) {
        double sum = 0;
        int count = 0;
        for (const auto& value : vectors[i]) {
            sum += value;
            if (value < 0) {
                negative++;
            }
            if (value > 0) {
                count++;
            }
        }
        if (fabs(sum - 1.0) > worstSumError) {
            worstSumError = fabs(sum - 1.0);
        }
        if (i == 0 || count < minNonZero) {
            minNonZero = count;
        }
        if (i == 0 || count > maxNonZero) {
            maxNonZero = count;
        }
        nonZero += count;
    }

    printf("  %-9s %6d vectors: |sum - 1| <= %.1e, negative values %d, non-zero words avg %.1f (min %d, max %d)\n",
           name.c_str(), (int)vectors.size(), worstSumError, negative,
           (double)nonZero / vectors.size(), minNonZero, maxNonZero);
}

// SIFT keypoints of an image from the cache (extracted if missing).
// Exits on error.
static void loadKeypoints(DescriptorCache& cache, const string& cacheName, const string& imagePath,
                          DescriptorSet& result) {
    if (!cache.getDescriptors(cacheName, imagePath, result)) {
        fprintf(stderr, "Error: cannot read image %s\n", imagePath.c_str());
        exit(1);
    }
}

// How many of the first n results are relevant to query q
static int countRelevant(const ImageDatabase& database, int q, const vector<int>& ranking, int n) {
    int count = 0;
    for (int i = 0; i < n && i < (int)ranking.size(); i++) {
        if (database.isRelevant(q, ranking[i])) {
            count++;
        }
    }
    return count;
}

// Creates the search method chosen on the command line
static SearchMethod* createMethod(const Parameters& params) {
    if (params.method == "exact") {
        return new ExactSearch();
    }
    if (params.method == "lsh") {
        return new LshSearch(params.lshK, params.lshL, params.lshW, params.lshMaxCandidates, params.seed);
    }
    if (params.method == "hypercube") {
        return new HypercubeSearch(params.cubeDim, params.cubeW, params.cubeMaxCandidates,
                                   params.cubeProbes, params.seed);
    }
    if (params.method == "ivfflat") {
        return new IvfFlatSearch(params.ivfClusters, params.ivfProbe, params.seed);
    }
    if (params.method == "ivfpq") {
        return new IvfPqSearch(params.ivfClusters, params.ivfProbe, params.pqM, params.pqBits, params.seed);
    }
    fprintf(stderr, "Error: unknown method -%s\n", params.method.c_str());
    exit(1);
}

static void printSummaryHeader() {
    printf("  %-13s %7s %10s %10s %8s %10s %12s\n",
           "group", "queries", "Recall@5", "Recall@10", "mAP@10", "time (ms)", "< 10 results");
}

static void printSummary(const string& group, const MetricsSummary& summary) {
    printf("  %-13s %7d %10.4f %10.4f %8.4f %10.4f %12d\n",
           group.c_str(), summary.numQueries, summary.meanRecall5, summary.meanRecall10,
           summary.map10, summary.averageTimeMs, summary.fewerThan10);
}

// The three group lines of one ranking
static void printSummaries(const string& title, const Evaluator& evaluator) {
    printf("\n%s\n", title.c_str());
    printSummaryHeader();
    printSummary("all", evaluator.getSummary("all"));
    printSummary("illumination", evaluator.getSummary("illumination"));
    printSummary("viewpoint", evaluator.getSummary("viewpoint"));
}

// True if "list" is the start of "longer"
static bool isPrefix(const vector<int>& list, const vector<int>& longer) {
    if (list.size() > longer.size()) {
        return false;
    }
    for (int i = 0; i < (int)list.size(); i++) {
        if (list[i] != longer[i]) {
            return false;
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        Parameters::printUsage(argv[0]);
        return 1;
    }

    Parameters params;
    params.parse(argc, argv);
    params.print();

    // Created first, so a method that is not available stops the program
    // before the (possibly long) loading of the data
    SearchMethod* method = createMethod(params);

    Split split(params.splitFile);
    DescriptorCache descriptorCache(params.cacheDir);

    // Visual vocabulary: K centers from the training descriptors
    printf("\nVocabulary (K = %d, S = %d, seed = %d):\n",
           params.vocabSize, params.maxSiftPerImage, params.seed);
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    Vocabulary vocabulary;
    vocabulary.loadOrBuild(params, split, descriptorCache);
    printf("  %d centers, time %.1f s\n", vocabulary.getSize(), secondsSince(start));
    if (!vocabulary.wasLoadedFromCache()) {
        printClusterSizes(vocabulary.getClusterSizes());
    }

    // Queries and database of image vectors
    printf("\nImage vectors (set %s, D = %d):\n", params.querySet.c_str(), params.numMirflickr);
    start = chrono::steady_clock::now();
    BowEncoder encoder(vocabulary);
    VectorCache vectorCache(params, descriptorCache, encoder);
    ImageDatabase database;
    database.build(params, split, vectorCache);

    printf("  queries:  %d\n", database.getNumQueries());
    printf("  database: %d images (%d HPatches + %d MIRFlickr)\n",
           database.getSize(), database.getNumHpatches(), database.getNumMirflickr());
    printf("  MIRFlickr images skipped (no descriptors): %d\n",
           (int)database.getSkippedMirflickr().size());
    printf("  vectors read from cache: %d, computed now: %d, time %.1f s\n",
           vectorCache.getNumFromCache(), vectorCache.getNumComputed(), secondsSince(start));

    vector<vector<float> > queryVectors;
    for (int q = 0; q < database.getNumQueries(); q++) {
        queryVectors.push_back(database.getQueryVector(q));
    }
    checkVectors("queries", queryVectors);
    checkVectors("database", database.getVectors());

    // Index of the chosen method (not part of the query time)
    printf("\n%s:\n", method->getName().c_str());
    start = chrono::steady_clock::now();
    method->build(database.getVectors());
    printf("  index built in %.2f s\n", secondsSince(start));

    // Queries. With -Clist, one run verifies the largest C, and every
    // smaller C uses the first C of these candidates (the same results as
    // a run with that C, see GeometricVerifier).
    vector<int> counts = params.getCandidateCounts();
    int numC = (int)counts.size();
    MatchCache* matchCache = NULL;
    if (params.matchCache == 1) {
        // temporary files named after the output file, which differs
        // between runs at the same time
        string outputName = params.outputFile.substr(params.outputFile.rfind('/') + 1);
        matchCache = new MatchCache(params.cacheDir, outputName);
    }
    GeometricVerifier verifier(params.rho, params.tau, params.maxTrials, params.confidence,
                               params.adaptive == 1, params.seed, matchCache);

    // Results for every C: counts[i] uses before[i], byMatches[i], after[i]
    vector<Evaluator> before;     // ranking of the search method
    vector<Evaluator> byMatches;  // re-ranked by the number of matches
    vector<Evaluator> after;      // re-ranked by RANSAC inliers
    for (int i = 0; i < numC; i++) {
        before.push_back(Evaluator(database));
        byMatches.push_back(Evaluator(database));
        after.push_back(Evaluator(database));
    }
    // Ground truth homographies of the query set (only for the evaluation)
    GroundTruth groundTruth(params.hpPath, split.getSequences(params.querySet));
    vector<HomographyEvaluator> homographies;
    vector<ResultWriter*> writers;  // one output file per C
    for (int i = 0; i < numC; i++) {
        homographies.push_back(HomographyEvaluator(database, groundTruth));
        writers.push_back(new ResultWriter(params.outputFileFor(counts[i]), method->getName(),
                                           database));
    }
    vector<double> totalCandidateMs(numC, 0.0);
    vector<double> totalVerificationMs(numC, 0.0);
    vector<double> totalMatchMs(numC, 0.0);   // parts of the verification time
    vector<double> totalRansacMs(numC, 0.0);
    vector<int> fewerThanC(numC, 0);
    int notPrefix = 0;
    int pairsFromCache = 0;
    int pairsComputed = 0;

    printf("\nQueries (C = %d, rho = %g, tau = %g, T = %d, p = %g, adaptive = %d):\n",
           params.numCandidates, params.rho, params.tau, params.maxTrials, params.confidence,
           params.adaptive);
    printf("  %-16s %10s %13s %13s %11s %11s %8s\n", "query", "candidates", "rel@10 before",
           "rel@10 after", "cand (ms)", "verif (ms)", "cached");
    for (int q = 0; q < database.getNumQueries(); q++) {
        // 1. candidates for every C (timed); the ones of the largest C are verified
        vector<vector<int> > lists(numC);
        vector<double> candidateMs(numC);
        for (int i = 0; i < numC; i++) {
            chrono::steady_clock::time_point start = chrono::steady_clock::now();
            lists[i] = method->search(database.getQueryVector(q), counts[i]);
            candidateMs[i] = secondsSince(start) * 1000.0;
            if ((int)lists[i].size() < counts[i]) {
                fewerThanC[i]++;
            }
        }
        const vector<int>& candidates = lists[numC - 1];
        for (int i = 0; i + 1 < numC; i++) {
            if (!isPrefix(lists[i], candidates)) {
                notPrefix++;
            }
        }

        // 2. keypoints of the query and the candidates (not timed)
        DescriptorSet queryKeypoints;
        loadKeypoints(descriptorCache, database.getQueryCacheName(q), database.getQueryPath(q),
                      queryKeypoints);
        vector<DescriptorSet> candidateKeypoints(candidates.size());
        vector<string> candidateNames;
        for (int k = 0; k < (int)candidates.size(); k++) {
            candidateNames.push_back(database.getImageCacheName(candidates[k]));
            loadKeypoints(descriptorCache, candidateNames[k], database.getImagePath(candidates[k]),
                          candidateKeypoints[k]);
        }

        // 3. matching and RANSAC of every candidate (each one timed)
        vector<VerifiedCandidate> verified =
            verifier.verify(q, database.getQueryCacheName(q), queryKeypoints, candidates,
                            candidateNames, candidateKeypoints);
        int cached = 0;
        for (int k = 0; k < (int)verified.size(); k++) {
            if (verified[k].matchesFromCache) {
                cached++;
            }
        }
        pairsFromCache += cached;
        pairsComputed += (int)verified.size() - cached;

        // 4. re-ranking for every C: the first C verified candidates.
        // Verification time = their matching and RANSAC times + the sorting.
        vector<int> lastAfter;
        double lastVerificationMs = 0;
        for (int i = 0; i < numC; i++) {
            int c = counts[i] < (int)verified.size() ? counts[i] : (int)verified.size();
            vector<VerifiedCandidate> firstC(verified.begin(), verified.begin() + c);
            double verificationMs = 0;
            for (int k = 0; k < c; k++) {
                verificationMs += firstC[k].matchTimeMs + firstC[k].ransacTimeMs;
                totalMatchMs[i] += firstC[k].matchTimeMs;
                totalRansacMs[i] += firstC[k].ransacTimeMs;
            }
            chrono::steady_clock::time_point start = chrono::steady_clock::now();
            vector<VerifiedCandidate> afterSorted = GeometricVerifier::sortByInliers(firstC);
            vector<int> afterRanking;
            for (int k = 0; k < c; k++) {
                afterRanking.push_back(afterSorted[k].databaseIndex);
            }
            vector<int> matchesRanking = GeometricVerifier::rankByMatches(firstC);
            verificationMs += secondsSince(start) * 1000.0;

            totalCandidateMs[i] += candidateMs[i];
            totalVerificationMs[i] += verificationMs;
            before[i].addQuery(q, lists[i], candidateMs[i]);
            byMatches[i].addQuery(q, matchesRanking, verificationMs);
            after[i].addQuery(q, afterRanking, candidateMs[i] + verificationMs);
            homographies[i].addQuery(q, firstC);
            writers[i]->writeQuery(q, (int)lists[i].size(), lists[i], afterSorted,
                                   before[i].getResults().back(), after[i].getResults().back());
            lastAfter = afterRanking;
            lastVerificationMs = verificationMs;
        }

        printf("  %-16s %10d %13d %13d %11.2f %11.1f %4d/%-3d\n",
               database.getQuerySequence(q).c_str(), (int)candidates.size(),
               countRelevant(database, q, candidates, 10),
               countRelevant(database, q, lastAfter, 10), candidateMs[numC - 1],
               lastVerificationMs, cached, (int)verified.size());
        fflush(stdout);
    }

    int numQueries = database.getNumQueries();
    printf("\n  compared vectors per search: %.1f of %d (%.1f%%)\n",
           method->getAverageCandidates(), database.getSize(),
           100.0 * method->getAverageCandidates() / database.getSize());
    if (matchCache != NULL) {
        printf("  match cache: %d pairs read, %d computed (verification time uses the stored\n"
               "  matching time of the cached pairs)\n", pairsFromCache, pairsComputed);
    }
    if (numC > 1) {
        printf("  queries whose list for a smaller C is not the start of the list for C = %d: %d\n",
               counts[numC - 1], notPrefix);
    }

    for (int i = 0; i < numC; i++) {
        writers[i]->writeSummary(before[i].getSummary("all"), after[i].getSummary("all"),
                                 totalCandidateMs[i] / numQueries,
                                 totalVerificationMs[i] / numQueries, homographies[i]);
        delete writers[i];  // closes the file

        const HomographyEvaluator& h = homographies[i];
        printf("\n===== C = %d (results written to %s)\n", counts[i],
               params.outputFileFor(counts[i]).c_str());
        printf("  queries with fewer than C candidates: %d\n", fewerThanC[i]);
        printf("  average time per query: candidates %.2f ms, verification %.1f ms\n",
               totalCandidateMs[i] / numQueries, totalVerificationMs[i] / numQueries);
        printf("  verification = nearest neighbors %.1f ms + ratio test and RANSAC %.1f ms"
               " + sorting\n", totalMatchMs[i] / numQueries, totalRansacMs[i] / numQueries);
        printf("  relevant pairs: %d, valid homographies %d (%.4f), accurate < 5 px %.4f,\n",
               h.getNumPairs(), h.getNumValid(), h.getValidRate(), h.getAccurateRate());
        if (h.hasCornerError()) {
            printf("  mean corner error %.3f px", h.getMeanCornerError());
        } else {
            printf("  mean corner error NA");
        }
        printf(" (valid without a corner error: %d)\n", h.getNumNoCornerError());
        vector<pair<double, string> > largest = h.getLargestErrors(5);
        printf("  largest corner errors:");
        for (int k = 0; k < (int)largest.size(); k++) {
            printf(" %s %.1f px%s", largest[k].second.c_str(), largest[k].first,
                   k + 1 < (int)largest.size() ? "," : "");
        }
        printf("\n");
        printSummaries("Before (ranking of the search method):", before[i]);
        printSummaries("Re-ranked by SIFT matches:", byMatches[i]);
        printSummaries("After (re-ranked by RANSAC inliers):", after[i]);
    }

    delete matchCache;
    delete method;
    return 0;
}
