#include <iostream>
#include <windows.h>
#include <conio.h>

volatile long long count = 0;
volatile long long factorial = 1;
volatile long long pell = 0;
volatile long long prev = 0;
volatile long long beforePrev = 1;

volatile int iterations[4] = { 0 };

CRITICAL_SECTION cs;

DWORD WINAPI CounterThread(LPVOID lpParam) {
    DWORD lastTime = GetTickCount();
    while (true) {
        count++;
        iterations[0]++;

        DWORD currentTime = GetTickCount();
        if (currentTime - lastTime >= 1000) {
            if (TryEnterCriticalSection(&cs)) {
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 2); //зеленый счетчик
                std::cout << "инкремент - ID: " << GetCurrentThreadId() << ", итераций: " << iterations[0] << std::endl;
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7);
                LeaveCriticalSection(&cs);
            }
            lastTime = currentTime;
        }
    }
    return 0;
}

DWORD WINAPI FactorialThread(LPVOID lpParam) {
    int i = 0;
    DWORD lastTime = GetTickCount();
    while (true) {
        i++;
        factorial *= i;
        iterations[1]++;

        DWORD currentTime = GetTickCount();
        if (currentTime - lastTime >= 1000) {
            if (TryEnterCriticalSection(&cs)) {
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 1); //синий факториал
                std::cout << "факториал - ID: " << GetCurrentThreadId() << ", итераций: " << iterations[1] << std::endl;
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7);
                LeaveCriticalSection(&cs);
            }
            lastTime = currentTime;

            //чтобы избежать переполнения
            if (i > 20) {
                i = 0;
                factorial = 1;
            }
        }
    }
    return 0;
}

DWORD WINAPI PellThread(LPVOID lpParam) {
    DWORD lastTime = GetTickCount();
    while (true) {
        pell = prev * 2 + beforePrev;
        beforePrev = prev;
        prev = pell;
        iterations[2]++;

        DWORD currentTime = GetTickCount();
        if (currentTime - lastTime >= 1000) {
            if (TryEnterCriticalSection(&cs)) {
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 3); //голубой посл-ть пелла
                std::cout << "последовательность Пелла - ID: " << GetCurrentThreadId() << ", итераций: " << iterations[2] << std::endl;
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7);
                LeaveCriticalSection(&cs);
            }
            lastTime = currentTime;

            //чтобы избежать переполнения
            if (pell > 1000000000) {
                prev = 0;
                beforePrev = 1;
                pell = 0;
            }
        }
    }
    return 0;
}

DWORD WINAPI LoaderThread(LPVOID lpParam) {
    if (TryEnterCriticalSection(&cs)) {
        std::cout << "нагрузчик запущен" << std::endl;
        LeaveCriticalSection(&cs);
    }

    DWORD startTime = GetTickCount();
    DWORD lastPrintTime = startTime;

    long long a = 0, b = 1, c;
    while (GetTickCount() - startTime < 5000) {
        c = 2 * b + a;
        a = b;
        b = c;
        iterations[3]++;

        DWORD currentTime = GetTickCount();
        if (currentTime - lastPrintTime >= 1000) {
            if (TryEnterCriticalSection(&cs)) {
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 4); //красный макс приоритет у нагрузчика
                std::cout << "нагрузчик (макс приоритет) - итераций: " << iterations[3] << std::endl;
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7);
                LeaveCriticalSection(&cs);
            }
            lastPrintTime = currentTime;
        }
    }

    HANDLE hCurrentThread = GetCurrentThread();
    SetThreadPriority(hCurrentThread, THREAD_PRIORITY_NORMAL);

    if (TryEnterCriticalSection(&cs)) {
        std::cout << "нагрузчик перешел на нормальный приоритет" << std::endl;
        LeaveCriticalSection(&cs);
    }

    iterations[3] = 0;
    lastPrintTime = GetTickCount();

    a = 0, b = 1;
    while (true) {
        c = 2 * b + a;
        a = b;
        b = c;
        iterations[3]++;

        DWORD currentTime = GetTickCount();
        if (currentTime - lastPrintTime >= 1000) {
            if (TryEnterCriticalSection(&cs)) {
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 5); // фиолетовый норм приоритет нагрузчика
                std::cout << "нагрузчик (норм приоритет) - итераций: " << iterations[3] << std::endl;
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7);
                LeaveCriticalSection(&cs);
            }
            lastPrintTime = currentTime;
        }
    }

    return 0;
}

