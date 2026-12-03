#pragma once

// One accepted SIFT match between the query Q and a candidate image I:
// keypoint queryIndex of Q at (x, y) looks like keypoint imageIndex of I
// at (u, v). Positions are in pixels.
struct Match {
    int queryIndex;
    int imageIndex;
    double x;
    double y;
    double u;
    double v;
};
