#include <iostream>
#include <fstream>
#include <thread>
#include <mutex>
#include <string>
#include <sstream>
#include <vector>
#include <chrono>

template<typename T>
class Logger {
    std::ofstream log_file;
    std::mutex mtx;

public:
    Logger(const std::string& filename) {
        log_file.open(filename, std::ios::app);
    }

    ~Logger() {
        if (log_file.is_open()) log_file.close();
    }

    void log(const T& message) {
        auto format_message = [](const T& msg, std::thread::id tid) -> std::string {
            std::ostringstream oss;
            oss << "[thread " << tid << "] " << msg;
            return oss.str();
            };

        std::lock_guard<std::mutex> lock(mtx);
        std::string formatted = format_message(message, std::this_thread::get_id());
        std::cout << formatted << std::endl;
        if (log_file.is_open()) {
            log_file << formatted << std::endl;
            log_file.flush();
        }
    }
};

template<>
class Logger<std::string> {
    std::ofstream log_file;
    std::mutex mtx;

public:
    Logger(const std::string& filename) {
        log_file.open(filename, std::ios::app);
    }

    ~Logger() {
        if (log_file.is_open()) log_file.close();
    }

    void log(const std::string& message) {
        std::lock_guard<std::mutex> lock(mtx);

        std::ostringstream oss;
        oss << std::this_thread::get_id();
        std::string thread_id_str = oss.str();

        std::string formatted = "[thread " + thread_id_str + "] " + message;

        std::cout << formatted << std::endl;
        if (log_file.is_open()) {
            log_file << formatted << std::endl;
            log_file.flush();
        }
    }
};

void run_task4() {
    Logger<std::string> logger("log.txt");

    std::vector<std::thread> threads;
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back([&logger, i]() {
            for (int j = 0; j < 3; ++j) {
                logger.log("message from thread " + std::to_string(i) + ", number " + std::to_string(j));
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            });
    }

    for (auto& t : threads) {
        t.detach();
    }

    std::this_thread::sleep_for(std::chrono::seconds(2));
    std::cout << "\n Task 4: Logging completed. Check log.txt " << std::endl;
}