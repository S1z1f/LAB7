#include <iostream>     
#include <vector>       
#include <thread>       // Подключение класса std::thread и пространства имен std::this_thread
#include <string>       
#include <chrono>       // Подключение утилит для работы со временем (milliseconds)
#include <cstdlib>      // Подключение функций генерации случайных чисел (rand, srand)
#include <ctime>        // Подключение функции time() для инициализации ГПСЧ
#include <windows.h>   
using namespace std;    

// Единая потоковая функция для всех трех потоков (сортировка прямым выбором на участке [startIdx, endIdx))
void sortAndPrint(string threadName, vector<double>& arr, int startIdx, int endIdx, bool useDelay)
{
    // 1. Сортировка методом прямого выбора на участке [startIdx, endIdx)
    for (int i = startIdx; i < endIdx - 1; ++i) // Внешний цикл проходит по элементам до предпоследнего
    {
        int minIdx = i;                         // Считаем текущий элемент минимальным
        for (int j = i + 1; j < endIdx; ++j)    // Внутренний цикл ищет наименьший элемент в оставшейся части
        {
            if (arr[j] < arr[minIdx])           // Если найден элемент меньше текущего минимума
            {
                minIdx = j;                     // Запоминаем индекс нового минимального элемента
            }
        }
        if (minIdx != i)                        // Если минимальный элемент оказался не на своей позиции
        {
            double temp = arr[i];               // Сохраняем текущий элемент во временную переменную
            arr[i] = arr[minIdx];               // Ставим минимальный элемент на текущую позицию
            arr[minIdx] = temp;                 // Возвращаем сохраненный элемент на место минимального
        }
    }

    // 2. Печать отсортированного участка массива
    for (int i = startIdx; i < endIdx; ++i)
    {
        cout << endl << threadName << " ";      // С новой строки печатаем имя потока и пробел
        if (useDelay)                           // Если включен режим задержки (второй этап Части 1)
        {
            // Приостанавливаем выполнение текущего потока на 10 миллисекунд между именем и значением
            this_thread::sleep_for(chrono::milliseconds(10));
        }
        cout << arr[i];                         // Выводим значение элемента массива
    }
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);                
    SetConsoleCP(CP_UTF8);                      
    srand(static_cast<unsigned int>(time(0)));  // Инициализируем ГПСЧ текущим системным временем

    const int N = 20;                           // Задаем размер массива (20 элементов)
    vector<double> arr(N);                      // Создаем вектор вещественных чисел размером N

    cout << "Исходный массив:" << endl;
    for (int i = 0; i < N; ++i)
    {
        arr[i] = (rand() % 1000) / 10.0;        // Заполняем массив случайными вещественными числами от 0.0 до 99.9
        cout << arr[i] << " ";                  // Выводим элементы исходного массива через пробел
    }
    cout << endl << endl <<"--- Запуск потоков (без задержки: false / с задержкой 10 мс: true) ---" << endl;

    bool useDelay = false;                      // Флаг задержки: false — без паузы, true — пауза 10 мс

    // Запускаем 1-й поток (сортирует первую половину [0, N/2)) и 2-й поток (вторую половину [N/2, N))
    // Функция ref(arr) передает вектор по ссылке, а не копирует его в каждый поток
    thread th1(sortAndPrint, "thread1", ref(arr), 0, N / 2, useDelay);
    thread th2(sortAndPrint, "thread2", ref(arr), N / 2, N, useDelay);

    // Блокируем главный поток до полного завершения работы 1-го и 2-го потоков
    th1.join();
    th2.join();

    // После завершения первых двух потоков запускаем 3-й поток для полной сортировки всего массива [0, N)
    thread th3(sortAndPrint, "thread3", ref(arr), 0, N, useDelay);
    th3.join();                                 // Ожидаем завершения 3-го потока

    cout << endl << endl << "Работа программы завершена." << endl; // Итоговое сообщение главного потока
    return 0;                                   
}
