#pragma once

#ifndef _DOREL_LOGGER_LOGGER_PROVIDER_H_
#define _DOREL_LOGGER_LOGGER_PROVIDER_H_

#include "../logger/Logger.h"

// LoggerProvider is opt-in: define DL_USE_DEFAULT_LOGGER_PROVIDER before including this header
//   (or defaultUsage.h) to get a global Logger instance and a default GET_LOGGER() macro.
//   It is header-only, so the choice is made entirely by the consuming code; no build settings
//   of the library need to change.
#ifdef DL_USE_DEFAULT_LOGGER_PROVIDER

#ifndef GET_LOGGER
#define GET_LOGGER() DorelLogger::LoggerProvider::GetLogger()
#endif

namespace DorelLogger
{

/**
 * Class storing and providing a global instance of Logger
 */
class LoggerProvider
{
public:
  static Logger & GetLogger() { return sLogger; }

private:
  // C++17 inline variable: a single instance shared by every translation unit that includes this.
  inline static Logger sLogger;
};
};  // namespace DorelLogger

#endif  // DL_USE_DEFAULT_LOGGER_PROVIDER

#endif  //_DOREL_LOGGER_LOGGER_PROVIDER_H_
