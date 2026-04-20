#pragma once
#include <iostream>
#include <thread>
#include <mutex>
#include <semaphore>
#include <vector>
#include <chrono>
#include <atomic>
#include <random>

using namespace std;

class Task1
{
private:
    counting_semaphore<5> cranes;
    mutex mtx;
    mutex cout_mtx;
    atomic<int> total_arrived;
    atomic<int> waiting_for_crane;
    atomic<int> loaded_trucks;
    atomic<bool> reserve_active;
    atomic<bool> emergency_mode;

    int get_load_time();
    int get_arrival_time();
    void truck(int id);
    void monitor();

public:
    Task1();
    void run();
};
