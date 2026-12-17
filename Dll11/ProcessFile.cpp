#include <Windows.h>
#include "ProcessFile.h"


int __cdecl ProcessPairs(const char* fileName, int maxReplacements)
{
	/// <summary>Проверка корректности входных параметров.</summary>
	if (fileName == NULL || fileName[0] == '\0' || maxReplacements < 0)
		return -1;

	/// <summary>Открытие обрабатываемого файла на чтение и запись.</summary>
	HANDLE hFile = CreateFileA(fileName, GENERIC_READ | GENERIC_WRITE,
		0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return -1;

	DWORD fileSize = GetFileSize(hFile, NULL);
	/// <summary>Обработка ошибки определения размера файла.</summary>
	if (fileSize == INVALID_FILE_SIZE)
	{
		CloseHandle(hFile);
		return -1;
	}

	/// <summary>Пустой файл обрабатывать не нужно - возвращается 0 замен.</summary>
	if (fileSize == 0)
	{
		CloseHandle(hFile);
		return 0;
	}

	/// <summary>Создание объекта отображения файла в память (чтение/запись).</summary>
	HANDLE hMapping = CreateFileMappingA(hFile, NULL, PAGE_READWRITE, 0, 0, NULL);
	if (hMapping == NULL)
	{
		CloseHandle(hFile);
		return -1;
	}

	/// <summary>Проецирование всего файла в адресное пространство процесса.</summary>
	char* view = (char*)MapViewOfFile(hMapping, FILE_MAP_WRITE, 0, 0, 0);
	if (view == NULL)
	{
		CloseHandle(hMapping);
		CloseHandle(hFile);
		return -1;
	}

	/// <summary>Обработка текста: если текущий символ равен предыдущему,
	/// он заменяется на пробел (не более maxReplacements раз).</summary>
	int replacements = 0;
	for (DWORD i = 1; i < fileSize && replacements < maxReplacements; ++i)
	{
		if (view[i] == view[i - 1])
		{
			view[i] = ' ';
			++replacements;
		}
	}

	/// <summary>Сброс изменений из памяти на диск и освобождение ресурсов.</summary>
	if (!FlushViewOfFile(view, 0))
	{
		UnmapViewOfFile(view);
		CloseHandle(hMapping);
		CloseHandle(hFile);
		return -1;
	}

	UnmapViewOfFile(view);
	CloseHandle(hMapping);
	CloseHandle(hFile);

	return replacements;
}
