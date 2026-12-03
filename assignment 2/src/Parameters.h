#pragma once

#include <string>
#include <vector>

// All command line parameters of the program.
// The fields are public: the class is a simple "bag" of settings that the
// rest of the program only reads after parse() has filled it.
class Parameters {
public:
    // Common parameters
    std::string hpPath;      // -hp
    std::string mirPath;     // -mir
    std::string splitFile;   // -split
    std::string outputFile;  // -o
    std::string querySet;    // -set  ("validation" or "test")
    std::string cacheDir;    // -cache (our extra flag)
    int vocabSize;           // -vocab (K)
    int maxSiftPerImage;     // -S
    int numMirflickr;        // -D
    int seed;                // -seed

    // Chosen method: "exact", "lsh", "hypercube", "ivfflat" or "ivfpq"
    std::string method;

    // LSH
    int lshK;                // -k
    int lshL;                // -L
    double lshW;             // -w
    int lshMaxCandidates;    // -maxcand (our extra flag, 0 = no limit)

    // Hypercube
    int cubeDim;             // -kproj
    double cubeW;            // -w
    int cubeMaxCandidates;   // -M
    int cubeProbes;          // -probes

    // IVFFlat and IVFPQ
    int ivfClusters;         // -kclusters (required, 0 = not given)
    int ivfProbe;            // -nprobe

    // IVFPQ only
    int pqM;                 // -M
    int pqBits;              // -nbits

    // Geometric verification (assignment 2)
    int numCandidates;       // -C   candidate images to verify
    double rho;              // -rho Lowe's ratio
    double tau;              // -tau inlier threshold in pixels
    int maxTrials;           // -T   maximum RANSAC trials
    double confidence;       // -p   wanted probability for the adaptive trials
    int adaptive;            // -adaptive 0 or 1

    // Our extra flags for the experiments (see printUsage)
    std::vector<int> candidateCounts;  // -Clist, e.g. 20,50,100 (empty = not given)
    int matchCache;                    // -matchcache 0 or 1

    // Sets all default values
    Parameters();

    // Reads argv. On any error prints a message and exits the program.
    void parse(int argc, char* argv[]);

    // Prints all parameters (only the ones of the chosen method)
    void print() const;

    // The values of C to evaluate: the -Clist values, or only -C
    std::vector<int> getCandidateCounts() const;

    // Output file for one value of C: with -Clist "_C<C>" is added before
    // the extension (output/out.txt -> output/out_C20.txt), else -o itself
    std::string outputFileFor(int c) const;

    // Prints how to run the program
    static void printUsage(const char* programName);

private:
    void useProgramFolder(const std::string& programPath);
    void findMethod(int argc, char* argv[]);
    void parseFlag(const std::string& flag, const std::string& value);
    void validate() const;

    static int toInt(const std::string& flag, const std::string& value);
    static double toDouble(const std::string& flag, const std::string& value);
    static std::vector<int> toIntList(const std::string& flag, const std::string& value);
    static bool isMethodFlag(const std::string& flag);
};
