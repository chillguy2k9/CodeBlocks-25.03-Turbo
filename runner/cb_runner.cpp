#include <windows.h>
#include <psapi.h>
#include <cstdio>
#include <cwchar>
#include <string>
#include <conio.h>

static void SetColor(WORD attr) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
}

int wmain(int argc, wchar_t* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    if (argc < 2) {
        wprintf(L"Usage: cb_runner.exe <executable> [args...]\n");
        return 1;
    }

    // Reconstruct command line for target process
    std::wstring cmdLine;
    for (int i = 1; i < argc; ++i) {
        if (i > 1) cmdLine += L' ';
        std::wstring arg = argv[i];
        bool needsQuote = arg.empty() || arg.find(L' ') != std::wstring::npos || arg.find(L'\t') != std::wstring::npos;
        if (needsQuote) cmdLine += L'"';
        cmdLine += arg;
        if (needsQuote) cmdLine += L'"';
    }

    std::wstring title = L"Run: ";
    title += argv[1];
    SetConsoleTitleW(title.c_str());

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    LARGE_INTEGER freq{}, t0{}, t1{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);

    BOOL ok = CreateProcessW(
        nullptr,
        cmdLine.data(),
        nullptr,
        nullptr,
        TRUE,
        0,
        nullptr,
        nullptr,
        &si,
        &pi
    );

    if (!ok) {
        DWORD err = GetLastError();
        SetColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
        wprintf(L"\n[cb_runner] Failed to start '%ls' (Win32 error %lu)\n", argv[1], err);
        SetColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        wprintf(L"Press any key to close...");
        _getwch();
        return 1;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    QueryPerformanceCounter(&t1);

    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);

    PROCESS_MEMORY_COUNTERS pmc{};
    double peakMB = 0.0;
    if (GetProcessMemoryInfo(pi.hProcess, &pmc, sizeof(pmc))) {
        peakMB = static_cast<double>(pmc.PeakWorkingSetSize) / (1024.0 * 1024.0);
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    double elapsed = static_cast<double>(t1.QuadPart - t0.QuadPart) / static_cast<double>(freq.QuadPart);

    wprintf(L"\n");
    SetColor(FOREGROUND_INTENSITY);
    wprintf(L"----------------------------------------------------------------\n");
    if (exitCode == 0) {
        SetColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    } else {
        SetColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
    }
    wprintf(L"Process returned %ld (0x%lX)", static_cast<long>(exitCode), exitCode);
    SetColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    wprintf(L"   execution time : ");
    SetColor(FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);
    wprintf(L"%.3f s", elapsed);
    if (peakMB > 0.0) {
        SetColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        wprintf(L"   peak RAM : ");
        SetColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
        wprintf(L"%.2f MB", peakMB);
    }
    wprintf(L"\n");
    SetColor(FOREGROUND_INTENSITY);
    wprintf(L"Press any key to continue...");
    SetColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    fflush(stdout);

    _getwch();
    return static_cast<int>(exitCode);
}

