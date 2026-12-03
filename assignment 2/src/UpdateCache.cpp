// update_cache: a small one-off program, separate from the main program.
//
// Rewrites the SIFT cache of assignment 1 (descriptors only) in the new
// format that also keeps the keypoint positions (see DescriptorSet.h).
// For every image (all HPatches images of split.txt and im1 ... im25000):
//   - a cache file already in the new format is skipped,
//   - otherwise SIFT is extracted again, the descriptors are compared with
//     the old cache file, and only if they are identical the file is replaced.
// So the vocabulary and the BoVW vectors made from the old descriptors stay
// valid. A stopped run continues where it stopped when started again.
//
// Usage (from the code/ folder): ./update_cache [maxImages]
//   maxImages: update at most this many images in this run (for a test)

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "DescriptorSet.h"
#include "FileUtils.h"
#include "SiftExtractor.h"
#include "Split.h"

using namespace std;

const string HP_PATH = "datasets/hpatches-sequences-release";
const string MIR_PATH = "datasets/mirflickr";
const string CACHE_DIR = "cache";
const string SPLIT_FILE = "split.txt";
const int NUM_MIRFLICKR = 25000;

// Reads a cache file in the old format: int count, then count * DIM bytes.
bool loadOldFormat(const string& fileName, vector<unsigned char>& data, int& count) {
    FILE* file = fopen(fileName.c_str(), "rb");
    if (file == NULL) {
        return false;
    }
    count = 0;
    bool ok = fread(&count, sizeof(int), 1, file) == 1 && count >= 0 && count < 1000000;
    if (ok) {
        data.resize(count * DescriptorSet::DIM);
        ok = (int)fread(data.data(), 1, data.size(), file) == count * DescriptorSet::DIM &&
             fgetc(file) == EOF;
    }
    fclose(file);
    return ok;
}

// True if the new descriptors are exactly the old ones, in the same order
bool sameDescriptors(const DescriptorSet& keypoints, const vector<unsigned char>& oldData, int oldCount) {
    if (keypoints.getCount() != oldCount) {
        return false;
    }
    for (int i = 0; i < oldCount; i++) {
        for (int j = 0; j < DescriptorSet::DIM; j++) {
            if (keypoints.getValue(i, j) != oldData[i * DescriptorSet::DIM + j]) {
                return false;
            }
        }
    }
    return true;
}

// Brings one cache file to the new format.
// Returns true if it was updated now, false if it already was new.
bool updateOne(SiftExtractor& extractor, const string& cacheName, const string& imagePath) {
    string fileName = CACHE_DIR + "/" + cacheName + ".bin";
    DescriptorSet keypoints;
    if (keypoints.load(fileName)) {
        return false;
    }

    vector<unsigned char> oldData;
    int oldCount = 0;
    if (!loadOldFormat(fileName, oldData, oldCount)) {
        fprintf(stderr, "Error: %s is missing or damaged\n", fileName.c_str());
        exit(1);
    }
    if (!extractor.extract(imagePath, keypoints)) {
        fprintf(stderr, "Error: cannot read image %s\n", imagePath.c_str());
        exit(1);
    }
    if (!sameDescriptors(keypoints, oldData, oldCount)) {
        fprintf(stderr, "Error: new SIFT descriptors of %s differ from the cache (%d old, %d new)\n",
                imagePath.c_str(), oldCount, keypoints.getCount());
        exit(1);
    }

    // write to a temporary file first, then rename (see FileUtils.h)
    if (!keypoints.save(tempFileName(fileName))) {
        fprintf(stderr, "Error: cannot write cache file %s\n", fileName.c_str());
        exit(1);
    }
    finishTempFile(fileName);
    return true;
}

int main(int argc, char* argv[]) {
    int maxImages = -1;  // no limit
    if (argc > 1) {
        maxImages = atoi(argv[1]);
    }

    // all images: (cache name, image path)
    vector<string> cacheNames;
    vector<string> imagePaths;
    Split split(SPLIT_FILE);
    vector<string> parts;
    parts.push_back("train");
    parts.push_back("validation");
    parts.push_back("test");
    for (const string& part : parts) {
        for (const string& sequence : split.getSequences(part)) {
            for (int n = 1; n <= 6; n++) {
                cacheNames.push_back("hpatches/" + sequence + "_" + to_string(n));
                imagePaths.push_back(HP_PATH + "/" + sequence + "/" + to_string(n) + ".ppm");
            }
        }
    }
    for (int n = 1; n <= NUM_MIRFLICKR; n++) {
        cacheNames.push_back("mirflickr/im" + to_string(n));
        imagePaths.push_back(MIR_PATH + "/im" + to_string(n) + ".jpg");
    }

    SiftExtractor extractor;
    int updated = 0;
    int alreadyNew = 0;
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    for (int i = 0; i < (int)cacheNames.size(); i++) {
        if (maxImages >= 0 && updated >= maxImages) {
            break;
        }
        if (updateOne(extractor, cacheNames[i], imagePaths[i])) {
            updated++;
        } else {
            alreadyNew++;
        }
        if ((i + 1) % 500 == 0) {
            double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
            printf("  %d / %d images, %d updated, %.0f s\n", i + 1, (int)cacheNames.size(), updated, seconds);
            fflush(stdout);
        }
    }

    double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
    printf("Images: %d, updated now: %d, already in new format: %d, time %.1f s\n",
           (int)cacheNames.size(), updated, alreadyNew, seconds);
    if (updated > 0) {
        printf("Average per updated image: %.1f ms\n", 1000.0 * seconds / updated);
    }
    return 0;
}
