#pragma once
#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "BundledCatSkins.hpp"
#include "../../shared/SkinSpec.hpp"
#include "../../shared/KeyboardSkinSpec.hpp"

inline std::wstring utf8ToWide(const std::string& s) {
  if (s.empty()) return std::wstring();
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
  std::wstring w((size_t)std::max(0, n), L'\0');
  if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
  return w;
}

inline std::string wideToUtf8(const std::wstring& w) {
  if (w.empty()) return std::string();
  int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
  std::string s((size_t)std::max(0, n), '\0');
  if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
  return s;
}

template<class T> inline bool skinOrder(const T& a, const T& b) {
  return a.name == b.name ? a.id < b.id : a.name < b.name;
}

// A profile sync or virus scan can lock one file between listing the
// directory and opening it. Only reuse its last parsed version if that exact
// path is still listed but cannot be read. A successful read always wins.
using SkinSources=std::map<std::wstring,std::string>;
template<class T> struct PreviousSkins {
  std::vector<T> items;
  SkinSources paths;
  PreviousSkins(std::vector<T>& live,SkinSources& files){
    items.swap(live);
    paths.swap(files);
  }
  bool recover(const std::wstring& path,T& out,DWORD& error) const{
    error=ERROR_READ_FAULT;
    auto old=paths.find(path);
    if(old!=paths.end())for(const auto& item:items)if(item.id==old->second){
      out=item;
      return true;
    }
    return false;
  }
};

struct SkinLibrary {
  std::vector<SkinSpec> skins;
  DWORD storageError = 0;
  std::wstring loadedDir;
  SkinSources sources;

