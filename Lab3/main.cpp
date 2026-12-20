#include <mpi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <iomanip>


void ReadMatrix(const std::string& filename, std::vector<double>& matrix, int& N) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file");
    }

    if (!(file >> N) || N <= 0) {
        throw std::runtime_error("Invalid matrix size");
    }

    matrix.resize(N * N);

    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {

            if (!(file >> matrix[i * N + j])) {
                throw std::runtime_error("Cannot read matrix element");
            }
        }
    }
}


void WriteResults(const std::vector<double>& C, int N, double seconds, int processes) {
    std::ofstream matrixFile("output/outputC.txt");
    std::ofstream infoFile("output/info.txt");

    if (!matrixFile.is_open() || !infoFile.is_open()) {
        throw std::runtime_error("Cannot open output files");
    }

    matrixFile << std::setprecision(17);
    matrixFile << N << "\n";

    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            matrixFile << C[i * N + j] << " ";
        }

        matrixFile << "\n";
    }

    std::size_t size = N;
    std::size_t operations = size * size * size;

    infoFile << "Matrix size: " << N << "x" << N << "\n";
    infoFile << "Multiplications: " << operations << "\n";
    infoFile << "Additions: " << operations << "\n";
    infoFile << "Processes: " << processes << "\n";
    infoFile << "Time: " << seconds << " seconds\n";
}


int main(int argc, char* argv[]) {

    MPI_Init(&argc, &argv);

    int rank, processes;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processes);

    try {
        int N = 0;

        std::vector<double> A;
        std::vector<double> B;
        std::vector<double> C;

        if (rank == 0) {
            int sizeB;

            ReadMatrix("input/inputA.txt", A, N);
            ReadMatrix("input/inputB.txt", B, sizeB);

            if (N != sizeB) {
                throw std::runtime_error("Matrix sizes do not match");
            }

            C.resize(N * N);
        }

        MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);

        B.resize(N * N);

        std::vector<int> counts(processes);
        std::vector<int> offsets(processes);

        int offset = 0;

        for (int p = 0; p < processes; ++p) {
            int rows = N / processes;

            if (p < N % processes) {
                rows++;
            }

            counts[p] = rows * N;
            offsets[p] = offset;

            offset += counts[p];
        }

        int localRows = counts[rank] / N;

        std::vector<double> localA(counts[rank]);
        std::vector<double> localC(counts[rank], 0);

        MPI_Barrier(MPI_COMM_WORLD);

        double startTime = MPI_Wtime();

        MPI_Bcast(B.data(), N * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);

        MPI_Scatterv(A.data(), counts.data(), offsets.data(), MPI_DOUBLE, localA.data(), counts[rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);

        for (int i = 0; i < localRows; ++i) {
            for (int j = 0; j < N; ++j) {
                for (int k = 0; k < N; ++k) {
                    localC[i * N + j] += localA[i * N + k] * B[k * N + j];
                }
            }
        }

        MPI_Gatherv(localC.data(), counts[rank], MPI_DOUBLE, C.data(), counts.data(), offsets.data(), MPI_DOUBLE, 0, MPI_COMM_WORLD);

        double localTime = MPI_Wtime() - startTime;
        double seconds = 0;

        MPI_Reduce(&localTime, &seconds, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

        if (rank == 0) {
            WriteResults(C, N, seconds, processes);
        }
    }

    catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";

        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    MPI_Finalize();

    return 0;
}
