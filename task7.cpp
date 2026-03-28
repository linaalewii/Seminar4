#include <iostream>
#include <queue>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <random>
#include <string>

template<typename T>
struct PriorityItem {
    T value;
    int priority;

    bool operator<(const PriorityItem& other) const {
        return priority < other.priority;
    }
};

template<typename T>
class PriorityQueue {
    std::priority_queue<PriorityItem<T>> queue;
    std::mutex mtx;
    std::condition_variable cv;
    bool stopped;

public:
    PriorityQueue() : stopped(false) {}

    void push(T value, int priority) {
        std::lock_guard<std::mutex> lock(mtx);
        queue.push({ value, priority });
        std::cout << "[Thread " << std::this_thread::get_id()
            << "] Item added " << value
            << " with priority " << priority << std::endl;
        cv.notify_one();
        std::this_thread::yield();
    }

    T pop() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this]() {
            return !queue.empty() || stopped;
            });

        if (stopped && queue.empty()) {
            throw std::runtime_error("Queue is stopped and empty");
        }

        T value = queue.top().value;
        queue.pop();
        std::cout << "[Thread " << std::this_thread::get_id()
            << "] Element extracted " << value << std::endl;
        std::this_thread::yield();
        return value;
    }

    void stop() {
        std::lock_guard<std::mutex> lock(mtx);
        stopped = true;
        cv.notify_all();
    }

    bool empty() {
        std::lock_guard<std::mutex> lock(mtx);
        return queue.empty();
    }
};

void run_task7() {
    PriorityQueue<std::string> pq;
    std::vector<std::thread> threads;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> priority_dist(1, 10);
    std::uniform_int_distribution<> delay_dist(100, 500);

    for (int i = 0; i < 4; ++i) {
        threads.emplace_back([&pq, i, &priority_dist, &delay_dist, &gen]() {
            for (int j = 0; j < 3; ++j) {
                int priority = priority_dist(gen);
                std::string value = "Task_" + std::to_string(i) + "_" + std::to_string(j);
                pq.push(value, priority);
                std::this_thread::sleep_for(std::chrono::milliseconds(delay_dist(gen)));
            }
            });
    }

    for (int i = 0; i < 3; ++i) {
        threads.emplace_back([&pq, i]() {
            for (int j = 0; j < 4; ++j) {
                try {
                    std::string value = pq.pop();
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                }
                catch (const std::exception& e) {
                    break;
                }
            }
            });
    }

    std::this_thread::sleep_for(std::chrono::seconds(5));
    pq.stop();

    for (auto& t : threads) {
        t.join();
    }

    std::cout << "\n=== Task 7: Priority Queue completed ===" << std::endl;
}