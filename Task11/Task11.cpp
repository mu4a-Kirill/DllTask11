#include <Windows.h>
#include <stdio.h>
#include <stdlib.h>

typedef int (*ProcessPairsFunc)(const char*, int);


int main(int argc, char* argv[])
{
	/// <summary>Включение UTF-8 для корректного вывода русских сообщений.</summary>
	SetConsoleOutputCP(CP_UTF8);

	/// <summary>Проверка количества параметров командной строки.</summary>
	if (argc != 3)
	{
		fprintf(stderr, "Ошибка: неверное количество параметров.\n");
		fprintf(stderr, "Использование: %s <имя входного файла> <максимальное количество замен>\n", argv[0]);
		return -1;
	}

	/// <summary>Получение имени входного файла из параметров.</summary>
	const char* fileName = argv[1];

	/// <summary>Проверка, что второй параметр - неотрицательное число.</summary>
	char* endPtr = NULL;
	long maxReplacements = strtol(argv[2], &endPtr, 10);
	if (endPtr == argv[2] || *endPtr != '\0' || maxReplacements < 0)
	{
		fprintf(stderr, "Ошибка: \"%s\" не является неотрицательным числом.\n", argv[2]);
		return -1;
	}

	/// <summary>Динамическая загрузка библиотеки Dll11.dll.</summary>
	HMODULE hDll = LoadLibraryA("Dll11.dll");
	if (hDll == NULL)
	{
		fprintf(stderr, "Ошибка: не удалось загрузить Dll11.dll (код %lu).\n"
			"Проверьте, что файл Dll11.dll находится рядом с программой.\n", GetLastError());
		return -1;
	}
	printf("Библиотека Dll11.dll успешно загружена.\n");

	/// <summary>Получение адреса функции ProcessPairs из загруженной DLL.</summary>
	ProcessPairsFunc ProcessPairs = (ProcessPairsFunc)GetProcAddress(hDll, "ProcessPairs");
	if (ProcessPairs == NULL)
	{
		fprintf(stderr, "Ошибка: функция ProcessPairs не найдена в библиотеке (код %lu).\n",
			GetLastError());
		FreeLibrary(hDll);
		return -1;
	}
	printf("Функция ProcessPairs найдена.\n");

	/// <summary>Вызов библиотечной функции обработки файла.</summary>
	int result = ProcessPairs(fileName, (int)maxReplacements);

	if (result == -1)
	{
		fprintf(stderr, "Ошибка обработки файла \"%s\": файл не найден, недоступен\n"
			"или произошла ошибка чтения/записи.\n", fileName);
	}
	else
	{
		printf("Файл \"%s\" обработан.\n", fileName);
		printf("Выполнено замен второго символа в парах одинаковых символов на пробел: %d\n",
			result);
	}

	/// <summary>Выгрузка библиотеки из памяти процесса.</summary>
	if (!FreeLibrary(hDll))
	{
		fprintf(stderr, "Ошибка выгрузки библиотеки (код %lu).\n", GetLastError());
		return -1;
	}

	return result;
}
