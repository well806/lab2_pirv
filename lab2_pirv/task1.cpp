#include "task1.h"

Task1::Task1() : cranes(5), total_arrived(0), waiting_for_crane(0), loaded_trucks(0), reserve_active(false), emergency_mode(false)
{
}

int Task1::get_load_time()
{
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(3, 6);
    return dis(gen);
}

int Task1::get_arrival_time()
{
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(1, 10);
    return dis(gen);
}

void Task1::truck(int id)
{
    int arrival_delay = get_arrival_time();
    this_thread::sleep_for(chrono::seconds(arrival_delay));

    int arrival_num = ++total_arrived;
    int position = ++waiting_for_crane;

    {
        lock_guard<mutex> lock(cout_mtx);
        cout << "Грузовик #" << id << " встал в очередь (приехал " << arrival_num << "-м, ожидает: " << position << ")" << endl;
    }

    if (waiting_for_crane.load() > 5 && !reserve_active.load())
    {
        reserve_active = true;
        lock_guard<mutex> lock(cout_mtx);
        cout << ">>> Запущен резервный кран!" << endl;
    }

    cranes.acquire();
    --waiting_for_crane;

    int load_time = get_load_time();

    if (emergency_mode.load())
    {
        load_time = load_time / 2;
    }

    {
        lock_guard<mutex> lock(cout_mtx);
        cout << "Грузовик #" << id << " начал загрузку (" << load_time << " сек)" << endl;
    }

    this_thread::sleep_for(chrono::seconds(load_time));

    {
        lock_guard<mutex> lock(cout_mtx);
        cout << "Грузовик #" << id << " завершил загрузку" << endl;
    }

    loaded_trucks++;
    cranes.release();

    if (loaded_trucks.load() < 3 && !emergency_mode.load())
    {
        emergency_mode = true;
        lock_guard<mutex> lock(cout_mtx);
        cout << ">>> Аварийная загрузка активирована!" << endl;
    }
}

void Task1::monitor()
{
    while (loaded_trucks.load() < 10)
    {
        this_thread::sleep_for(chrono::seconds(1));
        {
            lock_guard<mutex> lock(cout_mtx);
            cout << "[Монитор] Загружено: " << loaded_trucks.load() << "/10, Ожидает кран: " << waiting_for_crane.load() << ", Всего приехало: " << total_arrived.load() << endl;
        }
    }
}

void Task1::run()
{
    cout << "=== Задача 1: Интеллектуальная система распределения грузовиков ===" << endl << endl;

    thread monitor_thread(&Task1::monitor, this);

    vector<thread> trucks;
    for (int i = 0; i < 10; i++)
    {
        trucks.emplace_back(&Task1::truck, this, i + 1);
    }

    for (int i = 0; i < 10; i++)
    {
        trucks[i].join();
    }

    monitor_thread.join();

    cout << "\nВсе 10 грузовиков загружены." << endl;
    cout << "Резервный кран: " << (reserve_active.load() ? "Активен" : "Не использовался") << endl;
    cout << "Аварийный режим: " << (emergency_mode.load() ? "Активен" : "Не использовался") << endl;
}
