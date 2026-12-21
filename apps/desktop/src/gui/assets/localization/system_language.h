/*
 * @Author: DI JUNKUN
 * @Date: 2026-10-27
 * Copyright (c) 2026 by DI JUNKUN, All Rights Reserved.
 */

#ifndef _SYSTEM_LANGUAGE_H_
#define _SYSTEM_LANGUAGE_H_

#include <string>
#include <vector>

namespace steerdesk {
namespace localization {

inline constexpr int kSystemLanguage = 1;
inline constexpr int kEnglishLanguage = 0;

inline int MatchLanguage(std::string) { return 0; }

inline int MatchPreferredLanguages(const std::vector<std::string>&) {
  return 0;
}

inline int DetectSystemLanguage() { return 0; }

inline int SystemLanguage() { return 0; }

}  // namespace localization
}  // namespace steerdesk

#endif
