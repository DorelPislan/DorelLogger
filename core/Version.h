#ifndef _DOREL_LOGGER_VERSION_H_
#define _DOREL_LOGGER_VERSION_H_

// DorelLogger follows Semantic Versioning (https://semver.org).
// Update these numbers together with CHANGELOG.md and the matching git tag (vMAJOR.MINOR.PATCH).

#define DOREL_LOGGER_VERSION_MAJOR 2
#define DOREL_LOGGER_VERSION_MINOR 0
#define DOREL_LOGGER_VERSION_PATCH 0

// Single integer for compile-time checks, e.g. #if DOREL_LOGGER_VERSION >= 20100  (2.1.0)
#define DOREL_LOGGER_VERSION                                                                       \
  (DOREL_LOGGER_VERSION_MAJOR * 10000 + DOREL_LOGGER_VERSION_MINOR * 100 + DOREL_LOGGER_VERSION_PATCH)

#define DL_VERSION_STR_IMPL(x) #x
#define DL_VERSION_STR(x)      DL_VERSION_STR_IMPL(x)
#define DL_VERSION_WSTR_IMPL(x) L##x
#define DL_VERSION_WSTR(x)      DL_VERSION_WSTR_IMPL(x)

// "2.0.0" and L"2.0.0"
#define DOREL_LOGGER_VERSION_STRING                                                                \
  DL_VERSION_STR(DOREL_LOGGER_VERSION_MAJOR)                                                       \
  "." DL_VERSION_STR(DOREL_LOGGER_VERSION_MINOR) "." DL_VERSION_STR(DOREL_LOGGER_VERSION_PATCH)
#define DOREL_LOGGER_VERSION_WSTRING DL_VERSION_WSTR(DOREL_LOGGER_VERSION_STRING)

#endif  // _DOREL_LOGGER_VERSION_H_
