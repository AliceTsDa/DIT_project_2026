#pragma once

#include <vector>

// Free helper functions for small dense matrices of doubles.
// A matrix is a std::vector<double> in row-major order:
// element (r, c) of a matrix with "cols" columns is m[r * cols + c].
// 3x3 matrices (homographies) are vectors of 9 values.

// Jacobi stops rotating a column pair when |cos(angle)| between the two
// columns is below this value
const double JACOBI_TOLERANCE = 1e-12;
const int JACOBI_MAX_SWEEPS = 60;

// A column whose length is below this times ||A||_F counts as zero
const double JACOBI_ZERO_COLUMN = 1e-14;

// A 3x3 matrix counts as not invertible when |det| / ||M||_F^3 is below
// this value (relative test, so it does not depend on the scale of M)
const double MIN_RELATIVE_DETERMINANT = 1e-12;

// Singular value decomposition A = U * S * V^T with the one-sided Jacobi
// method: the columns of A are rotated in pairs until all are orthogonal.
// A has size rows x cols. Gives the cols singular values (not sorted) and
// V (cols x cols, column i belongs to singular value i).
// Returns false if A has non-finite values or Jacobi did not converge.
bool jacobiSvd(const std::vector<double>& a, int rows, int cols,
               std::vector<double>& singularValues, std::vector<double>& v);

// Unit vector h that minimizes ||A h||: the right singular vector of the
// smallest singular value (size cols). Returns false if the SVD failed.
bool smallestRightSingularVector(const std::vector<double>& a, int rows, int cols,
                                 std::vector<double>& result);

// 3x3 matrices
std::vector<double> multiply3x3(const std::vector<double>& a, const std::vector<double>& b);
double determinant3x3(const std::vector<double>& m);

// Returns false if m has non-finite values or is numerically not invertible
bool invert3x3(const std::vector<double>& m, std::vector<double>& result);

// True if all values are finite (no NaN, no infinity)
bool isFinite(const std::vector<double>& values);
