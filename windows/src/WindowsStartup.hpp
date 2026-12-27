#pragma once

#include <windows.h>
#include <algorithm>
#include <cwctype>
#include <string>
#include <string_view>
#include <vector>

namespace windows_startup {

constexpr const wchar_t* kRunKeyPath = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr const wchar_t* kStartupApprovedKeyPath =
  L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
constexpr const wchar_t* kPoliciesExplorerKeyPath =
  L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer";
constexpr const wchar_t* kSettingsKeyPath = L"Software\\Cat.V1_CXMT";
constexpr const wchar_t* kPreferenceName = L"LaunchAtStartup";
constexpr const wchar_t* kValueName = L"Cat.V1_CXMT";
constexpr const wchar_t* kAutoStartFlag = L"--autostart";
constexpr size_t kMaxRunCommandLength = 260;

enum class Status {
  Enabled,
  Disabled,
  BlockedByPolicy,
  DisabledByTaskManager,
  Failed
};

struct Result {
  Status status = Status::Disabled;
  DWORD winError = ERROR_SUCCESS;
  bool actualEnabled = false;
  bool isEffectivelyEnabled() const { return actualEnabled; }
};

inline std::wstring formatCommand(std::wstring_view exePath) {
  if (exePath.empty()) return {};
  std::wstring cmd;
  cmd.reserve(exePath.size() + 16);
  cmd.push_back(L'"');
  cmd.append(exePath);
  cmd.append(L"\" ");
  cmd.append(kAutoStartFlag);
  return cmd;
}

inline std::wstring normalizePathForCompare(std::wstring_view raw) {
  std::wstring s(raw);
  while (!s.empty() && (s.front() == L' ' || s.front() == L'\t')) s.erase(s.begin());
  while (!s.empty() && (s.back() == L' ' || s.back() == L'\t')) s.pop_back();
  if (s.rfind(L"\\\\?\\", 0) == 0) s.erase(0, 4);
  for (wchar_t& ch : s) {
    if (ch == L'/') ch = L'\\';
    else if (ch >= L'A' && ch <= L'Z') ch = static_cast<wchar_t>(ch - L'A' + L'a');
  }
  return s;
}

inline std::wstring extractExePathFromCommand(std::wstring_view command, size_t* argsStartOut = nullptr) {
  size_t start = 0;
  while (start < command.size() && (command[start] == L' ' || command[start] == L'\t')) ++start;
  if (start >= command.size()) {
    if (argsStartOut) *argsStartOut = command.size();
    return {};
  }
  if (command[start] == L'"') {
    const size_t end = command.find(L'"', start + 1);
    if (end == std::wstring_view::npos) {
      if (argsStartOut) *argsStartOut = command.size();
      return std::wstring(command.substr(start + 1));
    }
    if (argsStartOut) *argsStartOut = end + 1;
    return std::wstring(command.substr(start + 1, end - start - 1));
  }
  const size_t end = command.find_first_of(L" \t", start);
  if (argsStartOut) *argsStartOut = (end == std::wstring_view::npos) ? command.size() : end;
  return std::wstring(command.substr(start, end == std::wstring_view::npos ? std::wstring_view::npos : end - start));
}

inline bool commandMatchesExe(std::wstring_view command, std::wstring_view exePath) {
  if (command.empty() || exePath.empty()) return false;
  size_t argsPos = 0;
  const std::wstring registeredExe = normalizePathForCompare(extractExePathFromCommand(command, &argsPos));
  const std::wstring expectedExe = normalizePathForCompare(exePath);
  if (registeredExe != expectedExe || argsPos >= command.size() ||
      (command[argsPos] != L' ' && command[argsPos] != L'\t')) return false;
  const auto first = command.find_first_not_of(L" \t", argsPos);
  if (first == std::wstring_view::npos) return false;
  const auto last = command.find_last_not_of(L" \t");
  return command.substr(first, last - first + 1) == kAutoStartFlag;
}

struct RegistryBackend {
  virtual ~RegistryBackend() = default;
  virtual bool isLocalUserRunPolicyDisabled() const {
    for (HKEY root : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) {
      DWORD val = 0, sz = sizeof(val);
      if (RegGetValueW(root, kPoliciesExplorerKeyPath, L"DisableCurrentUserRun",
              RRF_RT_REG_DWORD, nullptr, &val, &sz) == ERROR_SUCCESS) {
        if (val != 0) return true;
      }
    }
    return false;
  }
  virtual LONG readPreference(DWORD& value) const {
    DWORD bytes = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, kSettingsKeyPath, kPreferenceName,
              RRF_RT_REG_DWORD, nullptr, &value, &bytes);
  }
  virtual LONG writePreference(bool enabled) const {
    DWORD value = enabled ? 1 : 0;
    return RegSetKeyValueW(HKEY_CURRENT_USER, kSettingsKeyPath, kPreferenceName,
               REG_DWORD, &value, sizeof(value));
  }
  virtual LONG readRunValue(std::wstring& out) const {
    out.clear();
    DWORD type = 0, bytes = 0;
    LONG rc = RegGetValueW(HKEY_CURRENT_USER, kRunKeyPath, kValueName,
               RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND, &type, nullptr, &bytes);
    if (rc != ERROR_SUCCESS) return rc;
    if (bytes < sizeof(wchar_t) || bytes % sizeof(wchar_t) || bytes > 65536) return ERROR_INVALID_DATA;
    std::wstring buf(bytes / sizeof(wchar_t) + 1, L'\0');
    rc = RegGetValueW(HKEY_CURRENT_USER, kRunKeyPath, kValueName,
             RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND, &type, buf.data(), &bytes);
    if (rc != ERROR_SUCCESS) return rc;
    buf.resize(wcslen(buf.c_str()));
    if(type==REG_EXPAND_SZ) {
      const DWORD needed=ExpandEnvironmentStringsW(buf.c_str(),nullptr,0);
      if(!needed||needed>32768)return ERROR_INVALID_DATA;
      std::wstring expanded(needed,L'\0');
      if(ExpandEnvironmentStringsW(buf.c_str(),expanded.data(),needed)!=needed)return ERROR_INVALID_DATA;
      expanded.resize(needed-1);
      buf.swap(expanded);
    }
    out = std::move(buf);
    return ERROR_SUCCESS;
  }
  virtual LONG writeRunValue(const std::wstring& value) const {
    HKEY hKey = nullptr;
    LONG rc = RegCreateKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, nullptr, 0,
                 KEY_SET_VALUE, nullptr, &hKey, nullptr);
    if (rc != ERROR_SUCCESS) return rc;
    rc = RegSetValueExW(hKey, kValueName, 0, REG_SZ,
              reinterpret_cast<const BYTE*>(value.c_str()),
              static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(hKey);
    return rc;
  }
  virtual LONG deleteRunValue() const {
    HKEY hKey = nullptr;
    LONG rc = RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_SET_VALUE, &hKey);
    if (rc == ERROR_FILE_NOT_FOUND) return ERROR_SUCCESS;
    if (rc != ERROR_SUCCESS) return rc;
    rc = RegDeleteValueW(hKey, kValueName);
    RegCloseKey(hKey);
    return rc == ERROR_FILE_NOT_FOUND ? ERROR_SUCCESS : rc;
  }
  virtual bool isDisabledInStartupApproved() const {
    BYTE data[32]{};
    DWORD size = sizeof(data);
    if (RegGetValueW(HKEY_CURRENT_USER, kStartupApprovedKeyPath, kValueName,
            RRF_RT_REG_BINARY, nullptr, data, &size) == ERROR_SUCCESS && size >= 1) {
      return (data[0] & 0x01u) != 0;
    }
    return false;
  }
};

