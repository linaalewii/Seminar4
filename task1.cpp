#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <numeric>

template<typename T>
class ParallelSum {
    std::vector<T> data;
    size_t n_threads;
    T total_sum;
    std::mutex mtx;
    std::condition_variable cv;
    size_t completed_threads;

public:
    ParallelSum(const std::vector<T>& d, size_t n)
        : data(d), n_threads(n), total_sum(0), completed_threads(0) {}

    T compute_sum() {
        size_t chunk_size = data.size() / n_threads;
        std::vector<std::thread> threads;
        completed_threads = 0;

        for (size_t i = 0; i < n_threads; ++i) {
            size_t start = i * chunk_size;
            size_t end = (i == n_threads - 1) ? data.size() : start + chunk_size;

            std::thread t([this, start, end]() {
                T local_sum = 0;
                for (size_t j = start; j < end; ++j) {
                    local_sum += data[j];
                    if (j % 1000 == 0) std::this_thread::yield();
                }

                std::cout << "Thread " << std::this_thread::get_id()
                    << " segment sum [" << start << ", " << end << ") = "
                    << local_sum << std::endl;

                {
                    std::lock_guard<std::mutex> lock(mtx);
                    total_sum += local_sum;
                    ++completed_threads;
                }
                cv.notify_one();
                });
            threads.push_back(std::move(t));
        }

        for (auto& t : threads) {
            t.detach();
        }

        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this]() { return completed_threads == n_threads; });

        return total_sum;
    }
};

void run_task1() {
    const size_t SIZE = 1000000;
    std::vector<int> data(SIZE);
    for (size_t i = 0; i < SIZE; ++i) data[i] = i % 100;

    std::cout << "Task 1: Parallel Array Summation " << std::endl;
    ParallelSum<int> summer(data, 4);
    int result = summer.compute_sum();

    std::cout << "\nTotal sum: " << result <<  std::endl;
}