  static std::wstring baseDir() {
    wchar_t path[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, path)) && path[0]) return std::wstring(path) + L"\\KuroCat";
    wchar_t env[MAX_PATH] = {0};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", env, MAX_PATH);
    return (n > 0 && n < MAX_PATH ? std::wstring(env) : std::wstring(L".")) + L"\\KuroCat";
  }
  static std::wstring& customDir() {
    static thread_local std::wstring d;
    return d;
  }
  static std::wstring trimmedDir(std::wstring d) {
    while (!d.empty() && (d.back() == L' ' || d.back() == L'\t' || d.back() == L'\r' || d.back() == L'\n')) d.pop_back();
    size_t start = 0;
    while (start < d.size() && (d[start] == L' ' || d[start] == L'\t')) ++start;
    if (start > 0) d.erase(0, start);
    while (d.size() > 3 && (d.back() == L'\\' || d.back() == L'/')) d.pop_back();
    return d;
  }
  static std::wstring defaultDir() { return baseDir() + L"\\skins"; }
  static std::wstring dir() {
    std::wstring custom = trimmedDir(customDir());
    return custom.empty() ? defaultDir() : custom;
  }
  static bool isUsingCustomDir() {
    std::wstring custom = trimmedDir(customDir());
    return !custom.empty() && _wcsicmp(custom.c_str(), defaultDir().c_str()) != 0;
  }

  static bool ensureDir(const std::wstring& d = dir()) {
    int rc = SHCreateDirectoryExW(nullptr, d.c_str(), nullptr);
    if (rc == ERROR_SUCCESS || rc == ERROR_ALREADY_EXISTS || rc == ERROR_FILE_EXISTS) return true;
    DWORD attrs = GetFileAttributesW(d.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
  }

  static bool readFile(const std::wstring& path, std::string& bytes, std::string& error) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { error = "无法打开这个文件"; return false; }
    LARGE_INTEGER size = {};
    if (!GetFileSizeEx(h, &size) || size.QuadPart > (LONGLONG)SkinSpec::MaxFileBytes) {
      CloseHandle(h);
      error = size.QuadPart > (LONGLONG)SkinSpec::MaxFileBytes ? "皮肤文件超过 2 MB 上限" : "无法读取这个文件";
      return false;
    }
    bytes.assign((size_t)size.QuadPart, '\0');
    DWORD read = 0;
    BOOL ok = bytes.empty() || ReadFile(h, &bytes[0], (DWORD)bytes.size(), &read, nullptr);
    CloseHandle(h);
    if (!ok || read != bytes.size()) { error = "无法读取这个文件"; return false; }
    return true;
  }

  void reload() {
    PreviousSkins<SkinSpec> previous(skins,sources);
    bundledPaths.clear();
    storageError = 0;
    const auto storage = loadedDir = dir();
    bool checked = false, writable = false;
    for (const auto& preset : bundled_cat_skins::presets) {
      const auto path = storage + L"\\" + preset.fileName;
      std::string bytes, error;
      SkinSpec skin;
      const bool read=readFile(path, bytes, error);
      const bool reused=!read&&GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES&&
                        previous.recover(path,skin,storageError);
      if (!reused&&(!read||!SkinSpec::parse(bytes, skin, error))) {
        std::string presetBytes = bundled_cat_skins::presetJson(preset);
        if (!SkinSpec::parse(presetBytes, skin, error)) continue;
        if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
          const DWORD error = GetLastError();
          if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) {
            storageError = error;
          } else {
            if (!checked) {
              checked = true;
              writable = ensureDir(storage);
              if (!writable) storageError = GetLastError();
            }
            if (writable && !writeSkinFile(path, presetBytes, false)) storageError = GetLastError();
          }
        }
      }
      if (!preset.displayName.empty() && skin.name == preset.oldDefaultName) {
        skin.name = preset.displayName;
      }
      sources.emplace(path,skin.id);
      bundledPaths.emplace(skin.id, path);
      skins.push_back(std::move(skin));
    }
    bundledCount = skins.size();
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((storage + L"\\*.kurocat").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) {
      const DWORD error = GetLastError();
      if (error != ERROR_FILE_NOT_FOUND) storageError = error;
    } else {
      do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (std::any_of(std::begin(bundled_cat_skins::presets), std::end(bundled_cat_skins::presets),
                [&](const auto& preset) { return _wcsicmp(preset.fileName, fd.cFileName) == 0; })) continue;
        std::string bytes, error;
        SkinSpec skin;
        const auto path=storage + L"\\" + fd.cFileName;
        if (readFile(path, bytes, error) ? SkinSpec::parse(bytes, skin, error)
                                         : previous.recover(path,skin,storageError)) {
          sources.emplace(path,skin.id);
          if (!find(skin.id))skins.push_back(std::move(skin));
        }
      } while (FindNextFileW(h, &fd));
      FindClose(h);
    }
    const auto importedBegin = skins.begin() + bundledCount;
    std::sort(importedBegin, skins.end(), skinOrder<SkinSpec>);
  }

  size_t importedCount() const {
    // Presets are also stored on disk and can be renamed.
    return std::count_if(skins.begin(), skins.end(), [this](const SkinSpec& skin) {
      return bundledPaths.count(skin.id) == 0;
    });
  }

  const SkinSpec* find(const std::string& id) const {
    for (const auto& s : skins) if (s.id == id) return &s;
    return nullptr;
  }

  bool importFile(const std::wstring& path, std::string& idOut, std::string& error) {
    std::string bytes;
    return readFile(path, bytes, error)&&importBytes(bytes,idOut,error);
  }
  bool importBytes(const std::string& bytes,std::string& idOut,std::string& error){
    SkinSpec spec;
    if (!SkinSpec::parse(bytes, spec, error)) return false;
    if (!ensureDir()) { error = "无法创建皮肤文件夹 " + wideToUtf8(dir()); return false; }

    std::wstring target = dir() + L"\\" + utf8ToWide(spec.id) + L".kurocat";
    if (!SkinLibrary::installCopy(target, bytes, error)) return false;
    idOut = spec.id;
    sources[target]=idOut;
    if (loadedDir != dir()) reload();
    else if (!find(idOut)) {
      auto pos = std::lower_bound(skins.begin() + bundledCount, skins.end(), spec, skinOrder<SkinSpec>);
      skins.insert(pos, std::move(spec));
    }
    return true;
  }

  // Content-addressed copies are immutable. A collaborator may have
  // replaced a file on disk since the last refresh.
  static bool installCopy(const std::wstring& path, const std::string& bytes, std::string& error) {
    if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
      std::string found;
      if (readFile(path, found, error) && found == bytes) return true;
      error = "已有文件已变更或无法读取，请检查皮肤文件夹。";
      return false;
    }
    if (writeSkinFile(path, bytes, false)) return true;
    error = "无法保存皮肤，请检查磁盘空间和写入权限。";
    return false;
  }

  bool canDelete(const std::string& id) const {
    if (id.size() != 16 || id.find_first_not_of("0123456789abcdef") != std::string::npos
      || bundledPaths.count(id) != 0 || find(id) == nullptr) return false;
    const DWORD attrs = GetFileAttributesW((dir() + L"\\" + utf8ToWide(id) + L".kurocat").c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
  }

  bool remove(const std::string& id) {
    if (!canDelete(id)) return false;
    const auto path = dir() + L"\\" + utf8ToWide(id) + L".kurocat";
    std::string bytes, error;
    if (!readFile(path, bytes, error) || SkinSpec::contentId(bytes) != id || !DeleteFileW(path.c_str())) return false;
    reload();
    return true;
  }

  static std::string jsonEscapeString(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
      switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
          if (c < 0x20) {
            char buf[7];
            std::snprintf(buf, sizeof buf, "\\u%04x", (unsigned)c);
            out += buf;
          } else {
            out += (char)c;
          }
          break;
      }
    }
    out += '"';
    return out;
  }

  static bool replaceTopLevelName(const std::string& src, const std::string& newName, std::string& out) {
    size_t i = 0, n = src.size();
    if (n >= 3 && (uint8_t)src[0] == 0xEF && (uint8_t)src[1] == 0xBB && (uint8_t)src[2] == 0xBF) i = 3;
    auto skipWs = [&]() { while (i < n && (src[i] == ' ' || src[i] == '\t' || src[i] == '\r' || src[i] == '\n')) ++i; };
    auto skipString = [&](std::string* rawOut = nullptr) -> bool {
      if (i >= n || src[i] != '"') return false;
      size_t start = i++;
      while (i < n) {
        char c = src[i++];
        if (c == '\\') { if (i < n) ++i; continue; }
        if (c == '"') { if (rawOut) *rawOut = src.substr(start + 1, i - start - 2); return true; }
      }
      return false;
    };
    skipWs();
    if (i >= n || src[i] != '{') return false;
    ++i;
    int depth = 1;
    size_t valStart = std::string::npos, valEnd = std::string::npos;
    while (i < n && depth > 0) {
      skipWs();
      if (i >= n) break;
      if (depth == 1 && src[i] == '"') {
        std::string key;
        if (!skipString(&key)) return false;
        skipWs();
        if (i < n && src[i] == ':') {
          ++i; skipWs();
          if (key == "name" && i < n && src[i] == '"') {
            size_t s = i;
            if (!skipString(nullptr)) return false;
            valStart = s;
            valEnd = i;
          }
        }
        continue;
      }
      char c = src[i];
      if (c == '"') { if (!skipString(nullptr)) return false; continue; }
      if (c == '{' || c == '[') ++depth;
      else if (c == '}' || c == ']') --depth;
      ++i;
    }
    if (valStart == std::string::npos) return false;
    out = src.substr(0, valStart) + jsonEscapeString(newName) + src.substr(valEnd);
    return true;
  }

  bool rename(const std::string& id, const std::string& rawNewName, std::string& newIdOut, std::string& error) {
    if (id.size() != 16 || id.find_first_not_of("0123456789abcdef") != std::string::npos) {
      error = "无效的皮肤 ID";
      return false;
    }
    std::string cleaned = skinparse::trimmedUtf8(rawNewName, 40);
    if (cleaned.empty()) {
      error = "皮肤名称不能为空";
      return false;
    }
    const auto bundled = bundledPaths.find(id);
    const bool isBundled = bundled != bundledPaths.end();
    const auto oldPath = isBundled ? bundled->second : dir() + L"\\" + utf8ToWide(id) + L".kurocat";
    std::string bytes;
    if (!readFile(oldPath, bytes, error) || SkinSpec::contentId(bytes) != id) {
      error = "原皮肤文件已变更或无法读取。请刷新后重试。";
      return false;
    }
    std::string updated;
    if (!replaceTopLevelName(bytes, cleaned, updated)) {
      error = "无法定位皮肤 JSON 中的 name 字段";
      return false;
    }
    SkinSpec checkSpec;
    if (!SkinSpec::parse(updated, checkSpec, error)) return false;
    if (!ensureDir()) { error = "无法访问皮肤文件夹"; return false; }
    const auto newPath = isBundled ? oldPath : dir() + L"\\" + utf8ToWide(checkSpec.id) + L".kurocat";
    if (updated == bytes) { newIdOut = id; return true; }
    if (find(checkSpec.id)) { error = "已有相同的皮肤，请换个名称。"; return false; }
    if (!writeSkinFile(newPath, updated, isBundled)) {
      error = "保存重命名后的皮肤失败";
      return false;
    }
    if (newPath != oldPath && !DeleteFileW(oldPath.c_str())) {
      error = DeleteFileW(newPath.c_str()) ? "原皮肤被占用，已撤销本次更名。"
                                           : "原皮肤被占用，副本未能撤销，请检查皮肤文件夹。";
      reload();
      return false;
    }
    newIdOut = checkSpec.id;
    reload();
    return true;
  }

