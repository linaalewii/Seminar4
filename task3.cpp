#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>

template<typename T>
class Buffer {
    std::vector<T> buffer;
    size_t capacity;
    std::mutex mtx;
    std::condition_variable not_full;
    std::condition_variable not_empty;

public:
    Buffer(size_t cap) : capacity(cap) {}

    void produce(T value, int producer_id) {
        std::unique_lock<std::mutex> lock(mtx);
        not_full.wait(lock, [this]() { return buffer.size() < capacity; });

        buffer.push_back(value);
        std::cout << "Producer " << producer_id << " ("
            << std::this_thread::get_id() << ") added: " << value
            << " (buffer size: " << buffer.size() << ")" << std::endl;

        not_empty.notify_one();
        std::this_thread::yield();
    }

    T consume(int consumer_id) {
        std::unique_lock<std::mutex> lock(mtx);
        not_empty.wait(lock, [this]() { return !buffer.empty(); });

        T value = buffer.back();
        buffer.pop_back();
        std::cout << "Consumer " << consumer_id << " ("
            << std::this_thread::get_id() << ") removed: " << value
            << " (buffer size: " << buffer.size() << ")" << std::endl;

        not_full.notify_one();
        std::this_thread::yield();
        return value;
    }
};

void run_task3() {
    const size_t BUFFER_SIZE = 5;
    const int NUM_PRODUCERS = 3;
    const int NUM_CONSUMERS = 3;
    const int ITEMS_PER_PRODUCER = 5;

    Buffer<int> buffer(BUFFER_SIZE);
    std::vector<std::thread> threads;

    for (int i = 0; i < NUM_PRODUCERS; ++i) {
        threads.emplace_back([&buffer, i]() {
            for (int j = 0; j < ITEMS_PER_PRODUCER; ++j) {
                int value = i * 100 + j;
                buffer.produce(value, i);
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            });
    }

    for (int i = 0; i < NUM_CONSUMERS; ++i) {
        threads.emplace_back([&buffer, i]() {
            for (int j = 0; j < ITEMS_PER_PRODUCER; ++j) {
                buffer.consume(i);
                std::this_thread::sleep_for(std::chrono::milliseconds(80));
            }
            });
    }

    for (auto& t : threads) {
        t.detach();
    }

    std::this_thread::sleep_for(std::chrono::seconds(5));
    std::cout << "\n Task 3: Producer-Consumer completed " << std::endl;
}