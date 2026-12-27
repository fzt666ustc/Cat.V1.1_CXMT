#pragma once

#include <windows.h>
#include <string>
#include <string_view>

namespace cimi {

inline std::wstring_view trimMessage(std::wstring_view value) {
  constexpr std::wstring_view spaces = L" \t\r\n\v\f\u0085\u00a0\u1680\u2000\u2001\u2002\u2003\u2004\u2005\u2006\u2007\u2008\u2009\u200a\u2028\u2029\u202f\u205f\u3000";
  const auto start = value.find_first_not_of(spaces);
  if (start == value.npos) return {};
  return value.substr(start, value.find_last_not_of(spaces) - start + 1);
}

inline bool matchesWakeName(std::wstring_view message, std::wstring_view customName,
              std::wstring_view defaultName) {
  const auto exact = trimMessage(message);
  return !exact.empty() && (exact == defaultName || exact == customName);
}

inline std::wstring decodeWakeMessage(std::wstring_view hex) {
  if (hex.empty() || hex.size() > 512 || hex.size() % 2 != 0) return {};
  const auto nibble = [](wchar_t c) {
    if (c >= L'0' && c <= L'9') return c - L'0';
    if (c >= L'a' && c <= L'f') return c - L'a' + 10;
    if (c >= L'A' && c <= L'F') return c - L'A' + 10;
    return -1;
  };
  std::string bytes;
  bytes.reserve(hex.size() / 2);
  for (size_t i = 0; i < hex.size(); i += 2) {
    const int high = nibble(hex[i]);
    const int low = nibble(hex[i + 1]);
    if (high < 0 || low < 0) return {};
    const char byte = static_cast<char>((high << 4) | low);
    if (!byte) return {};
    bytes.push_back(byte);
  }
  const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                      static_cast<int>(bytes.size()), nullptr, 0);
  if (length <= 0) return {};
  std::wstring message(length, L'\0');
  MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
            static_cast<int>(bytes.size()), message.data(), length);
  return message;
}

inline std::string quotedSkillName(std::wstring_view value) {
  const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
                     static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
  if (length <= 0) return {};
  std::string bytes(length, '\0');
  WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
            bytes.data(), length, nullptr, nullptr);
  std::string escaped;
  for (char byte : bytes) {
    if (byte == '"' || byte == '\\') escaped += '\\';
    escaped += byte;
  }
  return escaped;
}

inline std::string skillDescription(std::wstring_view name, std::wstring_view defaultName) {
  std::string result = u8"description: \"在 Windows 桌面端 CIMI 中唤醒 Cat-CXMT 桌宠。用户仅发送「二狗」";
  if (name != defaultName) result += u8"或「" + quotedSkillName(name) + u8"」";
  return result + u8"时使用。也支持用户仅发送其在桌宠互动设置中保存的当前名字。\"";
}

enum class SkillSync { unavailable, updated, failed };

