#include "MatchCache.h"

#include <cstdio>
#include <cstdlib>

#include "FileUtils.h"

using namespace std;

MatchCache::MatchCache(const string& cacheDir, const string& tag) : dir(cacheDir + "/matches"), tag(tag) {
    numLoaded = 0;
    numSaved = 0;
    makeDirectory(cacheDir);
    makeDirectory(dir);
}

// "hpatches/v_bird_1" -> "<dir>/v_bird_1"
string MatchCache::folderOf(const string& queryName) const {
    size_t slash = queryName.rfind('/');
    if (slash == string::npos) {
        return dir + "/" + queryName;
    }
    return dir + "/" + queryName.substr(slash + 1);
}

// "mirflickr/im1" -> "<folder of the query>/mirflickr_im1.bin"
string MatchCache::fileName(const string& queryName, const string& imageName) const {
    string flatName = imageName;
    for (int i = 0; i < (int)flatName.size(); i++) {
        if (flatName[i] == '/') {
            flatName[i] = '_';
        }
    }
    return folderOf(queryName) + "/" + flatName + ".bin";
}

static bool readInts(FILE* file, vector<int>& values, int n) {
    values.resize(n);
    if (n == 0) {
        return true;
    }
    return (int)fread(values.data(), sizeof(int), n, file) == n;
}

bool MatchCache::load(const string& queryName, const string& imageName,
                      NearestNeighbors& result, double& timeMs) {
    FILE* file = fopen(fileName(queryName, imageName).c_str(), "rb");
    if (file == NULL) {
        return false;
    }
    int n = 0;
    bool ok = fread(&n, sizeof(int), 1, file) == 1 && n >= 0 && n < 1000000 &&
              readInts(file, result.bestIndex, n) && readInts(file, result.best1, n) &&
              readInts(file, result.best2, n) && fread(&timeMs, sizeof(double), 1, file) == 1 &&
              fgetc(file) == EOF;  // nothing may follow
    fclose(file);
    if (ok) {
        numLoaded++;
    }
    return ok;
}

void MatchCache::save(const string& queryName, const string& imageName,
                      const NearestNeighbors& neighbors, double timeMs) {
    makeDirectory(folderOf(queryName));
    string finalName = fileName(queryName, imageName);
    string tempName = finalName + "." + tag + ".tmp";

    FILE* file = fopen(tempName.c_str(), "wb");
    if (file == NULL) {
        fprintf(stderr, "Error: cannot write cache file %s\n", tempName.c_str());
        exit(1);
    }
    int n = (int)neighbors.bestIndex.size();
    bool ok = fwrite(&n, sizeof(int), 1, file) == 1;
    if (ok && n > 0) {
        ok = (int)fwrite(neighbors.bestIndex.data(), sizeof(int), n, file) == n &&
             (int)fwrite(neighbors.best1.data(), sizeof(int), n, file) == n &&
             (int)fwrite(neighbors.best2.data(), sizeof(int), n, file) == n;
    }
    ok = ok && fwrite(&timeMs, sizeof(double), 1, file) == 1;
    if (fclose(file) != 0 || !ok) {
        fprintf(stderr, "Error: cannot write cache file %s\n", tempName.c_str());
        exit(1);
    }
    // the rename is atomic: another run never sees a half-written file
    if (rename(tempName.c_str(), finalName.c_str()) != 0) {
        fprintf(stderr, "Error: cannot rename %s\n", tempName.c_str());
        exit(1);
    }
    numSaved++;
}

int MatchCache::getNumLoaded() const {
    return numLoaded;
}

int MatchCache::getNumSaved() const {
    return numSaved;
}
