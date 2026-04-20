#include "task2.h"

Task2::Task2() : accelerators(3), processed_frames(0), accelerator_failed(false), active_accelerators(3), failed_accelerator_id(-1),
    frame_queue([](const Frame& a, const Frame& b)
    {
        return a.priority > b.priority;
    })
{
}

int Task2::get_process_time()
{
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(1, 3);
    return dis(gen);
}

void Task2::camera(int id)
{
    for (int i = 0; i < 5; i++)
    {
        int frame_num = id * 5 + i;
        int priority = (frame_num % 2 == 0) ? 1 : 2;

        {
            lock_guard<mutex> lock(queue_mtx);
            frame_queue.push({frame_num, priority, id});
        }

        {
            lock_guard<mutex> lock(cout_mtx);
            cout << "Камера " << id << ": кадр #" << frame_num << " (приоритет " << priority << ")" << endl;
        }

        this_thread::sleep_for(chrono::milliseconds(500));
    }
}

void Task2::processor(int id)
{
    while (processed_frames.load() < 30)
    {
        if (accelerator_failed.load() && failed_accelerator_id.load() == id)
        {
            {
                lock_guard<mutex> lock(cout_mtx);
                cout << "Процессор " << id << ": ускоритель неисправен, завершение работы" << endl;
            }
            break;
        }

        Frame frame;
        {
            lock_guard<mutex> lock(queue_mtx);
            if (frame_queue.empty())
            {
                this_thread::sleep_for(chrono::milliseconds(100));
                continue;
            }
            frame = frame_queue.top();
            frame_queue.pop();
        }

        accelerators.acquire();

        if (accelerator_failed.load() && failed_accelerator_id.load() == id)
        {
            accelerators.release();
            {
                lock_guard<mutex> lock(cout_mtx);
                cout << "Процессор " << id << ": ускоритель неисправен, завершение работы" << endl;
            }
            break;
        }

        {
            lock_guard<mutex> lock(cout_mtx);
            cout << "Процессор " << id << ": обрабатывает кадр #" << frame.id << " (приоритет " << frame.priority << ")" << endl;
        }

        int process_time = get_process_time();
        this_thread::sleep_for(chrono::seconds(process_time));

        {
            lock_guard<mutex> lock(cout_mtx);
            cout << "Процессор " << id << ": кадр #" << frame.id << " обработан" << endl;
        }

        accelerators.release();
        processed_frames++;
    }
}

void Task2::monitor()
{
    while (processed_frames.load() < 30)
    {
        this_thread::sleep_for(chrono::seconds(2));
        {
            lock_guard<mutex> lock(cout_mtx);
            cout << "[Монитор] Обработано: " << processed_frames.load() << "/30, Активно ускорителей: " << active_accelerators.load() << endl;
        }

        if (!accelerator_failed.load() && processed_frames.load() > 15)
        {
            accelerator_failed = true;
            failed_accelerator_id = 3;
            active_accelerators--;
            accelerators.acquire();
            {
                lock_guard<mutex> lock(cout_mtx);
                cout << ">>> Ускоритель #3 вышел из строя! Перераспределение задач..." << endl;
            }
        }
    }
}

void Task2::run()
{
    cout << "=== Задача 2: Адаптивная многопоточная обработка видеопотоков ===" << endl << endl;

    thread monitor_thread(&Task2::monitor, this);

    vector<thread> cameras;
    for (int i = 0; i < 6; i++)
    {
        cameras.emplace_back(&Task2::camera, this, i + 1);
    }

    vector<thread> processors;
    for (int i = 0; i < 3; i++)
    {
        processors.emplace_back(&Task2::processor, this, i + 1);
    }

    for (int i = 0; i < 6; i++)
    {
        cameras[i].join();
    }

    for (int i = 0; i < 3; i++)
    {
        processors[i].join();
    }

    monitor_thread.join();

    cout << "\nВсе 30 кадров обработаны." << endl;
    cout << "Активных ускорителей: " << active_accelerators.load() << "/3" << endl;
}
