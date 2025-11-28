// sp_pr_9.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <Windows.h>
#include <conio.h>

PROCESS_INFORMATION NewProcess(wchar_t name[]) {
	STARTUPINFO si;
	PROCESS_INFORMATION pi;

	ZeroMemory(&si, sizeof(STARTUPINFO));
	si.cb = sizeof(STARTUPINFO);

	if (!CreateProcess(NULL, name, NULL, NULL, TRUE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
		std::cout << "Error\n";
		_getch();
	}

	return pi;
}

DWORD WINAPI Counter() {
	int n = 0;
	while (true) {
		std::cout << n << std::endl;
		n++;
		Sleep(1000);
	}
	return 0;
}

int main()
{
	HANDLE hThread;
	DWORD IDThread;
	wchar_t newProc[256] = L"C:\\Users\\aleks\\A_1\\колледж\\sp_pr_9\\x64\\Debug\\Counter.exe ";
	wchar_t lpz[256] = L"";

	hThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)Counter, NULL, HANDLE_FLAG_INHERIT, &IDThread);
	if (hThread == NULL) {
		return GetLastError();
	}

	if (!SetHandleInformation(hThread, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)) {
		return GetLastError();
	}

	_itow_s((int)hThread, lpz, 10);
	wcscat_s(newProc, lpz);


	wchar_t word[] = L"C:\\Program Files\\Microsoft Office\\root\\Office16\\WINWORD.EXE";
	wchar_t excel[] = L"C:\\Program Files\\Microsoft Office\\root\\Office16\\EXCEL.EXE";
	wchar_t paint[] = L"C:\\Program Files\\WindowsApps\\Microsoft.Paint_11.2509.441.0_x64__8wekyb3d8bbwe\\PaintApp.exe";
	wchar_t notepad[] = L"C:\\Windows\\system32\\notepad.exe";

	PROCESS_INFORMATION piApps[6];

	int i = 0;
	while (true) {
		std::cout << "1 - Word\n2 - Excel\n3 - Paint\n4 - Notepad\n5 - Close last opened\n6 - Exit\n";
		char ans = _getch();

		switch (ans) {
			case '1':
				piApps[i] = NewProcess(word);
				i++;
				break;
			case '2':
				piApps[i] = NewProcess(excel);
				i++;
				break;
			case '3':
				piApps[i] = NewProcess(paint);
				i++;
				break;
			case '4':
				piApps[i] = NewProcess(notepad);
				i++;
				break;
			case '5':
				i--;
				if (piApps[i].hProcess != NULL) {
					TerminateProcess(piApps[i].hProcess, 0);
					CloseHandle(piApps[i].hProcess);
					CloseHandle(piApps[i].hThread);
				}
				break;
			case '6':
				ExitProcess(0);
				break;
		}

		system("cls");
	}

	WaitForSingleObject(hThread, INFINITE);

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