private:
  size_t bundledCount = 0;
  std::map<std::string, std::wstring> bundledPaths;

  static bool writeSkinFile(const std::wstring& path, std::string_view bytes, bool replace) {
    static LONG serial = 0;
    std::wstring tmp;
    HANDLE h = INVALID_HANDLE_VALUE;
    for (unsigned i = 0; i < 8; ++i) {
      tmp = path + L"." + std::to_wstring(GetCurrentProcessId()) + L"-" +
        std::to_wstring(InterlockedIncrement(&serial)) + L".tmp";
      h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (h != INVALID_HANDLE_VALUE || GetLastError() != ERROR_FILE_EXISTS) break;
    }
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(h, bytes.data(), (DWORD)bytes.size(), &written, nullptr) && written == bytes.size();
    if (ok) ok = FlushFileBuffers(h);
    ok = CloseHandle(h) && ok;
    if (!ok || !MoveFileExW(tmp.c_str(), path.c_str(), replace ? MOVEFILE_REPLACE_EXISTING : 0)) {
      const DWORD error = ok ? GetLastError() : ERROR_WRITE_FAULT;
      DeleteFileW(tmp.c_str());
      SetLastError(error);
      return false;
    }
    return true;
  }
};

struct KeyboardSkinLibrary {
  std::vector<KeyboardSkinSpec> skins; // sorted by name
  DWORD storageError = 0;
  std::wstring loadedDir;
  SkinSources sources;

