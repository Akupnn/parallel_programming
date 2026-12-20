#pragma once

#include "matrix.hpp"

inline void multiply_row(const Matrix<double>& a, const Matrix<double>& b,
                         Matrix<double>& c, int i) {
    const double* a_row = a.row(i);
    double* c_row = c.row(i);
    for (int k = 0; k < a.n; ++k) {
        const double scale = a_row[k];
        const double* b_row = b.row(k);
        for (int j = 0; j < a.n; ++j) {
            c_row[j] += scale * b_row[j];
        }
    }
}
