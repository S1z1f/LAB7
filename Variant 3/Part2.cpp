#include <iostream>             
#include <vector>               
#include <thread>               // Подключение класса std::thread и пространства имен std::this_thread
#include <mutex>                // Подключение мьютексов и блокировок (mutex, lock_guard, unique_lock)
#include <condition_variable>   // Подключение условной переменной (condition_variable) для сигналов между потоками
#include <string>               
#include <chrono>               // Подключение утилит для работы со временем (milliseconds)
#include <cstdlib>              // Подключение функций ГПСЧ (rand, srand)
#include <ctime>                // Подключение функции time() для инициализации генератора случайных чисел
#include <windows.h>            

using namespace std;            

mutex printMut;                 // Мьютекс для защиты общего ресурса (консоли) от одновременной записи
mutex cvMut;                    // Мьютекс для синхронизации доступа к общим переменным условной переменной
condition_variable con_var;     // Условная переменная для передачи сигналов от дочерних потоков главному

bool threadFinished = false;    // Флаг готовности события (защита от ложных пробуждений, как в п. 14.4 лекции)
string lastFinishedName = "";   // Общая переменная для передачи имени потока, завершившего работу

// Потоковая функция сортировки участка [startIdx, endIdx) и синхронизированного вывода
// useLockGuard: true — использовать std::lock_guard, false — использовать явные lock()/unlock()
void sortAndPrintSync(string threadName, vector<double>& arr, int startIdx, int endIdx, bool useLockGuard)
{
    // --- Этап 1: Сортировка методом прямого выбора ---
    for (int i = startIdx; i < endIdx - 1; ++i) // Проходим по элементам участка до предпоследнего
    {
        int minIdx = i;                         // Считаем текущий элемент минимальным
        for (int j = i + 1; j < endIdx; ++j)    // Ищем наименьший элемент в оставшейся части
        {
            if (arr[j] < arr[minIdx])           // Если найден элемент меньше текущего минимума
                minIdx = j;                     // Запоминаем его индекс
        }
        if (minIdx != i)                        // Если минимальный элемент не на своем месте
            swap(arr[i], arr[minIdx]);          // Меняем элементы местами
    }

    // --- Этап 2: Синхронизированный вывод (имя потока и значение в одну строку без разрывов) ---
    for (int i = startIdx; i < endIdx; ++i)
    {
        if (useLockGuard)
        {
            // Вариант 2 (из лекции): автоматическая блокировка RAII через std::lock_guard
            // Конструктор захватывает printMut, а деструктор автоматически освободит его в конце итерации '}'
            lock_guard<mutex> lock(printMut);
            cout << endl << threadName << " ";                  // Печатаем имя потока с новой строки
            this_thread::sleep_for(chrono::milliseconds(10));   // Задержка 10 мс: другие потоки ждут и не рвут строку
            cout << arr[i];                                     // Дописываем значение элемента в ту же строку
        } // Здесь объект lock уничтожается и автоматически разблокирует printMut
        else
        {
            // Вариант 1 (из лекции): ручное управление мьютексом через lock() и unlock()
            printMut.lock();                                    // Явно захватываем мьютекс (остальные потоки блокируются)
            cout << endl << threadName << " ";                  // Печатаем имя потока
            this_thread::sleep_for(chrono::milliseconds(10));   // Задержка 10 мс внутри критической секции
            cout << arr[i];                                     // Печатаем значение элемента
            printMut.unlock();                                  // Явно освобождаем мьютекс для других потоков
        }
    }

    // --- Этап 3: Оповещение главного потока о завершении работы ---
    {
        unique_lock<mutex> lk(cvMut);       // Захватываем мьютекс условной переменной перед проверкой флага
        while (threadFinished)              // Если главный поток еще не обработал сигнал от предыдущего потока —
        {
            con_var.wait(lk);               // временно отпускаем cvMut и ждем, пока главный поток не сбросит флаг
        }
        lastFinishedName = threadName;      // Записываем имя текущего потока для главного потока
        threadFinished = true;              // Поднимаем флаг: событие (завершение потока) произошло
    }                                       // Выходим из блока — unique_lock автоматически освобождает cvMut
    con_var.notify_all();                   // Отправляем сигнал пробуждения ожидающему главному потоку
}

// Функция главного потока для приема одного оповещения от любого дочернего потока
void waitForChildNotification()
{
    unique_lock<mutex> lk(cvMut);           // Захватываем мьютекс cvMut (требуется для работы con_var.wait)
    while (!threadFinished)                 // Пока ни один дочерний поток не поднял флаг завершения —
    {
        con_var.wait(lk);                   // усыпляем главный поток (мьютекс cvMut при этом временно освобождается)
    }

    // Блок вывода сообщения в консоль (защищаем консоль мьютексом printMut)
    {
        lock_guard<mutex> pLock(printMut);  // Блокируем консоль, чтобы не перемешать вывод с еще работающим потоком
        cout << endl << "[Главный поток]: Получено оповещение о завершении от " << lastFinishedName;
    }                                       // Освобождаем printMut

    threadFinished = false;                 // Сбрасываем флаг обратно в false для приема следующего сигнала
    lk.unlock();                            // Разблокируем мьютекс cvMut перед отправкой ответного сигнала
    con_var.notify_all();                   // Будим другой дочерний поток, если он ждал очереди на отправку оповещения
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);            // Устанавливаем кодировку вывода консоли Windows в UTF-8
    SetConsoleCP(CP_UTF8);                  // Устанавливаем кодировку ввода консоли Windows в UTF-8
    srand(static_cast<unsigned int>(time(0))); // Инициализируем генератор случайных чисел текущим временем

    const int N = 20;                       // Размер массива (20 элементов)
    vector<double> arr(N);                  // Создаем вектор вещественных чисел

    cout << "Исходный массив:" << endl;
    for (int i = 0; i < N; ++i)
    {
        arr[i] = (rand() % 1000) / 10.0;    // Заполняем случайными вещественными числами от 0.0 до 99.9
        cout << arr[i] << " ";              // Выводим исходный массив на экран
    }
    cout << "\n";

    // Переключатель способа синхронизации консоли по заданию:
    // false — явный mutex (lock/unlock)
    // true  — блокировка std::lock_guard
    bool useLockGuard = true;

    // Запускаем 1-й поток (сортирует индексы [0, N/2)) и 2-й поток (сортирует индексы [N/2, N))
    // ref(arr) передает вектор по ссылке, чтобы оба потока сортировали один и тот же массив
    thread th1(sortAndPrintSync, "thread1", ref(arr), 0, N / 2, useLockGuard);
    thread th2(sortAndPrintSync, "thread2", ref(arr), N / 2, N, useLockGuard);

    // Главный поток через условную переменную дважды принимает оповещения (от th1 и th2)
    waitForChildNotification();
    waitForChildNotification();

    // Системное ожидание полного завершения системных ресурсов потоков th1 и th2
    th1.join();
    th2.join();

    // После завершения первых двух потоков запускаем 3-й поток для полной сортировки всего массива [0, N)
    thread th3(sortAndPrintSync, "thread3", ref(arr), 0, N, useLockGuard);

    // Главный поток принимает оповещение от 3-го потока через условную переменную
    waitForChildNotification();

    // Дожидаемся системного завершения 3-го потока
    th3.join();

    // Итоговое сообщение главного потока
    cout << endl << endl << "[Главный поток]: Все дочерние потоки завершены. Конец работы." << endl;
    return 0;                               
}
