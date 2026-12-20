#include "../common/multiply_row.hpp"

#include <chrono>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: lab1 A.txt B.txt C.txt\n";
        return 1;
    }

    try {
        const auto a = read_matrix<double>(argv[1]);
        const auto b = read_matrix<double>(argv[2]);
        require_same_size(a, b);
        Matrix<double> c(a.n);

        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < a.n; ++i) {
            multiply_row(a, b, c, i);
        }
        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;

        if (std::string(argv[3]) != "-") {
            write_matrix(argv[3], c);
        }
        write_stats(std::cout, a.n, elapsed.count());
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
