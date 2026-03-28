#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <random>
#include <chrono>
#include <memory>

template<typename T>
class Account {
    T balance;
    std::mutex mtx;

public:
    Account(T initial = 0) : balance(initial) {}

    T get_balance() {
        std::lock_guard<std::mutex> lock(mtx);
        return balance;
    }

    void deposit(T amount) {
        std::lock_guard<std::mutex> lock(mtx);
        balance += amount;
    }

    bool withdraw(T amount) {
        std::lock_guard<std::mutex> lock(mtx);
        if (balance >= amount) {
            balance -= amount;
            return true;
        }
        return false;
    }

    std::mutex& get_mutex() { return mtx; }
};

template<typename T>
class Bank {
    std::vector<std::unique_ptr<Account<T>>> accounts;
    std::mutex global_mtx;
    std::condition_variable cv;

public:
    Bank(int num_accounts, T initial_balance) {
        for (int i = 0; i < num_accounts; ++i) {
            accounts.push_back(std::make_unique<Account<T>>(initial_balance));
        }
    }

    void transfer(int from, int to, T amount, int thread_id) {
        auto transfer_logic = [&]() -> bool {
            if (accounts[from]->withdraw(amount)) {
                accounts[to]->deposit(amount);
                return true;
            }
            return false;
            };

        bool success = false;
        while (!success) {
            {
                std::unique_lock<std::mutex> lock(accounts[from]->get_mutex());
                if (accounts[from]->get_balance() >= amount) {
                    success = transfer_logic();
                }
                else {
                    std::unique_lock<std::mutex> wait_lock(global_mtx);
                    cv.wait_for(wait_lock, std::chrono::milliseconds(10));
                }
            }
            if (!success) std::this_thread::yield();
        }

        cv.notify_all();
        std::cout << "Thread " << std::this_thread::get_id()
            << " transferred " << amount << " from account " << from
            << " to account " << to << std::endl;
    }

    T total_balance() {
        T total = 0;
        for (auto& acc : accounts) {
            total += acc->get_balance();
        }
        return total;
    }
};

void run_task2() {
    std::cout << " Task 2: Multithreaded Bank with Transfers " << std::endl;

    const int NUM_ACCOUNTS = 5;
    const int INITIAL_BALANCE = 1000;
    const int NUM_TRANSFERS = 20;

    Bank<int> bank(NUM_ACCOUNTS, INITIAL_BALANCE);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> acc_dist(0, NUM_ACCOUNTS - 1);
    std::uniform_int_distribution<> amount_dist(50, 300);

    std::vector<std::thread> threads;
    for (int i = 0; i < NUM_TRANSFERS; ++i) {
        threads.emplace_back([&bank, &acc_dist, &amount_dist, &gen, i]() {
            int from = acc_dist(gen);
            int to = acc_dist(gen);
            while (from == to) to = acc_dist(gen);
            int amount = amount_dist(gen);
            bank.transfer(from, to, amount, i);
            });
    }

    for (auto& t : threads) {
        t.detach();
    }

    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::cout << "\nTotal balance across all accounts: "
        << bank.total_balance()  << std::endl;
    std::cout << "Expected: " << NUM_ACCOUNTS * INITIAL_BALANCE << std::endl;
}