inline bool isPolicyError(LONG rc) {
  return rc == ERROR_ACCESS_DENIED || rc == ERROR_WRITE_PROTECT
    || rc == ERROR_ACCESS_DISABLED_BY_POLICY;
}

inline Result queryStatus(std::wstring_view exePath, const RegistryBackend& backend = RegistryBackend{}) {
  if (backend.isLocalUserRunPolicyDisabled()) {
    return {Status::BlockedByPolicy, ERROR_ACCESS_DISABLED_BY_POLICY, false};
  }
  std::wstring existing;
  const LONG rc = backend.readRunValue(existing);
  if (rc == ERROR_FILE_NOT_FOUND) {
    return {Status::Disabled, ERROR_SUCCESS, false};
  }
  if (rc != ERROR_SUCCESS) {
    return {isPolicyError(rc) ? Status::BlockedByPolicy : Status::Failed, static_cast<DWORD>(rc), false};
  }
  if (!commandMatchesExe(existing, exePath)) {
    return {Status::Disabled, ERROR_SUCCESS, false};
  }
  if (existing.size() > kMaxRunCommandLength) {
    return {Status::Failed, ERROR_FILENAME_EXCED_RANGE, false};
  }
  if (backend.isDisabledInStartupApproved()) {
    return {Status::DisabledByTaskManager, ERROR_SUCCESS, false};
  }
  return {Status::Enabled, ERROR_SUCCESS, true};
}

// The preference and the Windows entry are separate. A user may move the
// entire Cat folder, but an unrelated command must be left alone.
inline bool ownedEntry(std::wstring_view command,std::wstring_view exePath) {
  if (commandMatchesExe(command,exePath)) return true;
  const auto path=extractExePathFromCommand(command);
  const auto normalized=normalizePathForCompare(path);
  const size_t slash=normalized.find_last_of(L'\\');
  return slash!=std::wstring::npos && normalized.substr(slash+1)==L"cat.exe" &&
         commandMatchesExe(command,path);
}

