#pragma once

#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

template<class T>
struct Matrix {
    int n;
    std::vector<T> values;

    explicit Matrix(int size) : n(size), values(static_cast<std::size_t>(n) * n) {}

    T* row(int i) { return values.data() + static_cast<std::size_t>(i) * n; }
    const T* row(int i) const { return values.data() + static_cast<std::size_t>(i) * n; }
};

template<class T>
Matrix<T> read_matrix(const std::string& path) {
    std::ifstream input(path);
    int n;
    if (!(input >> n) || n <= 0) {
        throw std::runtime_error("Cannot read matrix size from " + path);
    }
    Matrix<T> matrix(n);
    for (T& value : matrix.values) {
        if (!(input >> value)) {
            throw std::runtime_error("Cannot read matrix data from " + path);
        }
    }
    return matrix;
}

template<class T>
void write_matrix(const std::string& path, const Matrix<T>& matrix) {
    std::ofstream output(path);
    output.exceptions(std::ios::failbit | std::ios::badbit);
    output << matrix.n << '\n' << std::setprecision(std::numeric_limits<T>::max_digits10);
    for (int i = 0; i < matrix.n; ++i) {
        for (int j = 0; j < matrix.n; ++j) {
            output << matrix.row(i)[j] << (j + 1 == matrix.n ? '\n' : ' ');
        }
    }
    output.close();
}

template<class T>
void require_same_size(const Matrix<T>& a, const Matrix<T>& b) {
    if (a.n != b.n) {
        throw std::runtime_error("Matrix sizes do not match");
    }
}

inline void write_stats(std::ostream& out, int n, double seconds) {
    out << std::setprecision(10)
        << "n=" << n << '\n'
        << "volume=" << 1LL * n * n << '\n'
        << "operations=" << 2LL * n * n * n << '\n'
        << "time_sec=" << seconds << '\n'
        << "gflops=" << 2.0 * n * n * n / seconds / 1e9 << '\n';
}
