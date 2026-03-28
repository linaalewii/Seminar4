#include <iostream>
#include <map>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <random>
#include <string>

template<typename Key, typename Value>
class Cache {
    std::map<Key, Value> data;
    std::mutex mtx;
    std::condition_variable cv;

public:
    void set(const Key& key, const Value& value) {
        std::lock_guard<std::mutex> lock(mtx);
        data[key] = value;
        std::cout << "[thread " << std::this_thread::get_id()
            << "] key installed " << key << " = " << value << std::endl;
        cv.notify_all();
        std::this_thread::yield();
    }

    Value get(const Key& key) {
        std::unique_lock<std::mutex> lock(mtx);

        cv.wait(lock, [this, &key]() {
            return data.find(key) != data.end();
            });
        Value result = data[key];
        std::cout << "[thread " << std::this_thread::get_id()
            << "] key received " << key << " = " << result << std::endl;
        std::this_thread::yield();
        return result;
    }

    void print_all() {
        std::lock_guard<std::mutex> lock(mtx);
        std::cout << "\n Current cache state " << std::endl;
        for (const auto& pair : data) {
            std::cout << "  " << pair.first << " -> " << pair.second << std::endl;
        }
    }
};

void run_task5() {
    Cache<int, std::string> cache;

    std::vector<std::thread> threads;

    for (int i = 0; i < 3; ++i) {
        threads.emplace_back([&cache, i]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(100 * i));
            std::string value = cache.get(i + 1);
            });
    }

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> delay(200, 800);

    for (int i = 1; i <= 3; ++i) {
        threads.emplace_back([&cache, i, &delay, &gen]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(delay(gen)));
            cache.set(i, "value_" + std::to_string(i));
            });
    }

    for (auto& t : threads) {
        t.detach();
    }

    std::this_thread::sleep_for(std::chrono::seconds(3));
    cache.print_all();
}