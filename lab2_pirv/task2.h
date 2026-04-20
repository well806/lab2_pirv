#pragma once
#include <iostream>
#include <thread>
#include <mutex>
#include <semaphore>
#include <vector>
#include <queue>
#include <chrono>
#include <atomic>
#include <random>
#include <functional>

using namespace std;

struct Frame
{
    int id;
    int priority;
    int camera_id;
};

class Task2
{
private:
    counting_semaphore<3> accelerators;
    mutex mtx;
    mutex cout_mtx;
    mutex queue_mtx;
    priority_queue<Frame, vector<Frame>, function<bool(const Frame&, const Frame&)>> frame_queue;
    atomic<int> processed_frames;
    atomic<bool> accelerator_failed;
    atomic<int> active_accelerators;
    atomic<int> failed_accelerator_id;

    int get_process_time();
    void camera(int id);
    void processor(int id);
    void monitor();

public:
    Task2();
    void run();
};
