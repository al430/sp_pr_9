// sp_pr_9.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <windows.h>
#include <vector>
#include <tchar.h>
#include <psapi.h> // Для EnumProcesses, EnumProcessModules, GetModuleBaseName
#include <tlhelp32.h> // Для создания snapshot'а и поиска процессов по имени (альтернатива)

using namespace std;

// Глобальные переменные для управления счетчиком из "дочернего" процесса
HANDLE hCounterThread = NULL; // Дескриптор потока-счетчика
HANDLE hPauseEvent = NULL;    // Событие для приостановки
HANDLE hResumeEvent = NULL;   // Событие для возобновления
bool g_bStopCounter = false;  // Флаг остановки счетчика

// Функция потока-счетчика
DWORD WINAPI CounterThreadFunction(LPVOID lpParam) {
    int counter = 0;
    while (!g_bStopCounter) {
        // Проверяем событие паузы
        if (WaitForSingleObject(hPauseEvent, 0) == WAIT_OBJECT_0) {
            cout << "Счетчик: Пауза по команде дочернего процесса." << endl;
            ResetEvent(hPauseEvent); // Сбрасываем событие паузы

            // Ждем событие возобновления
            WaitForSingleObject(hResumeEvent, INFINITE);
            cout << "Счетчик: Возобновление по команде дочернего процесса." << endl;
            // Не сбрасываем событие возобновления сразу, чтобы дочерний процесс мог повторно установить его
        }

        // Выводим счетчик, если не на паузе
        cout << "Счетчик: " << counter++ << endl;
        Sleep(1000); // Ждем 1 секунду
    }
    cout << "Счетчик: Остановлен." << endl;
    return 0;
}

// Функция для запуска процесса
// Возвращает дескриптор процесса или NULL в случае ошибки
HANDLE StartProcess(LPWSTR applicationName) {
    STARTUPINFO si = { 0 };
    PROCESS_INFORMATION pi = { 0 };
    si.cb = sizeof(si);

    // lpApplicationName - путь к исполняемому файлу
    // lpCommandLine - командная строка (в данном случае совпадает с именем приложения)
    // lpProcessAttributes, lpThreadAttributes - атрибуты безопасности (NULL для значений по умолчанию)
    // bInheritHandles - флаг наследования дескрипторов (FALSE - дочерний процесс не наследует дескрипторы родителя)
    // dwCreationFlags - флаги создания (0 - обычный запуск)
    // lpEnvironment - блок среды (NULL - наследование от родителя)
    // lpCurrentDirectory - текущий каталог (NULL - наследование от родителя)
    // lpStartupInfo - информация о том, как создать главное окно
    // lpProcessInformation - структура, в которую функция помещает дескрипторы процесса и главного потока

    if (CreateProcess(
        NULL, // lpApplicationName - можно передать NULL, если имя приложения указано в lpCommandLine
        applicationName, // lpCommandLine - имя исполняемого файла
        NULL, // lpProcessAttributes
        NULL, // lpThreadAttributes
        FALSE, // bInheritHandles
        0, // dwCreationFlags
        NULL, // lpEnvironment
        NULL, // lpCurrentDirectory
        &si, // lpStartupInfo
        &pi  // lpProcessInformation
    )) {
        cout << "Процесс " << applicationName << " запущен. PID: " << pi.dwProcessId << endl;

        // Закрываем дескриптор потока, он не нужен
        CloseHandle(pi.hThread);

        // Возвращаем дескриптор процесса
        return pi.hProcess; // Этот дескриптор нужно будет закрыть позже с помощью CloseHandle
    }
    else {
        cout << "Ошибка запуска процесса " << applicationName << ". Код ошибки: " << GetLastError() << endl;
        return NULL;
    }
}

// Функция для завершения процесса
void TerminateProcessByHandle(HANDLE hProcess) {
    if (hProcess != NULL) {
        // TerminateProcess - принудительное завершение процесса
        if (TerminateProcess(hProcess, 0)) { // Код завершения 0
            cout << "Процесс завершен." << endl;
        }
        else {
            cout << "Ошибка завершения процесса. Код ошибки: " << GetLastError() << endl;
        }
        // Закрываем дескриптор процесса
        CloseHandle(hProcess);
    }
}

