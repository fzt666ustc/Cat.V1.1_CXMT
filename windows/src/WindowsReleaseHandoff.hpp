#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdio>
#include <sys/stat.h>
#endif

namespace windows_release {

// Independent CXMT Windows package release version (separate from upstream KuroCat 1.7.1 skin engine version).
// Pre-1.9 builds (V1.3–V1.8) do not handle WM_QUERY_CXMT_VERSION and return 0 from DefWindowProcW.
constexpr uint32_t kCxmtReleaseCode = 11705u; // Windows V1.17.1
constexpr const wchar_t* kCxmtReleaseLabel = L"Cat.V1.17.1_CXMT (11705)";
constexpr const wchar_t* kDogWorkshopVersion = L"20261228a";
constexpr const wchar_t* kOfflineWorkshopVersion = L"20261227f";

#ifdef _WIN32
constexpr UINT kMsgQueryCxmtVersion = WM_APP + 6;
#endif

enum class ExistingInstanceAction {
  ReuseExisting,
  PromptSwitchToNew
};

inline ExistingInstanceAction decideExistingInstanceAction(uint32_t runningVersion,
                             uint32_t launchingVersion,
                             bool autoStarted) {
  if (runningVersion < launchingVersion && !autoStarted) {
    return ExistingInstanceAction::PromptSwitchToNew;
  }
  return ExistingInstanceAction::ReuseExisting;
}

inline std::wstring utf8ToWideSimple(std::string_view utf8) {
  if (utf8.empty()) return {};
#ifdef _WIN32
  const int len = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
  if (len <= 0) return {};
  std::wstring out(static_cast<size_t>(len), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), out.data(), len);
  return out;
#else
  std::wstring out;
  size_t i = 0;
  while (i < utf8.size()) {
    unsigned char c = static_cast<unsigned char>(utf8[i]);
    uint32_t cp = 0;
    if (c < 0x80) {
      cp = c; i += 1;
    } else if ((c & 0xE0) == 0xC0 && i + 1 < utf8.size()) {
      cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(utf8[i + 1]) & 0x3Fu);
      i += 2;
    } else if ((c & 0xF0) == 0xE0 && i + 2 < utf8.size()) {
      cp = ((c & 0x0Fu) << 12) |
        ((static_cast<unsigned char>(utf8[i + 1]) & 0x3Fu) << 6) |
        (static_cast<unsigned char>(utf8[i + 2]) & 0x3Fu);
      i += 3;
    } else if ((c & 0xF8) == 0xF0 && i + 3 < utf8.size()) {
      cp = ((c & 0x07u) << 18) |
        ((static_cast<unsigned char>(utf8[i + 1]) & 0x3Fu) << 12) |
        ((static_cast<unsigned char>(utf8[i + 2]) & 0x3Fu) << 6) |
        (static_cast<unsigned char>(utf8[i + 3]) & 0x3Fu);
      i += 4;
    } else {
      cp = '?'; i += 1;
    }
    out.push_back(static_cast<wchar_t>(cp));
  }
  return out;
#endif
}

