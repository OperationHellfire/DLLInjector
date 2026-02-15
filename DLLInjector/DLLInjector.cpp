#include <windows.h>
#include <tlhelp32.h>
#include <iostream>


std::string dllPath = "dll";

DWORD GetProcessByName(const wchar_t* procname) {
	HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	PROCESSENTRY32W pe;
	int pid = 0;
	BOOL hResult;

	if (hSnap == INVALID_HANDLE_VALUE) {
		std::cout << "Failed to create snapshot of processes." << std::endl;
		return 0;
	}

	pe.dwSize = sizeof(PROCESSENTRY32W);
	hResult = Process32FirstW(hSnap, &pe);
	do {
		if (wcscmp(procname, pe.szExeFile) == 0) {
			pid = pe.th32ProcessID;
			break;
		}
		hResult = Process32NextW(hSnap, &pe);
	} while (hResult = Process32NextW(hSnap, &pe));

	CloseHandle(hSnap);
	return pid;
}

int main() {
	char lpFullDLLPath[MAX_PATH];

	HMODULE hKernel32 = GetModuleHandle(L"kernel32.dll");
	LPTHREAD_START_ROUTINE lb = (LPTHREAD_START_ROUTINE)GetProcAddress(hKernel32, "LoadLibraryA");

	DWORD dwFullPathResult = GetFullPathNameA(dllPath.c_str(), MAX_PATH, lpFullDLLPath, NULL);

	if(dwFullPathResult == 0) {
		std::cout << "Failed to get full path of DLL." << std::endl;
		return 1;
	}

	int pid = 0;
	
	pid = GetProcessByName(L"StarRail.exe");

	if(pid == 0) {
		std::cout << "Failed to find process." << std::endl;
		return 1;
	}
	
	HANDLE target = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);

	LPVOID pDllPath = VirtualAllocEx(target, NULL, lstrlenA(lpFullDLLPath)+1, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

	if(pDllPath == NULL) {
		std::cout << "Failed to allocate memory in target process." << std::endl;
		return 1;
	}

	DWORD dwWriteResult = WriteProcessMemory(target, pDllPath, lpFullDLLPath, lstrlenA(lpFullDLLPath) + 1, NULL);

	if(dwWriteResult == 0) {
		std::cout << "Failed to write DLL path to target process." << std::endl;
		return 1;
	}	

	HANDLE hThread = CreateRemoteThread(target, NULL, 0, lb, pDllPath, 0, NULL);

	if (hThread == INVALID_HANDLE_VALUE) {
		std::cout << "Failed to create remote thread in target process." << std::endl;
		return 1;
	}




}

