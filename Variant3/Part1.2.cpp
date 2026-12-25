#include <iostream>     
#include <vector>       
#include <future>       // Подключение высокоуровневой многопоточности (std::async, std::future)
#include <thread>       // Подключение библиотеки потоков (для функции sleep_for)
#include <string>      
#include <chrono>       // Подключение библиотеки для работы со временем (milliseconds)
#include <cstdlib>      // Подключение функций генератора случайных чисел (rand, srand)
#include <ctime>        // Подключение функции time() для инициализации ГПСЧ
#include <windows.h>    

using namespace std;    

// Единая потоковая функция для сортировки участка массива [startIdx, endIdx) и его вывода
// threadName — имя потока, arr — ссылка на общий массив, useDelay — флаг задержки
void sortAndPrint(string threadName, vector<double>& arr, int startIdx, int endIdx, bool useDelay)
{
    // --- Этап 1: Сортировка методом прямого выбора ---
    // Внешний цикл проходит по всем элементам диапазона до предпоследнего
    for (int i = startIdx; i < endIdx - 1; ++i)
    {
        int minIdx = i; // Предполагаем, что текущий элемент минимальный

        // Внутренний цикл ищет реальный минимальный элемент в оставшейся неотсортированной части
        for (int j = i + 1; j < endIdx; ++j)
        {
            if (arr[j] < arr[minIdx]) // Если найден элемент меньше текущего минимума
                minIdx = j;           // Запоминаем его индекс
        }

        // Если минимальный элемент оказался не на своей позиции, меняем их местами
        if (minIdx != i)
            swap(arr[i], arr[minIdx]);
    }

    // --- Этап 2: Вывод отсортированной части массива ---
    for (int i = startIdx; i < endIdx; ++i)
    {
        // С новой строки выводим имя текущего потока и пробел
        cout << "\n" << threadName << " ";

        // Если включен режим задержки (по условию лабораторной работы)
        if (useDelay)
        {
            // Приостанавливаем выполнение текущего потока на 10 миллисекунд
            this_thread::sleep_for(chrono::milliseconds(10));
        }

        // Выводим значение элемента массива
        cout << arr[i];
    }
}

int main()
{
    SetConsoleOutputCP(CP_UTF8); 
    SetConsoleCP(CP_UTF8);       

    // Инициализируем генератор случайных чисел текущим системным временем
    srand(static_cast<unsigned int>(time(0)));

    const int N = 20;            // Задаем размер массива (20 элементов)
    vector<double> arr(N);       // Создаем вектор вещественных чисел размером N

    cout << "Исходный массив:\n";
    // Заполняем массив случайными вещественными числами и выводим его на экран
    for (int i = 0; i < N; ++i)
    {
        arr[i] = (rand() % 1000) / 10.0; // Генерируем число от 0.0 до 99.9
        cout << arr[i] << " ";           // Выводим элемент через пробел
    }
    cout << "\n";

    bool useDelay = true; // Флаг: true — включить задержку 10 мс между именем и значением, false — выключить

    // Асинхронно запускаем 1-й поток (сортирует первую половину: индексы от 0 до N/2)
    // launch::async гарантирует запуск в отдельном потоке, ref(arr) передает массив по ссылке
    future<void> f1 = async(launch::async, sortAndPrint, "thread1", ref(arr), 0, N / 2, useDelay);

    // Асинхронно запускаем 2-й поток (сортирует вторую половину: индексы от N/2 до N)
    future<void> f2 = async(launch::async, sortAndPrint, "thread2", ref(arr), N / 2, N, useDelay);

    // Блокируем главный поток и ждем завершения работы 1-го и 2-го потоков
    f1.get();
    f2.get();

    // После того как обе половины отсортированы, запускаем 3-й поток для полной сортировки всего массива [0, N)
    future<void> f3 = async(launch::async, sortAndPrint, "thread3", ref(arr), 0, N, useDelay);

    // Ждем завершения работы 3-го потока
    f3.get();

    // Выводим финальное сообщение главного потока о завершении программы
    cout << endl << endl << "Работа программы завершена." << endl;

    return 0; // Успешное завершение программы
}