inline std::string wideToUtf8Simple(std::wstring_view wide) {
  if (wide.empty()) return {};
#ifdef _WIN32
  const int len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
  if (len <= 0) return {};
  std::string out(static_cast<size_t>(len), '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), out.data(), len, nullptr, nullptr);
  return out;
#else
  std::string out;
  for (wchar_t wc : wide) {
    uint32_t cp = static_cast<uint32_t>(wc);
    if (cp < 0x80) {
      out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
      out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
      out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
      out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
      out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
      out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
      out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
  }
  return out;
#endif
}

inline std::wstring buildWorkshopFileUrl(const std::wstring& localPath, const wchar_t* versionQuery) {
  std::wstring p = localPath;
  if (p.rfind(L"\\\\?\\UNC\\", 0) == 0) {
    p = L"\\\\" + p.substr(8);
  } else if (p.rfind(L"\\\\?\\", 0) == 0) {
    p = p.substr(4);
  }
  for (wchar_t& ch : p) {
    if (ch == L'\\') ch = L'/';
  }
  const std::string u8 = wideToUtf8Simple(p);
  if (u8.empty()) return {};

  const bool isUnc = u8.size() >= 2 && u8[0] == '/' && u8[1] == '/';
  const bool isPosixAbs = !isUnc && !u8.empty() && u8[0] == '/';
  std::wstring url = isUnc ? L"file:" : (isPosixAbs ? L"file://" : L"file:///");
  static constexpr wchar_t kHex[] = L"0123456789ABCDEF";
  for (size_t i = 0; i < u8.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(u8[i]);
    const bool isDriveColon = !isUnc && i == 1 && c == ':' &&
      ((u8[0] >= 'A' && u8[0] <= 'Z') || (u8[0] >= 'a' && u8[0] <= 'z'));
    const bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
      (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~' || c == '/';
    if (unreserved || isDriveColon) {
      url.push_back(static_cast<wchar_t>(c));
    } else {
      url.push_back(L'%');
      url.push_back(kHex[(c >> 4) & 0xF]);
      url.push_back(kHex[c & 0xF]);
    }
  }
  if (versionQuery && *versionQuery) {
    url += L"?v=";
    url += versionQuery;
  }
  return url;
}

inline std::wstring extractWorkshopVersion(std::string_view html) {
  auto isVerChar = [](char ch) {
    return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') ||
       (ch >= 'A' && ch <= 'Z') || ch == '.' || ch == '-' || ch == '_';
  };

  const size_t metaPos = html.find("kurocat-workshop-version");
  if (metaPos != std::string_view::npos) {
    const size_t tagEnd = html.find('>', metaPos);
    const std::string_view slice = tagEnd != std::string_view::npos
      ? html.substr(metaPos, tagEnd - metaPos)
      : html.substr(metaPos, std::min<size_t>(160, html.size() - metaPos));
    const size_t contentPos = slice.find("content=");
    if (contentPos != std::string_view::npos && contentPos + 9 < slice.size()) {
      const char quote = slice[contentPos + 8];
      if (quote == '"' || quote == '\'') {
        const size_t start = contentPos + 9;
        const size_t end = slice.find(quote, start);
        if (end != std::string_view::npos && end > start) {
          return utf8ToWideSimple(slice.substr(start, end - start));
        }
      }
    }
  }

  size_t pos = html.find("app.js?v=");
  if (pos != std::string_view::npos) {
    pos += 9;
  } else {
    pos = html.find("?v=");
    if (pos != std::string_view::npos) pos += 3;
  }
  if (pos != std::string_view::npos && pos < html.size()) {
    size_t end = pos;
    while (end < html.size() && isVerChar(html[end])) ++end;
    if (end > pos) return utf8ToWideSimple(html.substr(pos, end - pos));
  }
  return {};
}

enum class WorkshopStatus {
  Ok,
  InvalidExecutablePath,
  MissingIndex,
  MissingAsset,
  ReadFailed,
  VersionMismatch
};

struct WorkshopCheckResult {
  WorkshopStatus status = WorkshopStatus::MissingIndex;
  std::wstring exePath;
  std::wstring workshopDir;
  std::wstring indexPath;
  std::wstring missingFile;
  std::wstring expectedVersion;
  std::wstring detectedVersion;
};

namespace detail {
inline std::wstring parentDirOf(const std::wstring& path) {
  size_t end = path.size();
  while (end > 0 && (path[end - 1] == L'\\' || path[end - 1] == L'/')) --end;
  const size_t sep = path.find_last_of(L"\\/", end > 0 ? end - 1 : 0);
  if (sep == std::wstring::npos || end == 0) return {};
  if (sep == 0) return path.substr(0, 1);
  return path.substr(0, sep);
}

inline std::wstring joinPath(const std::wstring& dir, const wchar_t* name) {
  if (dir.empty()) return name ? std::wstring(name) : std::wstring{};
  const wchar_t sep = (dir.find(L'\\') != std::wstring::npos) ? L'\\' : L'/';
  std::wstring out = dir;
  if (out.back() != L'\\' && out.back() != L'/') out.push_back(sep);
  if (name) out += name;
  return out;
}

#ifdef _WIN32
inline bool isRegularFile(const std::wstring& p) {
  WIN32_FILE_ATTRIBUTE_DATA info{};
  return GetFileAttributesExW(p.c_str(),GetFileExInfoStandard,&info) &&
         !(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && (info.nFileSizeHigh||info.nFileSizeLow);
}
inline bool readFileBytes(const std::wstring& p, std::string& out) {
  HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  LARGE_INTEGER sz{};
  if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 8 * 1024 * 1024) {
    CloseHandle(h);
    return false;
  }
  out.resize(static_cast<size_t>(sz.QuadPart));
  DWORD got = 0;
  const bool ok = ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr) && got == out.size();
  CloseHandle(h);
  return ok;
}
#else
inline std::string wideToUtf8Host(const std::wstring& ws) {
  std::string s;
  for (wchar_t wc : ws) {
    uint32_t cp = static_cast<uint32_t>(wc);
    if (cp < 0x80) s.push_back(static_cast<char>(cp));
    else if (cp < 0x800) {
      s.push_back(static_cast<char>(0xC0 | (cp >> 6)));
      s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
      s.push_back(static_cast<char>(0xE0 | (cp >> 12)));
      s.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
      s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
      s.push_back(static_cast<char>(0xF0 | (cp >> 18)));
      s.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
      s.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
      s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
  }
  return s;
}
inline bool isRegularFile(const std::wstring& p) {
  struct stat st{};
  const std::string u = wideToUtf8Host(p);
  return ::stat(u.c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_size>0;
}
inline bool readFileBytes(const std::wstring& p, std::string& out) {
  const std::string u = wideToUtf8Host(p);
  FILE* f = std::fopen(u.c_str(), "rb");
  if (!f) return false;
  std::fseek(f, 0, SEEK_END);
  const long sz = std::ftell(f);
  if (sz <= 0 || sz > 8 * 1024 * 1024) { std::fclose(f); return false; }
  std::fseek(f, 0, SEEK_SET);
  out.resize(static_cast<size_t>(sz));
  const bool ok = std::fread(out.data(), 1, out.size(), f) == out.size();
  std::fclose(f);
  return ok;
}
#endif
} // namespace detail

inline WorkshopCheckResult inspectLocalWorkshop(const std::wstring& exePath,
                        const wchar_t* expectedVersion = kOfflineWorkshopVersion, bool dog = false) {
  WorkshopCheckResult res;
  res.exePath = exePath;
  res.expectedVersion = expectedVersion ? expectedVersion : L"";
  if (exePath.empty()) {
    res.status = WorkshopStatus::InvalidExecutablePath;
    return res;
  }

  const std::wstring exeDir = detail::parentDirOf(exePath);
  if (exeDir.empty()) {
    res.status = WorkshopStatus::InvalidExecutablePath;
    return res;
  }
  const std::wstring wsDir = detail::joinPath(exeDir, L"SkinWorkshop");
  const auto entry=dog?L"dogs.html":L"index.html";
  const std::wstring idxPath = detail::joinPath(wsDir, entry);
  res.workshopDir = wsDir;
  res.indexPath = idxPath;

  if (!detail::isRegularFile(idxPath)) {
    res.status = WorkshopStatus::MissingIndex;
    res.missingFile = entry;
    return res;
  }

  static constexpr const wchar_t* kRequiredAssets[] = {
    L"styles.css", L"plants.js", L"desk-accessories.js", L"windows-desk.js", L"desk-holiday.js",
    L"assets/desk-ink.js",
    L"spec.js",
    L"templates.js",
    L"portrait-series.js", L"kitten-presets.js",
    L"renderer.js",
    L"decorations.js",
    L"pixel-layers.js",
    L"exploded-studio.js",
    L"photo-analyzer.js",
    L"photo-align.js", L"photo-body.js", L"photo-multiview.js", L"photo-views.js",
    L"photo-fit.js", L"photo-head.js", L"assets/photo-head-kernel.js",
    L"assets/cat-face-cascade.js", L"assets/favicon.svg",
    L"app.js",
    L"i18n.js",
    L"LICENSE", nullptr
  };
  static constexpr const wchar_t* dogAssets[] = {
    L"dogs.css", L"dog-io.js", L"dog-models.js", L"dogs.js",
    L"../DogArt/packs.js", L"../DogArt/keyboards.js", nullptr
  };
  for (auto file = dog?dogAssets:kRequiredAssets; *file; ++file) {
    const auto rel=*file;
    if (!detail::isRegularFile(detail::joinPath(wsDir, rel))) {
      res.status = WorkshopStatus::MissingAsset;
      res.missingFile = rel;
      return res;
    }
  }

  std::string html;
  if (!detail::readFileBytes(idxPath, html) || html.empty()) {
    res.status = WorkshopStatus::ReadFailed;
    return res;
  }

  res.detectedVersion = extractWorkshopVersion(html);
  if (!res.expectedVersion.empty() && res.detectedVersion != res.expectedVersion) {
    res.status = WorkshopStatus::VersionMismatch;
    return res;
  }

  res.status = WorkshopStatus::Ok;
  return res;
}

inline std::wstring formatWorkshopErrorMessage(const WorkshopCheckResult& res, bool english) {
  const std::wstring exeLine = (english ? L"Current Cat.exe:\n" : L"当前运行的 Cat.exe：\n") +
    (res.exePath.empty() ? (english ? L"(unknown)" : L"（未知）") : res.exePath);
  const std::wstring pathLine = (english ? L"\n\nExpected workshop path:\n" : L"\n\n本目录工坊路径：\n") +
    (res.indexPath.empty() ? (english ? L"(unknown)" : L"（未知）") : res.indexPath);

  std::wstring detail;
  if (res.status == WorkshopStatus::MissingIndex || res.status == WorkshopStatus::MissingAsset) {
    auto name=res.missingFile;
    const bool parent=name.rfind(L"../",0)==0;
    if(parent)name.erase(0,3);else name=L"SkinWorkshop\\"+name;
    std::replace(name.begin(),name.end(),L'/',L'\\');
    detail = (english?L"Missing or empty workshop file: ":L"工坊文件缺失或为空：")+name;
  } else if (res.status == WorkshopStatus::VersionMismatch) {
    const std::wstring found = res.detectedVersion.empty()
      ? (english ? L"(unrecognized)" : L"（未识别）")
      : res.detectedVersion;
    detail = english
      ? (L"Workshop version mismatch: found " + found + L", expected " + res.expectedVersion + L".")
      : (L"工坊版本不匹配：当前目录为 " + found + L"，本程序需要 " + res.expectedVersion + L"。");
  } else {
    detail = english
      ? L"Could not read the workshop page next to Cat.exe."
      : L"无法读取 Cat.exe 旁边的工坊页面。";
  }

  const std::wstring hint = english
    ? L"\n\nPlease extract the complete latest release ZIP into a fresh folder and run run.bat. Do not copy Cat.exe alone or mix an older SkinWorkshop folder. Your older folder will remain untouched until you delete it."
    : L"\n\n请将最新版完整压缩包重新解压到单独文件夹后再双击 run.bat，不要只复制 Cat.exe 或混用旧文件夹里的 SkinWorkshop。旧文件夹不会被自动删除，可由你自行清理。";
  return detail + L"\n\n" + exeLine + pathLine + hint;
}

inline std::wstring formatSwitchToNewPrompt(const std::wstring& runningExePath, bool english) {
  const std::wstring oldLine = runningExePath.empty()
    ? (english ? L"" : L"")
    : (english ? (L"\nCurrent running Cat:\n" + runningExePath + L"\n")
         : (L"\n当前运行中的旧版：\n" + runningExePath + L"\n"));
  if (english) {
    return std::wstring(L"An older version of Cat is already running.\n")
      + oldLine
      + L"\nSwitch to the new version (" + kCxmtReleaseLabel + L")?\n\n"
      + L"Cat will exit the older process cleanly and launch this new version. Your settings, imported skins, and older folder will be kept.";
  }
  return std::wstring(L"检测到旧版 Cat 正在运行。")
    + oldLine
    + L"\n是否立即切换到新版（" + kCxmtReleaseLabel + L"）？\n\n"
    + L"点击「是」将正常退出旧进程并启动新版；你的设置、已导入皮肤与旧文件夹都会保留。";
}

#ifdef _WIN32
inline std::wstring queryWindowExePath(HWND hwnd) {
  if (!hwnd || !IsWindow(hwnd)) return {};
  DWORD pid = 0;
  GetWindowThreadProcessId(hwnd, &pid);
  if (!pid) return {};
  HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (!proc) return {};
  wchar_t buf[32768]{};
  DWORD len = ARRAYSIZE(buf);
  const bool ok = QueryFullProcessImageNameW(proc, 0, buf, &len) != FALSE && len > 0 && len < ARRAYSIZE(buf);
  CloseHandle(proc);
  return ok ? std::wstring(buf, len) : std::wstring{};
}
#endif

} // namespace windows_release
