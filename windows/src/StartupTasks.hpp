#pragma once
#include <windows.h>
#include <memory>
#include <cstdio>
#include "WindowsStartup.hpp"
#include "SkinLibrary.hpp"

// Opt-in only. One new file, on a fixed local drive. No arguments, user data,
// names, wall clock, paths or externally supplied strings in the record.
namespace boot {
inline HANDLE logFile = INVALID_HANDLE_VALUE;
inline ULONGLONG startTick = 0;

inline void begin() {
    wchar_t token[16]{}, dir[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"CAT_START_TRACE", token, ARRAYSIZE(token));
    if (!n || n >= ARRAYSIZE(token) || wcsspn(token, L"0123456789") != n) return;
    SetEnvironmentVariableW(L"CAT_START_TRACE", nullptr); // never inherited on restart
    startTick = GetTickCount64();
    n = GetTempPathW(ARRAYSIZE(dir), dir);
    if (n < 3 || n >= ARRAYSIZE(dir) || dir[1] != ':' || dir[2] != L'\\') return;
    std::wstring path(dir);
    if (GetDriveTypeW(path.substr(0,3).c_str()) != DRIVE_FIXED) return;
    for (size_t i = 3; i < path.size(); ++i) {
        if (path[i] == L'\\' && (GetFileAttributesW(path.substr(0,i).c_str()) &
            (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE))) return;
    }
    path += L"CatBoot-11704-" + std::wstring(token) + L".log";
    logFile = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr,
                          CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
}

// Only literal stage names at call sites. One append per record. The process
// owns the handle, including when a slow worker outlives the UI message loop.
inline void mark(const char* stage, DWORD error = 0) {
    if (logFile == INVALID_HANDLE_VALUE) return;
    char line[96];
    const int n = std::snprintf(line, sizeof(line), "%llu %s %lu\r\n",
        GetTickCount64() - startTick, stage, error);
    DWORD wrote = 0;
    if (n > 0 && n < int(sizeof(line))) WriteFile(logFile, line, DWORD(n), &wrote, nullptr);
}

// A delayed provider must never retain a pointer to AppState or to UI-owned storage.
// The UI takes ownership of results only after the worker has exited.
template<class Data> class Job {
    using Ref = std::shared_ptr<Data>;
    Ref data;
    HANDLE thread = nullptr;
    static DWORD WINAPI execute(void* p) {
        std::unique_ptr<Ref> work(static_cast<Ref*>(p));
        (*work)->run();
        return 0;
    }
public:
    Job() = default;
    Job(const Job&) = delete;
    Job& operator=(const Job&) = delete;
    ~Job() {
        if (thread) {
            // Let a short write finish without waiting indefinitely on a provider.
            WaitForSingleObject(thread, 60);
            CloseHandle(thread);
        }
    }
    bool pending() const { return thread != nullptr; }
    bool start(Data input) {
        data = std::make_shared<Data>(std::move(input));
        auto owner = new Ref(data);
        thread = CreateThread(nullptr, 0, execute, owner, 0, nullptr);
        if (thread) return true;
        const auto error = GetLastError();
        delete owner;
        data.reset();
        mark("worker.failed", error);
        SetLastError(error);
        return false;
    }
    Ref take(DWORD timeout = 0) {
        if (!thread || WaitForSingleObject(thread, timeout) != WAIT_OBJECT_0) return {};
        CloseHandle(thread);
        thread = nullptr;
        return std::move(data);
    }
};

struct Login {
    std::wstring exe;
    bool autoStarted, enabled;
    windows_startup::Result status{};
    void run() {
        mark("login.begin");
        status = autoStarted ? windows_startup::queryStatus(exe)
                             : windows_startup::applyPreference(enabled, exe);
        mark("login.end", status.winError);
    }
};

struct Libraries {
    std::wstring directory;
    std::string version;
    int language;
    SkinLibrary skins{};
    KeyboardSkinLibrary keyboard{};
    void run() {
        // Parsing and directory lookup use thread-local copies. In particular
        // a settings language change cannot race parsing on this thread.
        SkinLibrary::customDir() = directory;
        SkinSpec::appVersion() = version;
        kuro_i18n::currentLanguage() = language;
        mark("skins.begin");
        const auto hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        skins.reload();
        mark("skins.end", skins.storageError);
        mark("keyboard.begin");
        keyboard.reload();
        mark("keyboard.end", keyboard.storageError);
        if (SUCCEEDED(hr)) CoUninitialize();
    }
};
} // namespace boot