// Функция, имитирующая действия "дочернего" процесса
void SimulateChildProcessControl() {
    cout << "\n--- Имитация команд от дочернего процесса ---" << endl;

    cout << "Дочерний процесс: Приостанавливаем счетчик..." << endl;
    SetEvent(hPauseEvent); // Устанавливаем событие паузы

    Sleep(3000); // Ждем 3 секунды

    cout << "Дочерний процесс: Возобновляем счетчик..." << endl;
    SetEvent(hResumeEvent); // Устанавливаем событие возобновления

    Sleep(3000); // Ждем 3 секунды

    cout << "Дочерний процесс: Останавливаем счетчик..." << endl;
    g_bStopCounter = true; // Устанавливаем флаг остановки
    // Сигнализируем, чтобы выйти из ожидания паузы, если счетчик был приостановлен
    SetEvent(hResumeEvent);
    cout << "--- Имитация завершена ---\n" << endl;
}

int main() {
    // Убедимся, что cout использует локаль, соответствующую консоли Windows
    setlocale(LC_ALL, "Russian");

    // 1. Создание событий для управления потоком-счетчиком
    // Используем именованные события, чтобы они были доступны дочерним процессам
    // В реальности дочерний процесс должен открыть их с помощью OpenEvent
    hPauseEvent = CreateEvent(NULL, TRUE, FALSE, L"Global\\MyPauseEvent"); // Manual-reset, initially non-signaled
    hResumeEvent = CreateEvent(NULL, TRUE, FALSE, L"Global\\MyResumeEvent"); // Manual-reset, initially non-signaled

    if (!hPauseEvent || !hResumeEvent) {
        cout << "Ошибка создания событий для управления счетчиком. Код ошибки: " << GetLastError() << endl;
        return 1;
    }

    // 2. Запуск потока-счетчика
    hCounterThread = CreateThread(
        NULL,           // lpThreadAttributes
        0,              // dwStackSize
        CounterThreadFunction, // lpStartAddress
        NULL,           // lpParameter
        0,              // dwCreationFlags
        NULL            // lpThreadId
    );

    if (hCounterThread == NULL) {
        cout << "Ошибка создания потока-счетчика. Код ошибки: " << GetLastError() << endl;
        CloseHandle(hPauseEvent);
        CloseHandle(hResumeEvent);
        return 1;
    }

    cout << "Поток-счетчик запущен." << endl;

    // 3. Запуск дочерних процессов
    vector<HANDLE> processHandles; // Храним дескрипторы запущенных процессов

    // Попробуем запустить приложения. Пути могут отличаться в зависимости от установки.
    // CreateProcess ожидает изменяемую строку (LPTSTR), поэтому используем массивы.
    LPWSTR wordCmd = L"winword.exe";
    LPWSTR excelCmd = L"excel.exe";
    LPWSTR paintCmd = L"mspaint.exe";
    LPWSTR notepadCmd = L"notepad.exe";

    HANDLE hWord = StartProcess(wordCmd);
    if (hWord) processHandles.push_back(hWord);

    HANDLE hExcel = StartProcess(excelCmd);
    if (hExcel) processHandles.push_back(hExcel);

    HANDLE hPaint = StartProcess(paintCmd);
    if (hPaint) processHandles.push_back(hPaint);

    HANDLE hNotepad = StartProcess(notepadCmd);
    if (hNotepad) processHandles.push_back(hNotepad);

    // 4. Имитация управления счетчиком из "дочернего" процесса
    cout << "\nНажмите Enter, чтобы дочерний процесс отправил команды управления счетчику..." << endl;
    cin.get();
    SimulateChildProcessControl();

    // Ждем, пока счетчик остановится
    WaitForSingleObject(hCounterThread, INFINITE);

    // 5. Завершение дочерних процессов
    cout << "\nЗавершаем запущенные процессы..." << endl;
    for (auto hProcess : processHandles) {
        TerminateProcessByHandle(hProcess);
    }
    processHandles.clear(); // Очищаем вектор, дескрипторы уже закрыты

    // 6. Очистка ресурсов
    CloseHandle(hCounterThread);
    CloseHandle(hPauseEvent);
    CloseHandle(hResumeEvent);

    cout << "Программа завершена." << endl;
    return 0;
}

// Запуск программы: CTRL+F5 или меню "Отладка" > "Запуск без отладки"
// Отладка программы: F5 или меню "Отладка" > "Запустить отладку"

// Советы по началу работы 
//   1. В окне обозревателя решений можно добавлять файлы и управлять ими.
//   2. В окне Team Explorer можно подключиться к системе управления версиями.
//   3. В окне "Выходные данные" можно просматривать выходные данные сборки и другие сообщения.
//   4. В окне "Список ошибок" можно просматривать ошибки.
//   5. Последовательно выберите пункты меню "Проект" > "Добавить новый элемент", чтобы создать файлы кода, или "Проект" > "Добавить существующий элемент", чтобы добавить в проект существующие файлы кода.
//   6. Чтобы снова открыть этот проект позже, выберите пункты меню "Файл" > "Открыть" > "Проект" и выберите SLN-файл.
