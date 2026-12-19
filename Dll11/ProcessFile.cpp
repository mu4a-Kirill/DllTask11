#include <Windows.h>
#include <stdlib.h>
#include <string.h>
#include "ProcessFile.h"


/// <summary>Определяет длину UTF-8 символа (1-4 байта) по его первому байту.</summary>
static int Utf8CharLen(unsigned char lead)
{
	if (lead < 0x80) return 1;
	if ((lead >> 5) == 0x6) return 2;   // 110xxxxx
	if ((lead >> 4) == 0xE) return 3;   // 1110xxxx
	if ((lead >> 3) == 0x1E) return 4;  // 11110xxx
	return 1; // поврежденная последовательность - считаем одним байтом
}

/// <summary>
/// Обрабатывает текстовый файл (вариант 11): во всех парах одинаковых символов
/// второй символ заменяется на пробел. Работает с UTF-8: сравнение идет
/// по символам, а не по байтам, поэтому русские буквы обрабатываются корректно.
/// Файл обрабатывается "на месте" (перезаписывается результатом).
/// </summary>
/// <param name="fileName">Имя входного текстового файла.</param>
/// <param name="maxReplacements">Максимальное количество замен.</param>
/// <returns>Количество выполненных замен; -1 в случае ошибки.</returns>
int __cdecl ProcessPairs(const char* fileName, int maxReplacements)
{
	/// <summary>Проверка корректности входных параметров.</summary>
	if (fileName == NULL || fileName[0] == '\0' || maxReplacements < 0)
		return -1;

	/// <summary>Открытие обрабатываемого файла на чтение и запись.</summary>
	HANDLE hFile = CreateFileA(fileName, GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return -1;

	/// <summary>Определение размера файла.</summary>
	DWORD fileSize = GetFileSize(hFile, NULL);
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

	/// <summary>Чтение всего файла в память.</summary>
	char* input = (char*)malloc(fileSize + 1);
	if (input == NULL)
	{
		CloseHandle(hFile);
		return -1;
	}
	DWORD bytesRead = 0;
	if (!ReadFile(hFile, input, fileSize, &bytesRead, NULL) || bytesRead != fileSize)
	{
		free(input);
		CloseHandle(hFile);
		return -1;
	}
	input[fileSize] = '\0';

	/// <summary>Буфер для результата (не больше исходного размера,
	/// т.к. символ заменяется на пробел, занимающий не больше места).</summary>
	char* output = (char*)malloc(fileSize + 1);
	if (output == NULL)
	{
		free(input);
		CloseHandle(hFile);
		return -1;
	}

	/// <summary>Побайтовое декодирование UTF-8: для каждой позиции сравниваем
	/// символ с предыдущим символом исходного текста; при совпадении вместо
	/// второго символа пары записываем один пробел.</summary>
	int replacements = 0;
	DWORD inPos = 0, outPos = 0;
	DWORD prevOffset = 0;     // смещение предыдущего символа в input
	int prevLen = 0;          // длина предыдущего символа в байтах
	while (inPos < fileSize)
	{
		int len = Utf8CharLen((unsigned char)input[inPos]);
		if (inPos + (DWORD)len > fileSize)
			len = 1; // обрезанный символ в конце файла

		/// <summary>Пара одинаковых символов: второй заменяется на пробел.</summary>
		if (prevLen > 0 && replacements < maxReplacements
			&& len == prevLen && memcmp(input + inPos, input + prevOffset, len) == 0)
		{
			output[outPos++] = ' ';
			++replacements;
		}
		else
		{
			memcpy(output + outPos, input + inPos, len);
			outPos += len;
			prevOffset = inPos;
			prevLen = len;
		}
		inPos += len;
	}
	output[outPos] = '\0';

	/// <summary>Перезапись файла результатом (с усечением до нового размера).</summary>
	if (SetFilePointer(hFile, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER)
	{
		free(input);
		free(output);
		CloseHandle(hFile);
		return -1;
	}
	DWORD bytesWritten = 0;
	if (!WriteFile(hFile, output, outPos, &bytesWritten, NULL) || bytesWritten != outPos)
	{
		free(input);
		free(output);
		CloseHandle(hFile);
		return -1;
	}
	if (!SetEndOfFile(hFile))
	{
		free(input);
		free(output);
		CloseHandle(hFile);
		return -1;
	}

	free(input);
	free(output);
	CloseHandle(hFile);

	return replacements;
}