  static std::wstring directory() { return SkinLibrary::baseDir() + L"\\keyboards"; }

  static bool ensureDir() {
    for (const std::wstring& d : {SkinLibrary::baseDir(), directory()}) {
      if (!CreateDirectoryW(d.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    }
    return true;
  }

  static bool readFile(const std::wstring& path, std::string& bytes, std::string& error) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { error = "无法打开这个文件"; return false; }
    LARGE_INTEGER size = {};
    if (!GetFileSizeEx(h, &size) || size.QuadPart > (LONGLONG)KeyboardSkinSpec::MaxFileBytes) {
      CloseHandle(h);
      error = size.QuadPart > (LONGLONG)KeyboardSkinSpec::MaxFileBytes ? "键盘皮肤文件超过 256 KB 上限" : "无法读取这个文件";
      return false;
    }
    bytes.assign((size_t)size.QuadPart, '\0');
    DWORD read = 0;
    BOOL ok = bytes.empty() || ReadFile(h, &bytes[0], (DWORD)bytes.size(), &read, nullptr);
    CloseHandle(h);
    if (!ok || read != bytes.size()) { error = "无法读取这个文件"; return false; }
    return true;
  }

  static bool looksLikeKeyboardFile(const std::wstring& path) {
    size_t slash = path.find_last_of(L"\\/");
    size_t dot = path.find_last_of(L'.');
    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) return false;
    std::wstring ext = path.substr(dot + 1);
    for (wchar_t& ch : ext) {
      if (ch >= L'A' && ch <= L'Z') ch = (wchar_t)(ch - L'A' + L'a');
    }
    if (ext == L"kurokb") return true;
    if (ext != L"json") return false;
    std::string bytes, err;
    if (!readFile(path, bytes, err)) return false;
    skinjson::Value root;
    skinjson::Parser parser(bytes);
    if (!parser.parseDocument(root, err) || root.type != skinjson::Value::JObject) return false;
    const skinjson::Value* cols = root.get("colors");
    return cols != nullptr && cols->type == skinjson::Value::JObject;
  }

