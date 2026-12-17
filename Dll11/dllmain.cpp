#include <Windows.h>

/// <summary>
/// Точка входа DLL: вызывается операционной системой при загрузке библиотеки
/// в адресное пространство процесса, при создании и завершении потоков
/// и при выгрузке библиотеки.
/// </summary>
/// <param name="hModule">Дескриптор библиотеки DLL.</param>
/// <param name="ul_reason_for_call">Причина вызова функции
/// (DLL_PROCESS_ATTACH, DLL_THREAD_ATTACH, DLL_THREAD_DETACH, DLL_PROCESS_DETACH).</param>
/// <param name="lpReserved">Зарезервировано; указывает способ загрузки/выгрузки DLL.</param>
/// <returns>TRUE при успешной инициализации, иначе FALSE.</returns>
BOOL APIENTRY DllMain(HMODULE hModule,
	DWORD  ul_reason_for_call,
	LPVOID lpReserved
)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
	case DLL_PROCESS_DETACH:
		break;
	}
	return TRUE;
}