inline Result applyPreference(bool wantEnabled, std::wstring_view exePath,
               const RegistryBackend& backend = RegistryBackend{}) {
  auto failure=[](LONG code,bool active=false) -> Result {
    return {isPolicyError(code)?Status::BlockedByPolicy:Status::Failed,DWORD(code),active};
  };
  if (wantEnabled && backend.isLocalUserRunPolicyDisabled()) return failure(ERROR_ACCESS_DISABLED_BY_POLICY);
  if (exePath.empty())return failure(ERROR_INVALID_PARAMETER);
  const auto cmd=formatCommand(exePath);
  if (wantEnabled&&cmd.size()>kMaxRunCommandLength)return failure(ERROR_FILENAME_EXCED_RANGE);
  std::wstring existing;
  const LONG read=backend.readRunValue(existing);
  if (read!=ERROR_SUCCESS&&read!=ERROR_FILE_NOT_FOUND)return failure(read);
  if (read==ERROR_SUCCESS&&!ownedEntry(existing,exePath))return failure(ERROR_ALREADY_EXISTS);
  if (!wantEnabled&&read==ERROR_FILE_NOT_FOUND)return {Status::Disabled,ERROR_SUCCESS,false};
  if (wantEnabled&&read==ERROR_SUCCESS&&commandMatchesExe(existing,exePath))return queryStatus(exePath,backend);
  const LONG rc=wantEnabled?backend.writeRunValue(cmd):backend.deleteRunValue();
  if (rc!=ERROR_SUCCESS)return failure(rc,queryStatus(exePath,backend).actualEnabled);
  // Roaming profiles can resolve a competing change after a successful
  // write. Report that outcome without repeatedly changing the value.
  if (!wantEnabled) {
    std::wstring latest;
    const auto after=backend.readRunValue(latest);
    if(after==ERROR_FILE_NOT_FOUND)return {Status::Disabled,ERROR_SUCCESS,false};
    if(after!=ERROR_SUCCESS)return failure(after);
    return failure(ERROR_RETRY,queryStatus(exePath,backend).actualEnabled);
  }
  const auto current=queryStatus(exePath,backend);
  return current.status==Status::Disabled?failure(ERROR_RETRY):current;
}

inline bool shouldLaunchAtSignIn(std::wstring_view exePath,
                const RegistryBackend& backend = RegistryBackend{}) {
  DWORD preference = 0;
  const LONG rc = backend.readPreference(preference);
  const bool allowed = rc == ERROR_FILE_NOT_FOUND || (rc == ERROR_SUCCESS && preference != 0);
  return allowed && queryStatus(exePath, backend).isEffectivelyEnabled();
}

inline std::wstring currentExecutablePath() {
  wchar_t path[32768]{};
  const DWORD len = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
  if (len == 0 || len >= ARRAYSIZE(path)) return {};
  return std::wstring(path, len);
}

inline std::wstring statusDescription(const Result& result, bool english) {
  switch (result.status) {
    case Status::Enabled:
      return english
        ? L"On \u00B7 Starts this Cat.exe when you sign in to Windows."
        : L"\u5DF2\u5F00\u542F \u00B7 \u767B\u5F55 Windows \u65F6\u81EA\u52A8\u542F\u52A8\u5F53\u524D Cat.exe\u3002";
    case Status::Disabled:
      return english
        ? L"Off \u00B7 Will not start automatically at sign-in."
        : L"\u5DF2\u5173\u95ED \u00B7 \u4E0D\u4F1A\u968F Windows \u767B\u5F55\u81EA\u52A8\u542F\u52A8\u3002";
    case Status::BlockedByPolicy:
      if (result.actualEnabled) {
        return english ? L"Windows blocked removal of the registered startup item."
               : L"Windows 阻止移除已登记的启动项。";
      }
      return english ? L"Windows or company policy blocked startup registration."
             : L"系统或公司策略阻止了启动项登记。";
    case Status::DisabledByTaskManager:
      return english
        ? L"Disabled in Windows Startup Apps (currently off)."
        : L"\u5DF2\u5728 Windows\u300C\u542F\u52A8\u5E94\u7528\u300D\u4E2D\u88AB\u7981\u7528\uFF08\u5F53\u524D\u672A\u751F\u6548\uFF09\u3002";
    case Status::Failed:
      if(result.winError==ERROR_ALREADY_EXISTS)
        return english?L"Another startup command uses this name. Ask IT to check it.":L"同名启动项内容不同，已保留原项。请联系 IT 核对。";
      if(result.winError==ERROR_RETRY)
        return english?L"Startup change did not stick. Check Windows Startup Apps.":L"更改未生效，请核对 Windows「启动应用」。";
      if (result.winError == ERROR_FILENAME_EXCED_RANGE) {
        return english ? L"Startup path is too long. Move Cat to a shorter folder."
               : L"自启路径过长。请将 Cat 移到路径较短的文件夹。";
      }
      return english
        ? (L"Couldn’t update startup settings (error " + std::to_wstring(result.winError) + L").")
        : (L"未能更新自启设置（错误码 " + std::to_wstring(result.winError) + L"）。");
  }
  return {};
}

} // namespace windows_startup
