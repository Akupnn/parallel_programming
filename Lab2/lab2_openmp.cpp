#include "../common/multiply_row.hpp"

#include <iostream>
#include <omp.h>

int main(int argc, char* argv[]) {
    if (argc != 5) {
        std::cerr << "Usage: lab2 A.txt B.txt C.txt threads\n";
        return 1;
    }

    try {
        const auto a = read_matrix<double>(argv[1]);
        const auto b = read_matrix<double>(argv[2]);
        require_same_size(a, b);
        Matrix<double> c(a.n);

        const int threads = std::stoi(argv[4]);
        if (threads < 1) {
            throw std::runtime_error("Thread count must be positive");
        }
        omp_set_dynamic(0);
        int actual_threads = 1;

        const double start = omp_get_wtime();
        #pragma omp parallel num_threads(threads)
        {
            #pragma omp master
            actual_threads = omp_get_num_threads();

            #pragma omp for schedule(static)
            for (int i = 0; i < a.n; ++i) {
                multiply_row(a, b, c, i);
            }
        }
        const double seconds = omp_get_wtime() - start;

        if (std::string(argv[3]) != "-") {
            write_matrix(argv[3], c);
        }
        write_stats(std::cout, a.n, seconds);
        std::cout << "threads=" << actual_threads << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
