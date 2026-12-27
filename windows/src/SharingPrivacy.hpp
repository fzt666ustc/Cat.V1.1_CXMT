#pragma once

#include <windows.h>
#include <dwmapi.h>
#include <algorithm>
#include <atomic>
#include <cwchar>
#include <string_view>
#include <memory>
#include <new>
#include <vector>
#include "SharingControls.hpp"

// Presenter evidence only. No pixels, audio, keystrokes, chat history, network,
// or saved window captions. All cross-process queries run off the UI thread.
namespace shareprivacy {

inline constexpr UINT Changed = WM_APP + 29;
enum class Kind { Other, Meeting, Browser };
inline Kind client(DWORD pid) {
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return Kind::Other;
    wchar_t path[1024]{};
    DWORD length = ARRAYSIZE(path);
    bool ok = QueryFullProcessImageNameW(process, 0, path, &length) != 0;
    CloseHandle(process);
    if (!ok) return Kind::Other;
    const wchar_t* exe = wcsrchr(path, L'\\');
    exe = exe ? exe + 1 : path;
    for (auto name : {L"Feishu.exe", L"Lark.exe", L"FeishuMeeting.exe", L"LarkMeeting.exe",
                      L"DingTalk.exe", L"iDingTalk.exe", L"DingTalkMeeting.exe", L"DingTalkApp.exe"})
        if (!_wcsicmp(exe, name)) return Kind::Meeting;
    for (auto name : {L"chrome.exe", L"msedge.exe"})
        if (!_wcsicmp(exe, name)) return Kind::Browser;
    return Kind::Other;
}

inline bool presenting(const wchar_t* title, Kind kind) {
    if (kind == Kind::Other || !title) return false;
    using Text = std::wstring_view;
    auto eq = [](Text a, Text b) {
        return a.size() == b.size() && !_wcsnicmp(a.data(), b.data(), a.size());
    };
    auto trim = [](Text s) {
        auto first = s.find_first_not_of(L" \t　");
        return first == Text::npos ? Text{} : s.substr(first, s.find_last_not_of(L" \t　") - first + 1);
    };
    Text text = trim(title);
    if (text.empty()) return false;
    if (kind == Kind::Browser) {
        // Require the complete Chromium notice and a host, not a speaker's name.
        Text host;
        for (Text suffix : {L" is sharing your screen.", L" is sharing your screen and audio.",
                            L" is sharing a window.", L" is sharing a window and audio.",
                            L"正在共享您的屏幕。", L"正在共享您的屏幕和音频。",
                            L"正在分享窗口。", L"正在分享窗口和音频。"}) {
            if (text.size() > suffix.size() && eq(text.substr(text.size() - suffix.size()), suffix)) {
                host = trim(text.substr(0, text.size() - suffix.size()));
                break;
            }
        }
        if (host.size() >= 2 && host.front() == L'“' && host.back() == L'”')
            host = host.substr(1, host.size() - 2);
        if (eq(host.substr(0, 8), L"https://")) host.remove_prefix(8);
        else if (eq(host.substr(0, 7), L"http://")) host.remove_prefix(7);
        auto colon = host.rfind(L':');
        if (colon != Text::npos && host.back() != L']') {
            Text port = host.substr(colon + 1);
            if (port.empty() || port.size() > 5) return false;
            unsigned number = 0;
            for (wchar_t c : port) {
                if (c < L'0' || c > L'9') return false;
                number = number * 10 + (c - L'0');
            }
            if (!number || number > 65535) return false;
            host = host.substr(0, colon);
        }
        if (eq(host, L"localhost") || eq(host, L"[::1]")) return true;
        if (host.empty() || host.size() > 253 || host.find(L'.') == Text::npos) return false;
        size_t label = 0;
        for (wchar_t c : host) {
            if (c == L'.') {
                if (!label) return false;
                label = 0;
                continue;
            }
            if (!((c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
                  (c >= L'0' && c <= L'9') || (c >= 0x4e00 && c <= 0x9fff) ||
                  (c == L'-' && label))) return false;
            if (++label > 63) return false;
        }
        return label && host.back() != L'-' && host.find(L"-.") == Text::npos;
    }

    // Only a clock and terminal punctuation may follow a complete presenter status.
    auto space = text.find_last_of(L" \t　");
    if (space != Text::npos) {
        Text clock = text.substr(space + 1);
        // m:ss or h:mm:ss, with or without a leading zero.
        const size_t n = clock.size();
        const bool hours = n == 7 || n == 8;
        if ((n == 4 || n == 5 || hours) && clock[n-3] == L':' && clock[n-2] < L'6' &&
            (!hours || (clock[n-6] == L':' && clock[n-5] < L'6')) &&
            clock.find_first_not_of(L"0123456789:") == Text::npos &&
            std::count(clock.begin(), clock.end(), L':') == (hours ? 2 : 1))
            text = trim(text.substr(0, space));
    }
    if (!text.empty() && (text.back() == L'。' || text.back() == L'.')) text.remove_suffix(1);
    for (Text action : actions)
        if (eq(text, action)) return true;
    for (Text phrase : {L"屏幕共享中", L"共享已暂停", L"屏幕共享已暂停", L"正在分享屏幕",
                        L"Sharing paused", L"Screen sharing paused", L"Screen sharing is paused",
                        L"You are presenting", L"Your screen is being shared"})
        if (eq(text, phrase)) return true;
    for (Text prefix : {L"你正在共享你的", L"您正在共享您的", L"你正在共享", L"您正在共享",
                        L"正在共享您的", L"正在共享你的", L"正在共享"}) {
        if (text.substr(0, prefix.size()) != prefix) continue;
        Text object = text.substr(prefix.size());
        return object == L"应用窗口" || object == L"屏幕" || object == L"桌面" || object == L"窗口" || object == L"整个屏幕" ||
               object == L"屏幕和音频" || object == L"窗口和音频";
    }
    for (Text prefix : {L"You are sharing ", L"You're sharing ", L"You’re sharing "}) {
        if (!eq(text.substr(0, prefix.size()), prefix)) continue;
        Text object = text.substr(prefix.size());
        return eq(object, L"your screen") || eq(object, L"an application") || eq(object, L"a window") || eq(object, L"your desktop") ||
               eq(object, L"your entire screen") || eq(object, L"your screen and audio") ||
               eq(object, L"a window and audio");
    }
    return false;
}

struct Bar {
    HWND hwnd{};
    DWORD pid{};
    bool same(const Bar& other) const { return hwnd == other.hwnd && pid == other.pid; }
    bool alive() const {
        DWORD owner = 0;
        return hwnd && GetWindowThreadProcessId(hwnd, &owner) && pid == owner;
    }
};

struct Scan {
    struct Candidate { Bar bar; Kind kind; };
    std::vector<Candidate> bars;
    std::vector<std::pair<DWORD, Kind>> processes;
    static BOOL CALLBACK collect(HWND w, LPARAM data) {
        auto& s = *reinterpret_cast<Scan*>(data);
        if (!IsWindowVisible(w) || IsIconic(w)) return TRUE;
        RECT rect{};
        if (!GetWindowRect(w, &rect)) return TRUE;
        const int h = rect.bottom - rect.top, width = rect.right - rect.left;
        if (h < 12 || width < 55 || (h > 175 && width > 160 && width < h * 2) || h > 520) return TRUE;
        const LONG_PTR ex = GetWindowLongPtrW(w, GWL_EXSTYLE);
        if (!(ex & (WS_EX_TOPMOST | WS_EX_TOOLWINDOW)) &&
            !(GetWindowLongPtrW(w, GWL_STYLE) & WS_POPUP)) return TRUE;
        DWORD pid = 0;
        if (!GetWindowThreadProcessId(w, &pid) || !pid || pid == GetCurrentProcessId()) return TRUE;
        auto it = std::find_if(s.processes.begin(), s.processes.end(), [pid](auto& proc){ return proc.first == pid; });
        const Kind kind = it == s.processes.end() ? s.processes.emplace_back(pid, client(pid)).second : it->second;
        if (kind == Kind::Other) return TRUE;
        if (kind == Kind::Browser && (!(ex & WS_EX_TOPMOST) || (GetWindowLongPtrW(w, GWL_STYLE)&WS_CAPTION))) return TRUE;
        DWORD cloaked = 0;
        if (SUCCEEDED(DwmGetWindowAttribute(w, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked) return TRUE;
        s.bars.push_back({{w, pid}, kind});
        return TRUE;
    }
    struct Buttons {
        // The stop action can follow the camera, microphone and other tools.
        // Keep the old 6 x 25 ms per-toolbar budget even with more buttons.
        ULONGLONG deadline = GetTickCount64() + 150;
        int remaining = 16;
        bool found = false;
    };
    static BOOL CALLBACK button(HWND w, LPARAM data) {
        auto& state = *reinterpret_cast<Buttons*>(data);
        wchar_t cls[32]{};
        if (!IsWindowVisible(w) || !GetClassNameW(w, cls, ARRAYSIZE(cls)) || _wcsicmp(cls, L"Button")) return TRUE;
        const auto now = GetTickCount64();
        if (now >= state.deadline) return FALSE;
        const auto timeout = static_cast<DWORD>(std::min<ULONGLONG>(25, state.deadline - now));
        wchar_t text[64]{};
        DWORD_PTR copied = 0;
        if (SendMessageTimeoutW(w, WM_GETTEXT, ARRAYSIZE(text), reinterpret_cast<LPARAM>(text),
                                SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT, timeout, &copied) && copied &&
            presenting(text, Kind::Meeting)) state.found = true;
        return !state.found && --state.remaining > 0;
    }
    // Publish the first hit before any slower checks. Keep discovering other
    // toolbars in the same scan in case one folds before the first closes.
    template<class FirstHit>
    bool find(Controls* controls, std::vector<Bar>& hits, const std::vector<Bar>& known, FirstHit first) {
        if (!EnumWindows(collect, reinterpret_cast<LPARAM>(this))) return false;
        auto record = [&](Bar bar) {
            if (hits.empty()) first();
            hits.push_back(bar);
        };
        std::vector<Bar> native, custom;
        for (const auto& c : bars) {
            // Session holds confirmed HWND/PID pairs until destruction.
            if (std::any_of(known.begin(), known.end(), [&](Bar b){ return b.same(c.bar); })) continue;
            wchar_t caption[384]{};
            if (!c.bar.alive()) continue;
            if (GetWindowTextW(c.bar.hwnd, caption, ARRAYSIZE(caption)) && presenting(caption,c.kind))
                record(c.bar);
            else if (c.kind == Kind::Meeting) native.push_back(c.bar);
        }
        for (const auto& bar : native) {
            if (!bar.alive()) continue;
            Buttons b;
            EnumChildWindows(bar.hwnd, button, reinterpret_cast<LPARAM>(&b));
            if (b.found) record(bar);
            else custom.push_back(bar);
        }
        if (controls) {
            for (const auto& bar : custom) {
                if (bar.alive() && controls->hasStopButton(bar.hwnd)) record(bar);
            }
        }
        return true;
    }
};

// Collapsing a known toolbar or switching displays is not a stop signal.
// Start the grace period on the first successful *negative* scan, never on
// the last positive one. Long stalls and suspend invalidate a partial grace.
struct Session {
    std::vector<Bar> known;
    ULONGLONG missingSince = 0, previous = 0;
    bool active = false;
    void update(const std::vector<Bar>& hits, ULONGLONG now) {
        known.erase(std::remove_if(known.begin(),known.end(),[](Bar bar){ return !bar.alive(); }),known.end());
        for (auto hit : hits)
            if (std::none_of(known.begin(),known.end(),[hit](Bar bar){return bar.same(hit);}))
                known.push_back(hit);
        if (!known.empty()) {
            active = true;
            missingSince = 0;
        } else if (active) {
            if (!missingSince || now - previous > 1650) missingSince = now;
            if (now - missingSince >= 3000) active = false;
        }
        previous = now;
    }
};

class Monitor {
    struct State {
        HWND target;
        HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HANDLE first = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        std::atomic<bool> enabled{true}, quit{false}, active{false};
        std::atomic<bool> resetSession{false};
        std::atomic<unsigned> requested{1}, completed{0};
        explicit State(HWND w) : target(w) {}
        ~State() { if (event) CloseHandle(event); if (first) CloseHandle(first); }
    };
    using Ref = std::shared_ptr<State>;
    Ref state;
    static DWORD WINAPI run(void* raw) {
        std::unique_ptr<Ref> owner(static_cast<Ref*>(raw));
        auto& s = **owner;
        const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        {
            Controls controls;
            Session session;
            while (!s.quit) {
                DWORD wait = INFINITE;
                if (s.enabled) {
                    const auto generation = s.requested.load();
                    if (s.resetSession.exchange(false)) session = {};
                    Scan scan;
                    std::vector<Bar> hits;
                    auto publish = [&](bool active) {
                        if (s.quit || !s.enabled || generation != s.requested.load()) return;
                        const bool changed = s.active.exchange(active) != active;
                        if (s.completed.exchange(generation) != generation || changed) {
                            SetEvent(s.first);
                            PostMessageW(s.target, Changed, 0, 0);
                        }
                    };
                    if (scan.find(SUCCEEDED(hr) ? &controls : nullptr, hits, session.known, [&]{ publish(true); })) {
                        session.update(hits, GetTickCount64());
                        publish(session.active);
                    } else session.missingSince = 0;
                    wait = session.active || !scan.bars.empty() ? 420 : 950;
                } else session = {};
                WaitForSingleObject(s.event, wait);
            }
        }
        if (SUCCEEDED(hr)) CoUninitialize();
        return 0;
    }
public:
    bool start(HWND target) {
        if (state) {
            // A provider call can span both clicks of an explicit off/on.
            // Ordinary rechecks must still retain folded toolbars.
            if (!state->enabled) state->resetSession = true;
            state->enabled = true;
            recheck();
            return true;
        }
        auto next = std::make_shared<State>(target);
        if (!next->event || !next->first) return false;
        auto arg = new(std::nothrow) Ref(next);
        if (!arg) return false;
        HANDLE thread = CreateThread(nullptr, 0, run, arg, 0, nullptr);
        if (!thread) { delete arg; return false; }
        CloseHandle(thread);
        state = std::move(next);
        return true;
    }
    void recheck() {
        if (!state || !state->enabled) return;
        ResetEvent(state->first);
        ++state->requested;
        request();
    }
    bool pending() const {
        return state && state->enabled && state->completed.load() != state->requested.load();
    }
    void waitForInitialScan(DWORD timeout) const {
        if (pending()) WaitForSingleObject(state->first, timeout);
    }
    bool hidden() const { return state && state->enabled && state->active; }
    void disable() { if (state) { state->enabled = false; SetEvent(state->event); } }
    void request() { if (state && state->enabled) SetEvent(state->event); }
    ~Monitor() {
        if (state) { state->quit = true; SetEvent(state->event); }
    }
};
} // namespace shareprivacy