void PrintPriority() {
    std::cout << "-15. THREAD_PRIORITY_IDLE" << std::endl;
    std::cout << "-2. THREAD_PRIORITY_LOWEST" << std::endl;
    std::cout << "-1. THREAD_PRIORITY_BELOW_NORMAL" << std::endl;
    std::cout << "0. THREAD_PRIORITY_NORMAL" << std::endl;
    std::cout << "1. THREAD_PRIORITY_ABOVE_NORMAL" << std::endl;
    std::cout << "2. THREAD_PRIORITY_HIGHEST" << std::endl;  
    std::cout << "15. THREAD_PRIORITY_TIME_CRITICAL" << std::endl; 
    std::cout << "введите значение приоритета: ";
}

void ResetAllIterations() {
    for (int i = 0; i < 4; i++)
        iterations[i] = 0;
    std::cout << "счетчики итераций сброшены" << std::endl;
}


int main() {
    setlocale(0, "rus");

    InitializeCriticalSection(&cs);

    HANDLE hThreads[4];
    DWORD threadIDs[4];

    hThreads[0] = CreateThread(NULL, 0, CounterThread, NULL, 0, &threadIDs[0]);
    SetThreadPriority(hThreads[0], THREAD_PRIORITY_BELOW_NORMAL);

    hThreads[1] = CreateThread(NULL, 0, FactorialThread, NULL, 0, &threadIDs[1]);
    SetThreadPriority(hThreads[1], THREAD_PRIORITY_NORMAL);

    hThreads[2] = CreateThread(NULL, 0, PellThread, NULL, 0, &threadIDs[2]);
    SetThreadPriority(hThreads[2], THREAD_PRIORITY_ABOVE_NORMAL);

    bool running = true;
    while (running) {
        std::cout << "текущий приоритет потока инкремент: " << GetThreadPriority(hThreads[0]) << std::endl;
        std::cout << "текущий приоритет потока факториал: " << GetThreadPriority(hThreads[1]) << std::endl;
        std::cout << "текущий приоритет потока Пелла: " << GetThreadPriority(hThreads[2]) << std::endl;
        std::cout << "1. изменить приоритет потока инкремент" << std::endl;
        std::cout << "2. изменить приоритет потока факториал" << std::endl;
        std::cout << "3. изменить приоритет потока Пелла" << std::endl;
        std::cout << "4. запустить поток-нагрузчик" << std::endl;
        std::cout << "5. выйти из программы" << std::endl;
        std::cout << "Выберите действие: ";

        int act;
        std::cin >> act;

        switch (act) {
        case 1: {
            std::cout << "текущий приоритет потока инкремент: " << GetThreadPriority(hThreads[0]) << std::endl;
            PrintPriority();

            int priority;
            std::cin >> priority;
            if (SetThreadPriority(hThreads[0], priority)) {
                std::cout << "приоритет изменен" << std::endl;
                ResetAllIterations();
            }
            else
                std::cout << "ошибка" << std::endl;
            break;
        }
        case 2: {
            std::cout << "текущий приоритет потока факториал: " << GetThreadPriority(hThreads[1]) << std::endl;
            PrintPriority();

            int priority;
            std::cin >> priority;
            if (SetThreadPriority(hThreads[1], priority)) {
                std::cout << "приоритет изменен" << std::endl;
                ResetAllIterations();
            }
            else
                std::cout << "ошибка" << std::endl;
            break;
        }
        case 3: {
            std::cout << "текущий приоритет потока Пелла: " << GetThreadPriority(hThreads[2]) << std::endl;
            PrintPriority();

            int priority;
            std::cin >> priority;
            if (SetThreadPriority(hThreads[2], priority)) {
                std::cout << "приоритет изменен" << std::endl;
                ResetAllIterations();
            }
            else
                std::cout << "ошибка" << std::endl;
            break;
        }
        case 4: {
            hThreads[3] = CreateThread(NULL, 0, LoaderThread, NULL, 0, &threadIDs[3]);
            SetThreadPriority(hThreads[3], THREAD_PRIORITY_TIME_CRITICAL);
            std::cout << "поток нагрузчик создан" << std::endl;
            break;
        }
        case 5:
            running = false;
            break;
        }
        Sleep(100);
    }

    for (int i = 0; i < 4; i++) {
        TerminateThread(hThreads[i], 0);
        CloseHandle(hThreads[i]);
    }

    DeleteCriticalSection(&cs);

    return 0;
}