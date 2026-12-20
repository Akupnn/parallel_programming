#include "../common/matrix.hpp"

#include <cuda_runtime.h>
#include <iostream>

template<int Tile>
__global__ void multiply_tiled(const float* a, const float* b, float* c, int n) {
    __shared__ float a_tile[Tile][Tile];
    __shared__ float b_tile[Tile][Tile];

    const int x = threadIdx.x;
    const int y = threadIdx.y;
    const int row = blockIdx.y * Tile + y;
    const int col = blockIdx.x * Tile + x;
    float sum = 0.0f;

    for (int offset = 0; offset < n; offset += Tile) {
        a_tile[y][x] = (row < n && offset + x < n) ? a[row * n + offset + x] : 0.0f;
        b_tile[y][x] = (col < n && offset + y < n) ? b[(offset + y) * n + col] : 0.0f;
        __syncthreads();
        for (int k = 0; k < Tile; ++k) {
            sum += a_tile[y][k] * b_tile[k][x];
        }
        __syncthreads();
    }

    if (row < n && col < n) {
        c[row * n + col] = sum;
    }
}

void cuda_check(cudaError_t status) {
    if (status != cudaSuccess) {
        throw std::runtime_error("CUDA error " + std::to_string(status));
    }
}

int main(int argc, char* argv[]) {
    try {
        if (argc != 5) {
            throw std::runtime_error("Usage: lab4 A.txt B.txt C.txt block_size");
        }

        const int tile = std::stoi(argv[4]);
        if (tile != 8 && tile != 16 && tile != 32) {
            throw std::runtime_error("Block size must be 8, 16 or 32");
        }

        const auto a = read_matrix<float>(argv[1]);
        const auto b = read_matrix<float>(argv[2]);
        require_same_size(a, b);
        const auto count = a.values.size();
        const auto bytes = count * sizeof(float);
        float* device_a;
        cuda_check(cudaMalloc(&device_a, 3 * bytes));
        float* device_b = device_a + count;
        float* device_c = device_b + count;
        cuda_check(cudaMemcpy(device_a, a.values.data(), bytes, cudaMemcpyHostToDevice));
        cuda_check(cudaMemcpy(device_b, b.values.data(), bytes, cudaMemcpyHostToDevice));

        const unsigned int side = (a.n + tile - 1) / tile;
        const dim3 grid(side, side);
        const dim3 block(tile, tile);
        cudaEvent_t start{}, stop{};
        cudaEventCreate(&start);
        cudaEventCreate(&stop);
        cudaEventRecord(start);
        switch (tile) {
            case 8:  multiply_tiled<8><<<grid, block>>>(device_a, device_b, device_c, a.n); break;
            case 16: multiply_tiled<16><<<grid, block>>>(device_a, device_b, device_c, a.n); break;
            case 32: multiply_tiled<32><<<grid, block>>>(device_a, device_b, device_c, a.n); break;
        }
        cuda_check(cudaGetLastError());
        cudaEventRecord(stop);
        cuda_check(cudaEventSynchronize(stop));
        float milliseconds;
        cuda_check(cudaEventElapsedTime(&milliseconds, start, stop));

        if (std::string(argv[3]) != "-") {
            Matrix<float> c(a.n);
            cuda_check(cudaMemcpy(c.values.data(), device_c, bytes, cudaMemcpyDeviceToHost));
            write_matrix(argv[3], c);
        }
        cudaEventDestroy(start);
        cudaEventDestroy(stop);
        cudaFree(device_a);

        write_stats(std::cout, a.n, milliseconds / 1000.0);
        std::cout << "block=" << tile << '\n' << "grid=" << side << 'x' << side << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Lab4: " << error.what() << '\n';
        return 1;
    }
}
