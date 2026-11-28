#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <shellapi.h>
#include <cstdint>
#include <cwctype>
#include <string>
#include <vector>

namespace
{
struct TurboIpcSlot
{
    DWORD pid;
    uint64_t hwnd;
};
constexpr ULONG_PTR kTurboWakeMagic = 0xCB250301u;

bool TryInstantWake(PWSTR lpCmdLine)
{
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    bool hasCliFlag = false;
    std::vector<std::wstring> files;
    if (argv)
    {
        for (int i = 1; i < argc; ++i)
        {
            std::wstring a = argv[i];
            if (a.empty())
                continue;
            if (a[0] == L'-' || a[0] == L'/')
            {
                hasCliFlag = true;
                break;
            }
            wchar_t full[MAX_PATH * 4]{};
            DWORD n = GetFullPathNameW(a.c_str(), static_cast<DWORD>(sizeof(full) / sizeof(full[0])), full, nullptr);
            files.push_back((n > 0 && n < sizeof(full) / sizeof(full[0])) ? std::wstring(full) : a);
        }
        LocalFree(argv);
    }

    if (hasCliFlag)
        return false;

    HANDLE hMap = OpenFileMappingW(FILE_MAP_READ, FALSE, L"Local\\CodeBlocks2503TurboIPC");
    if (!hMap)
        return false;

    bool woken = false;
    const void* view = MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, sizeof(TurboIpcSlot));
    if (view)
    {
        TurboIpcSlot slot = *static_cast<const TurboIpcSlot*>(view);
        UnmapViewOfFile(view);

        HWND hwnd = reinterpret_cast<HWND>(static_cast<uintptr_t>(slot.hwnd));
        DWORD winPid = 0;
        if (hwnd && IsWindow(hwnd) && GetWindowThreadProcessId(hwnd, &winPid) != 0 && winPid == slot.pid)
        {
            AllowSetForegroundWindow(slot.pid);

            std::vector<wchar_t> payload;
            for (const auto& f : files)
            {
                payload.insert(payload.end(), f.begin(), f.end());
                payload.push_back(L'\0');
            }
            if (payload.empty())
                payload.push_back(L'\0');

            COPYDATASTRUCT cds{};
            cds.dwData = kTurboWakeMagic;
            cds.cbData = static_cast<DWORD>(payload.size() * sizeof(wchar_t));
            cds.lpData = payload.data();

            DWORD_PTR res = 0;
            if (SendMessageTimeoutW(hwnd, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&cds),
                                    SMTO_ABORTIFHUNG, 2000, &res) != 0)
            {
                woken = true;
            }
        }
    }
    CloseHandle(hMap);
    (void)lpCmdLine;
    return woken;
}
} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR lpCmdLine, int nCmdShow)
{
    if (TryInstantWake(lpCmdLine))
        return 0;

    std::vector<wchar_t> buf(MAX_PATH);
    for (;;)
    {
        DWORD len = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
        if (len == 0)
            return 1;
        if (len < buf.size() - 1)
        {
            buf.resize(len);
            break;
        }
        buf.resize(buf.size() * 2);
    }

    std::wstring selfPath(buf.begin(), buf.end());
    size_t slash = selfPath.find_last_of(L"\\/");
    std::wstring dir = (slash == std::wstring::npos) ? L"." : selfPath.substr(0, slash);
    std::wstring exePath = dir + L"\\bin\\codeblocks.exe";

    std::wstring portableFlag = dir + L"\\portable.flag";
    bool isPortable = (GetFileAttributesW(portableFlag.c_str()) != INVALID_FILE_ATTRIBUTES);
    std::wstring lowCmd = lpCmdLine ? lpCmdLine : L"";
    for (wchar_t& ch : lowCmd)
        ch = static_cast<wchar_t>(towlower(ch));

    std::wstring cmdLine = L"\"" + exePath + L"\"";
    if (isPortable && lowCmd.find(L"--user-data-dir") == std::wstring::npos)
    {
        std::wstring cfgDir = dir + L"\\config";
        CreateDirectoryW(cfgDir.c_str(), nullptr);
        cmdLine += L" --user-data-dir=\"" + cfgDir + L"\"";
    }
    if (lpCmdLine && lpCmdLine[0] != L'\0')
    {
        cmdLine += L' ';
        cmdLine += lpCmdLine;
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = static_cast<WORD>(nCmdShow);
    PROCESS_INFORMATION pi{};

    if (!CreateProcessW(exePath.c_str(), cmdLine.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
    {
        DWORD err = GetLastError();
        std::wstring msg = L"Failed to launch:\n" + exePath + L"\nWin32 error: " + std::to_wstring(err);
        MessageBoxW(nullptr, msg.c_str(), L"Code::Blocks 25.03 Turbo", MB_ICONERROR | MB_OK);
        return 1;
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}
