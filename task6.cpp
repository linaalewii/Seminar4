#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <chrono>

template<typename T>
class MatrixProcessor {
    std::vector<std::vector<T>> matrix;
    size_t n_threads;
    std::mutex mtx;
    std::condition_variable cv;
    size_t completed_threads;
    size_t processed_elements;
    size_t total_elements;

public:
    MatrixProcessor(const std::vector<std::vector<T>>& mat, size_t threads)
        : matrix(mat), n_threads(threads), completed_threads(0),
        processed_elements(0) {
        total_elements = matrix.size() * (matrix.empty() ? 0 : matrix[0].size());
    }

    void apply(std::function<T(T)> func) {
        size_t rows = matrix.size();
        if (rows == 0) return;
        size_t cols = matrix[0].size();
        size_t total = rows * cols;
        size_t chunk_size = total / n_threads;

        completed_threads = 0;
        processed_elements = 0;
        std::vector<std::thread> threads;

        for (size_t t = 0; t < n_threads; ++t) {
            size_t start_idx = t * chunk_size;
            size_t end_idx = (t == n_threads - 1) ? total : start_idx + chunk_size;

            threads.emplace_back([this, start_idx, end_idx, rows, cols, func, t]() {
                std::cout << "Thread " << std::this_thread::get_id()
                    << " started segment [" << start_idx << ", " << end_idx << ")" << std::endl;

                size_t processed = 0;
                for (size_t idx = start_idx; idx < end_idx; ++idx) {
                    size_t i = idx / cols;
                    size_t j = idx % cols;
                    matrix[i][j] = func(matrix[i][j]);
                    processed++;

                    if (processed % 1000 == 0) {
                        std::this_thread::yield();
                    }
                }

                std::cout << "Thread " << std::this_thread::get_id()
                    << " completed segment" << std::endl;

                {
                    std::lock_guard<std::mutex> lock(mtx);
                    processed_elements += processed;
                    ++completed_threads;
                }
                cv.notify_one();
                });
        }

        for (auto& t : threads) {
            t.detach();
        }

        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this]() { return completed_threads == n_threads; });
    }

    void print() const {
        for (const auto& row : matrix) {
            for (const auto& val : row) {
                std::cout << val << " ";
            }
            std::cout << std::endl;
        }
    }
};

void run_task6() {
    const size_t ROWS = 10;
    const size_t COLS = 10;
    std::vector<std::vector<int>> matrix(ROWS, std::vector<int>(COLS));

    for (size_t i = 0; i < ROWS; ++i) {
        for (size_t j = 0; j < COLS; ++j) {
            matrix[i][j] = i * COLS + j;
        }
    }

    std::cout << "=== Task 6: Matrix Processor ===" << std::endl;
    std::cout << "Original matrix (corner):" << std::endl;
    for (size_t i = 0; i < 3; ++i) {
        for (size_t j = 0; j < 3; ++j) {
            std::cout << matrix[i][j] << " ";
        }
        std::cout << "..." << std::endl;
    }

    MatrixProcessor<int> processor(matrix, 4);
    processor.apply([](int x) { return x * x; });

    std::cout << "\nMatrix after applying x^2 (corner):" << std::endl;
    for (size_t i = 0; i < 3; ++i) {
        for (size_t j = 0; j < 3; ++j) {
            std::cout << matrix[i][j] << " ";
        }
        std::cout << "..." << std::endl;
    }
}