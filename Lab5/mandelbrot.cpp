#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr int width = 1600;
constexpr int height = 1200;
constexpr int max_iterations = 256;

using Clock = std::chrono::steady_clock;
using Image = std::vector<std::uint16_t>;

struct View {
    double left;
    double right;
    double bottom;
    double top;
};

constexpr View views[] = {
    {-2.0, 1.0, -1.0, 1.0},
    {-1.016, -0.971, 0.285, 0.315},
};

int escape_iterations(double real, double imag) {
    double x = 0.0;
    double y = 0.0;
    int count = 0;
    while (count < max_iterations && x * x + y * y <= 4.0) {
        const double next_x = x * x - y * y + real;
        y = 2.0 * x * y + imag;
        x = next_x;
        ++count;
    }
    return count;
}

void render_rows(const View& view, Image& pixels, int first, int end, int step) {
    const double dx = (view.right - view.left) / width;
    const double dy = (view.top - view.bottom) / height;
    for (int row = first; row < end; row += step) {
        const double imag = view.top - row * dy;
        for (int col = 0; col < width; ++col) {
            const double real = view.left + col * dx;
            pixels[row * width + col] = static_cast<std::uint16_t>(escape_iterations(real, imag));
        }
    }
}

double elapsed(Clock::time_point start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}

void render(const View& view, Image& pixels, std::vector<double>& worker_times, bool cyclic) {
    const int threads = static_cast<int>(worker_times.size());
    auto worker = [&](int id) {
        const auto start = Clock::now();
        if (cyclic) {
            render_rows(view, pixels, id, height, threads);
        } else {
            render_rows(view, pixels, id * height / threads, (id + 1) * height / threads, 1);
        }
        worker_times[id] = elapsed(start);
    };

    std::vector<std::thread> workers;
    workers.reserve(threads - 1);
    try {
        for (int id = 1; id < threads; ++id) {
            workers.emplace_back(worker, id);
        }
    } catch (...) {
        for (auto& thread : workers) {
            thread.join();
        }
        throw;
    }
    worker(0);
    for (auto& thread : workers) {
        thread.join();
    }
}

void write_ppm(const char* path, const Image& pixels) {
    std::ofstream output(path, std::ios::binary);
    output.exceptions(std::ios::failbit | std::ios::badbit);
    output << "P6\n" << width << ' ' << height << "\n255\n";
    for (const int count : pixels) {
        const auto gray = static_cast<unsigned char>(
            count == max_iterations ? 0 : 255 * std::sqrt(static_cast<double>(count) / max_iterations));
        const unsigned char rgb[] = {gray, gray, gray};
        output.write(reinterpret_cast<const char*>(rgb), sizeof rgb);
    }
    output.close();
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 4 && argc != 5) {
        std::cerr << "Usage: mandelbrot <view: 1 or 2> <threads> <blocks|cyclic> [image.ppm]\n";
        return 1;
    }

    try {
        const int view = std::stoi(argv[1]);
        const int threads = std::stoi(argv[2]);
        const std::string layout = argv[3];
        if (view < 1 || view > 2 || threads < 1 || threads > height ||
            (layout != "blocks" && layout != "cyclic")) {
            throw std::runtime_error("Invalid view, thread count or row layout");
        }

        Image pixels(width * height);
        std::vector<double> worker_times(threads);
        const auto start = Clock::now();
        render(views[view - 1], pixels, worker_times, layout == "cyclic");
        const double seconds = elapsed(start);

        if (threads > 1) {
            Image serial(width * height);
            render_rows(views[view - 1], serial, 0, height, 1);
            if (pixels != serial) {
                throw std::runtime_error("Parallel image differs from the serial image");
            }
        }
        if (argc == 5) {
            write_ppm(argv[4], pixels);
        }

        std::cout << std::setprecision(10) << "time_sec=" << seconds << "\nworker_times_sec=";
        for (int id = 0; id < threads; ++id) {
            std::cout << worker_times[id] << (id + 1 < threads ? ',' : '\n');
        }
    } catch (const std::exception& error) {
        std::cerr << "Lab5: " << error.what() << '\n';
        return 1;
    }
}