  void reload() {
    PreviousSkins<KeyboardSkinSpec> previous(skins,sources);
    storageError = 0;
    const auto storage = loadedDir = directory();
    auto loadPattern = [&](const wchar_t* pattern) {
      WIN32_FIND_DATAW fd;
      HANDLE h = FindFirstFileW((storage + pattern).c_str(), &fd);
      if (h == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) storageError = error;
        return;
      }
      do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::string bytes, err;
        KeyboardSkinSpec s;
        const auto path=storage + L"\\" + fd.cFileName;
        if (readFile(path, bytes, err) ? KeyboardSkinSpec::parse(bytes, s, err)
                                       : previous.recover(path,s,storageError)) {
          sources.emplace(path,s.id);
          if (!find(s.id))skins.push_back(std::move(s));
        }
      } while (FindNextFileW(h, &fd));
      FindClose(h);
    };
    loadPattern(L"\\*.kurokb");
    loadPattern(L"\\*.json");
    std::sort(skins.begin(), skins.end(), skinOrder<KeyboardSkinSpec>);
  }

  const KeyboardSkinSpec* find(const std::string& id) const {
    if (id.empty()) return nullptr;
    for (const auto& s : skins) if (s.id == id) return &s;
    return nullptr;
  }

  bool importFile(const std::wstring& path, std::string& idOut, std::string& error) {
    std::string bytes;
    return readFile(path, bytes, error)&&importBytes(bytes,idOut,error);
  }
  bool importBytes(const std::string& bytes,std::string& idOut,std::string& error){
    KeyboardSkinSpec spec;
    if (!KeyboardSkinSpec::parse(bytes, spec, error)) return false;
    if (!ensureDir()) { error = "无法创建键盘皮肤文件夹 %APPDATA%\\KuroCat\\keyboards"; return false; }
    std::wstring target = directory() + L"\\" + utf8ToWide(spec.id) + L".kurokb";
    if (!SkinLibrary::installCopy(target, bytes, error)) return false;
    idOut = spec.id;
    sources[target]=idOut;
    if (loadedDir != directory()) reload();
    else if (!find(idOut)) {
      auto pos = std::lower_bound(skins.begin(), skins.end(), spec, skinOrder<KeyboardSkinSpec>);
      skins.insert(pos, std::move(spec));
    }
    return true;
  }

  bool remove(const std::string& id) {
    if (id.size() != 16 || id.find_first_not_of("0123456789abcdef") != std::string::npos) return false;
    const auto path = directory() + L"\\" + utf8ToWide(id) + L".kurokb";
    std::string bytes, error;
    bool ok = readFile(path, bytes, error) && SkinSpec::contentId(bytes) == id && DeleteFileW(path.c_str());
    reload();
    return ok;
  }
};
