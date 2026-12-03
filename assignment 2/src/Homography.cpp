#include "Homography.h"

#include <cmath>
#include <limits>

#include "MatrixUtils.h"

using namespace std;

bool normalizationMatrix(const vector<double>& xs, const vector<double>& ys, vector<double>& t) {
    int n = (int)xs.size();
    if (n == 0) {
        return false;
    }
    double cx = 0, cy = 0;
    for (int i = 0; i < n; i++) {
        cx += xs[i];
        cy += ys[i];
    }
    cx /= n;
    cy /= n;

    double meanDistance = 0;
    for (int i = 0; i < n; i++) {
        double dx = xs[i] - cx;
        double dy = ys[i] - cy;
        meanDistance += sqrt(dx * dx + dy * dy);
    }
    meanDistance /= n;
    if (meanDistance < MIN_MEAN_DISTANCE) {
        return false;
    }

    // T = [s 0 -s*cx; 0 s -s*cy; 0 0 1]
    double s = sqrt(2.0) / meanDistance;
    t.assign(9, 0.0);
    t[0] = s;
    t[2] = -s * cx;
    t[4] = s;
    t[5] = -s * cy;
    t[8] = 1.0;
    return true;
}

// Scales H so that H[8] = 1, or ||H||_F = 1 when H[8] is about 0
static void scaleHomography(vector<double>& h) {
    double norm = 0;
    for (int i = 0; i < 9; i++) {
        norm += h[i] * h[i];
    }
    norm = sqrt(norm);
    if (norm == 0) {
        return;
    }
    double divisor = norm;
    if (fabs(h[8]) > 1e-10 * norm) {
        divisor = h[8];
    }
    for (int i = 0; i < 9; i++) {
        h[i] /= divisor;
    }
}

bool fitHomography(const vector<Match>& matches, const vector<int>& indices, vector<double>& h) {
    int n = (int)indices.size();
    if (n < 4) {
        return false;
    }

    // normalization of each image
    vector<double> xs(n), ys(n), us(n), vs(n);
    for (int i = 0; i < n; i++) {
        const Match& match = matches[indices[i]];
        xs[i] = match.x;
        ys[i] = match.y;
        us[i] = match.u;
        vs[i] = match.v;
    }
    vector<double> t, t2;
    if (!normalizationMatrix(xs, ys, t) || !normalizationMatrix(us, vs, t2)) {
        return false;
    }

    // A (2n x 9): two rows per match, on the normalized points
    //   [-x -y -1  0  0  0  u*x u*y u]
    //   [ 0  0  0 -x -y -1  v*x v*y v]
    vector<double> a(2 * n * 9, 0.0);
    for (int i = 0; i < n; i++) {
        double x = t[0] * xs[i] + t[2];
        double y = t[4] * ys[i] + t[5];
        double u = t2[0] * us[i] + t2[2];
        double v = t2[4] * vs[i] + t2[5];

        int row1 = (2 * i) * 9;
        int row2 = (2 * i + 1) * 9;
        a[row1 + 0] = -x;
        a[row1 + 1] = -y;
        a[row1 + 2] = -1;
        a[row1 + 6] = u * x;
        a[row1 + 7] = u * y;
        a[row1 + 8] = u;
        a[row2 + 3] = -x;
        a[row2 + 4] = -y;
        a[row2 + 5] = -1;
        a[row2 + 6] = v * x;
        a[row2 + 7] = v * y;
        a[row2 + 8] = v;
    }

    // h = right singular vector of the smallest singular value -> Hn
    vector<double> hn;
    if (!smallestRightSingularVector(a, 2 * n, 9, hn)) {
        return false;
    }

    // back to pixel coordinates: H = T'^-1 * Hn * T
    vector<double> t2Inverse;
    if (!invert3x3(t2, t2Inverse)) {
        return false;
    }
    h = multiply3x3(t2Inverse, multiply3x3(hn, t));
    scaleHomography(h);
    return isUsableHomography(h);
}

bool isUsableHomography(const vector<double>& h) {
    vector<double> unused;
    if (!isFinite(h) || !invert3x3(h, unused)) {
        return false;
    }

    // orientation: Jacobian at (0, 0) is det(H) / H[8]^3, same sign as det * H[8]
    if (determinant3x3(h) * h[8] <= 0) {
        return false;
    }

    // S^-1 H S with S = diag(s, s, 1), so that pixel images of about s pixels
    // become images of about size 1
    vector<double> scale(9, 0.0), scaleInverse(9, 0.0);
    scale[0] = IMAGE_SCALE;
    scale[4] = IMAGE_SCALE;
    scale[8] = 1.0;
    scaleInverse[0] = 1.0 / IMAGE_SCALE;
    scaleInverse[4] = 1.0 / IMAGE_SCALE;
    scaleInverse[8] = 1.0;
    vector<double> scaled = multiply3x3(scaleInverse, multiply3x3(h, scale));

    vector<double> singularValues, v;
    if (!jacobiSvd(scaled, 3, 3, singularValues, v)) {
        return false;
    }
    double smallest = singularValues[0];
    double largest = singularValues[0];
    for (int i = 1; i < 3; i++) {
        if (singularValues[i] < smallest) {
            smallest = singularValues[i];
        }
        if (singularValues[i] > largest) {
            largest = singularValues[i];
        }
    }
    return largest > 0 && smallest >= MIN_SINGULAR_RATIO * largest;
}

bool project(const vector<double>& h, double x, double y, double& u, double& v) {
    double a = h[0] * x + h[1] * y + h[2];
    double b = h[3] * x + h[4] * y + h[5];
    double c = h[6] * x + h[7] * y + h[8];
    if (fabs(c) < MIN_DENOMINATOR) {
        return false;
    }
    u = a / c;
    v = b / c;
    return std::isfinite(u) && std::isfinite(v);
}

double reprojectionError(const vector<double>& h, const Match& match) {
    double u, v;
    if (!project(h, match.x, match.y, u, v)) {
        return numeric_limits<double>::infinity();
    }
    double du = match.u - u;
    double dv = match.v - v;
    return sqrt(du * du + dv * dv);
}

bool cornerError(const vector<double>& estimate, const vector<double>& groundTruth,
                 int width, int height, double& error) {
    vector<double> cornersX(4), cornersY(4);
    cornersX[0] = 0;     cornersY[0] = 0;
    cornersX[1] = width; cornersY[1] = 0;
    cornersX[2] = width; cornersY[2] = height;
    cornersX[3] = 0;     cornersY[3] = height;

    double sum = 0;
    for (int i = 0; i < 4; i++) {
        double u1, v1, u2, v2;
        if (!project(estimate, cornersX[i], cornersY[i], u1, v1) ||
            !project(groundTruth, cornersX[i], cornersY[i], u2, v2)) {
            return false;
        }
        sum += sqrt((u1 - u2) * (u1 - u2) + (v1 - v2) * (v1 - v2));
    }
    error = sum / 4.0;
    return true;
}