inline SkillSync syncInstalledSkillName(std::wstring_view name, std::wstring_view defaultName) {
  wchar_t module[32768];
  const DWORD length = GetModuleFileNameW(nullptr, module, ARRAYSIZE(module));
  if (!length || length >= ARRAYSIZE(module)) return SkillSync::unavailable;
  const auto pathParent = [](std::wstring_view p) -> std::wstring_view {
    while (!p.empty() && (p.back() == L'\\' || p.back() == L'/')) p.remove_suffix(1);
    const size_t sep = p.find_last_of(L"\\/");
    return sep == p.npos ? std::wstring_view{} : p.substr(0, sep);
  };
  const auto pathName = [](std::wstring_view p) -> std::wstring_view {
    while (!p.empty() && (p.back() == L'\\' || p.back() == L'/')) p.remove_suffix(1);
    const size_t sep = p.find_last_of(L"\\/");
    return sep == p.npos ? p : p.substr(sep + 1);
  };
  const std::wstring_view assets = pathParent(std::wstring_view(module, length));
  if (assets.empty()) return SkillSync::unavailable;
  const std::wstring assetsName(pathName(assets));
  if (_wcsicmp(assetsName.c_str(), L"assets") != 0) return SkillSync::unavailable;
  const std::wstring_view skillRoot = pathParent(assets);
  if (skillRoot.empty()) return SkillSync::unavailable;
  const std::wstring skill = std::wstring(skillRoot) + L"\\SKILL.md";

  auto readCurrent=[&](std::string& text){
    HANDLE in=CreateFileW(skill.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(in==INVALID_HANDLE_VALUE){
      const auto e=GetLastError();
      return e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND?SkillSync::unavailable:SkillSync::failed;
    }
    LARGE_INTEGER size{};DWORD got=0;
    const bool valid=GetFileSizeEx(in,&size)&&size.QuadPart>0&&size.QuadPart<=16384;
    if(valid)text.resize(size.LowPart);
    const bool ok=valid&&ReadFile(in,text.data(),size.LowPart,&got,nullptr)&&got==size.LowPart;
    CloseHandle(in);
    return ok?SkillSync::updated:SkillSync::failed;
  };
  std::string text;
  const auto read=readCurrent(text);
  if(read!=SkillSync::updated)return read;
  const size_t headerStart = text.rfind("\xef\xbb\xbf", 0) == 0 ? 3 : 0;
  if (text.compare(headerStart, 4, "---\n") != 0 && text.compare(headerStart, 5, "---\r\n") != 0) {
    return SkillSync::failed;
  }

  bool ownSkill=false,closed=false;
  size_t descStart=0,descEnd=0;
  for(size_t start=text.find('\n',headerStart)+1;start<text.size();){
    const auto nl=text.find('\n',start);
    const auto end=nl==text.npos?text.size():nl;
    const size_t lineEnd=end>start&&text[end-1]=='\r'?end-1:end;
    const std::string_view line(text.data()+start,lineEnd-start);
    if(line=="---"){closed=true;break;}
    if(line.rfind("name:",0)==0){
      if(ownSkill||(line!="name: cat-v1-cxmt"&&line!="name: \"cat-v1-cxmt\""&&line!="name: 'cat-v1-cxmt'"))
        return SkillSync::failed;
      ownSkill=true;
    }
    if(line.rfind("description:",0)==0){
      if(descStart)return SkillSync::failed;
      descStart=start;descEnd=lineEnd;
    }
    start=end+1;
  }
  if(!closed||!ownSkill||!descStart)return SkillSync::failed;
  const auto updated=skillDescription(name,defaultName);
  const auto current=text.substr(descStart,descEnd-descStart);
  if(current==updated)return SkillSync::updated;
  // Never replace custom instructions or a partially synchronized header.
  if(current!=skillDescription(defaultName,defaultName)){
    auto pattern=skillDescription(L"_",defaultName);
    const auto slot=pattern.find('_');
    if(slot==pattern.npos||current.size()<pattern.size()||
       current.compare(0,slot,pattern,0,slot)||
       current.compare(current.size()-(pattern.size()-slot-1),std::string::npos,pattern,slot+1,std::string::npos))
      return SkillSync::failed;
  }
  const auto before=text;
  text.replace(descStart,descEnd-descStart,updated);

  std::wstring temporary;
  HANDLE out=INVALID_HANDLE_VALUE;
  for(int attempt=0;attempt<4;++attempt){
    temporary=std::wstring(skillRoot)+L"\\.cat-skill-"+std::to_wstring(GetCurrentProcessId())+
      L"-"+std::to_wstring(attempt)+L".tmp";
    out=CreateFileW(temporary.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(out!=INVALID_HANDLE_VALUE||GetLastError()!=ERROR_FILE_EXISTS)break;
  }
  if(out==INVALID_HANDLE_VALUE)return SkillSync::failed;
  const auto bytes = static_cast<DWORD>(text.size());
  DWORD written = 0;
  const bool saved = WriteFile(out, text.data(), bytes, &written, nullptr) && written == bytes;
  CloseHandle(out);
  if (saved && readCurrent(text)==SkillSync::updated && text==before &&
      ReplaceFileW(skill.c_str(), temporary.c_str(), nullptr, 0, nullptr, nullptr)) return SkillSync::updated;
  DeleteFileW(temporary.c_str());
  return SkillSync::failed;
}

} // namespace cimi
