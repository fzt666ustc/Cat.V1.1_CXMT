#pragma once

namespace kuro_i18n {

enum : int { LANG_ZH = 0, LANG_EN = 1, LANG_RU = 2, LANG_COUNT = 3 };

inline int clampLanguage(int lang) { return (lang >= 0 && lang < LANG_COUNT) ? lang : LANG_ZH; }

inline int& currentLanguage() {
  static thread_local int lang = LANG_ZH;
  return lang;
}

template <typename CharT>
inline const CharT* pick(int lang, const CharT* zh, const CharT* en, const CharT* ru) {
  switch (clampLanguage(lang)) {
    case LANG_EN: return en;
    case LANG_RU: return ru;
    default: return zh;
  }
}

template <typename CharT>
inline const CharT* tr(const CharT* zh, const CharT* en, const CharT* ru) {
  return pick(currentLanguage(), zh, en, ru);
}

} // namespace kuro_i18n
