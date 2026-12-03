#include "MatrixUtils.h"

#include <cmath>

using namespace std;

// Replaces columns p and q of m (rows x cols) by
//   p' = c * p - s * q,   q' = s * p + c * q
static void rotateColumns(vector<double>& m, int rows, int cols, int p, int q,
                          double c, double s) {
    for (int r = 0; r < rows; r++) {
        double mp = m[r * cols + p];
        double mq = m[r * cols + q];
        m[r * cols + p] = c * mp - s * mq;
        m[r * cols + q] = s * mp + c * mq;
    }
}

bool jacobiSvd(const vector<double>& a, int rows, int cols,
               vector<double>& singularValues, vector<double>& v) {
    if (!isFinite(a)) {
        return false;
    }

    // u starts as A; its columns become U * S. v starts as the identity.
    vector<double> u = a;
    v.assign(cols * cols, 0.0);
    for (int i = 0; i < cols; i++) {
        v[i * cols + i] = 1.0;
    }

    // A column shorter than this is treated as zero (with more columns than
    // rows, some columns must become 0, and rounding noise in them would
    // otherwise keep the rotations going forever)
    double total = 0;
    for (int i = 0; i < rows * cols; i++) {
        total += a[i] * a[i];
    }
    double zeroColumn = JACOBI_ZERO_COLUMN * JACOBI_ZERO_COLUMN * total;

    bool converged = false;
    for (int sweep = 0; sweep < JACOBI_MAX_SWEEPS && !converged; sweep++) {
        converged = true;
        for (int p = 0; p < cols - 1; p++) {
            for (int q = p + 1; q < cols; q++) {
                // alpha = |col p|^2, beta = |col q|^2, gamma = col p . col q
                double alpha = 0, beta = 0, gamma = 0;
                for (int r = 0; r < rows; r++) {
                    double up = u[r * cols + p];
                    double uq = u[r * cols + q];
                    alpha += up * up;
                    beta += uq * uq;
                    gamma += up * uq;
                }
                if (alpha <= zeroColumn || beta <= zeroColumn ||
                    fabs(gamma) <= JACOBI_TOLERANCE * sqrt(alpha * beta)) {
                    continue;  // already orthogonal
                }
                converged = false;

                // rotation angle that makes the two columns orthogonal
                double zeta = (beta - alpha) / (2.0 * gamma);
                double sign = zeta >= 0 ? 1.0 : -1.0;
                double t = sign / (fabs(zeta) + sqrt(1.0 + zeta * zeta));
                double c = 1.0 / sqrt(1.0 + t * t);
                double s = c * t;
                rotateColumns(u, rows, cols, p, q, c, s);
                rotateColumns(v, cols, cols, p, q, c, s);
            }
        }
    }
    if (!converged) {
        return false;
    }

    // singular value i = length of column i of u
    singularValues.assign(cols, 0.0);
    for (int i = 0; i < cols; i++) {
        double sum = 0;
        for (int r = 0; r < rows; r++) {
            sum += u[r * cols + i] * u[r * cols + i];
        }
        singularValues[i] = sqrt(sum);
    }
    return true;
}

bool smallestRightSingularVector(const vector<double>& a, int rows, int cols,
                                 vector<double>& result) {
    vector<double> singularValues;
    vector<double> v;
    if (!jacobiSvd(a, rows, cols, singularValues, v)) {
        return false;
    }
    int smallest = 0;
    for (int i = 1; i < cols; i++) {
        if (singularValues[i] < singularValues[smallest]) {
            smallest = i;
        }
    }
    result.assign(cols, 0.0);
    for (int r = 0; r < cols; r++) {
        result[r] = v[r * cols + smallest];
    }
    return true;
}

vector<double> multiply3x3(const vector<double>& a, const vector<double>& b) {
    vector<double> result(9, 0.0);
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            double sum = 0;
            for (int k = 0; k < 3; k++) {
                sum += a[r * 3 + k] * b[k * 3 + c];
            }
            result[r * 3 + c] = sum;
        }
    }
    return result;
}

double determinant3x3(const vector<double>& m) {
    return m[0] * (m[4] * m[8] - m[5] * m[7])
         - m[1] * (m[3] * m[8] - m[5] * m[6])
         + m[2] * (m[3] * m[7] - m[4] * m[6]);
}

bool invert3x3(const vector<double>& m, vector<double>& result) {
    if (!isFinite(m)) {
        return false;
    }
    double norm = 0;
    for (int i = 0; i < 9; i++) {
        norm += m[i] * m[i];
    }
    norm = sqrt(norm);
    double det = determinant3x3(m);
    if (norm == 0 || fabs(det) < MIN_RELATIVE_DETERMINANT * norm * norm * norm) {
        return false;
    }

    // inverse = adjugate / det (adjugate = transposed cofactor matrix)
    result.assign(9, 0.0);
    result[0] = (m[4] * m[8] - m[5] * m[7]) / det;
    result[1] = (m[2] * m[7] - m[1] * m[8]) / det;
    result[2] = (m[1] * m[5] - m[2] * m[4]) / det;
    result[3] = (m[5] * m[6] - m[3] * m[8]) / det;
    result[4] = (m[0] * m[8] - m[2] * m[6]) / det;
    result[5] = (m[2] * m[3] - m[0] * m[5]) / det;
    result[6] = (m[3] * m[7] - m[4] * m[6]) / det;
    result[7] = (m[1] * m[6] - m[0] * m[7]) / det;
    result[8] = (m[0] * m[4] - m[1] * m[3]) / det;
    return isFinite(result);
}

bool isFinite(const vector<double>& values) {
    for (int i = 0; i < (int)values.size(); i++) {
        if (!std::isfinite(values[i])) {
            return false;
        }
    }
    return true;
}
