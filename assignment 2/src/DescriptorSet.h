#pragma once

#include <string>
#include <vector>

// The SIFT keypoints of one image: for every keypoint its position (x, y)
// in pixels and its descriptor.
// OpenCV gives SIFT values as floats, but they are always whole numbers
// 0..255, so we keep them as unsigned char (4 times less memory and disk).
// All descriptors are stored one after the other in one vector:
// descriptor i is at data[i * DIM] ... data[i * DIM + DIM - 1].
class DescriptorSet {
public:
    static const int DIM = 128;

    DescriptorSet();

    int getCount() const;

    // Value j (0..127) of descriptor i
    int getValue(int i, int j) const;

    // Position of keypoint i in the image (pixels, as given by OpenCV)
    float getX(int i) const;
    float getY(int i) const;

    // All descriptor values (count * DIM bytes), for fast loops such as the
    // matching: descriptor i starts at getData()[i * DIM]
    const std::vector<unsigned char>& getData() const;

    // Copies descriptor i into a float vector of size DIM
    std::vector<float> getDescriptor(int i) const;

    // Same, but into an existing vector (faster in loops: no new vector)
    void copyDescriptor(int i, std::vector<float>& result) const;

    void clear();

    // Appends one keypoint: its descriptor (DIM values, each 0..255)
    // and its position
    void add(const std::vector<unsigned char>& descriptor, float x, float y);

    // Binary file: int count, then count * 2 floats (x, y of every keypoint),
    // then count * DIM bytes (the descriptors). File size = 4 + count * 136.
    // load() returns false if the file is missing, damaged or in the old
    // format of assignment 1 (descriptors only, without positions).
    bool save(const std::string& fileName) const;
    bool load(const std::string& fileName);

private:
    int count;
    std::vector<unsigned char> data;
    std::vector<float> positions;  // x0, y0, x1, y1, ...
};
