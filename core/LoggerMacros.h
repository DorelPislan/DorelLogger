#ifndef _DOREL_LOGGER_LOGGER_MACROS_H_
#define _DOREL_LOGGER_LOGGER_MACROS_H_

#include "../logger/MessageBuilder.h"
#include "../platform/ErrorCode.h"
#include "../platform/Os.h"

#ifndef DL_ESTIMATED_MESSAGE_LENGTH
#define DL_ESTIMATED_MESSAGE_LENGTH 200
#endif

#ifdef DL_DONTLOG_SRC_POS
#define DL_SRC_POS nullptr, nullptr, 0
#else
#define DL_SRC_POS __FILE__, __FUNCTION__, __LINE__
#endif

#define LOG_TRACE_FMT(aFormat, ...)                                  \
  {                                                                  \
    auto & dorelLoggerRef_ = GET_LOGGER();                           \
    if (dorelLoggerRef_.ShouldLog(DorelLogger::MessageType::Trace))  \
    {                                                                \
      dorelLoggerRef_.LogTraceFmt(DL_SRC_POS, aFormat, __VA_ARGS__); \
    }                                                                \
  }

#define LOG_TRACE(msg)                                                                             \
  {                                                                                                \
    auto & dorelLoggerRef_ = GET_LOGGER();                                                         \
    if (dorelLoggerRef_.ShouldLog(DorelLogger::MessageType::Trace))                                \
    {                                                                                              \
      dorelLoggerRef_.LogTrace(DL_SRC_POS,                                                         \
                               (DorelLogger::MessageBuilder(DL_ESTIMATED_MESSAGE_LENGTH) << msg)); \
    }                                                                                              \
  }

#define LOG_INFO_FMT(aFormat, ...)                                  \
  {                                                                 \
    auto & dorelLoggerRef_ = GET_LOGGER();                          \
    if (dorelLoggerRef_.ShouldLog(DorelLogger::MessageType::Info))  \
    {                                                               \
      dorelLoggerRef_.LogInfoFmt(DL_SRC_POS, aFormat, __VA_ARGS__); \
    }                                                               \
  }

#define LOG_INFO(msg)                                                                             \
  {                                                                                               \
    auto & dorelLoggerRef_ = GET_LOGGER();                                                        \
    if (dorelLoggerRef_.ShouldLog(DorelLogger::MessageType::Info))                                \
    {                                                                                             \
      dorelLoggerRef_.LogInfo(DL_SRC_POS,                                                         \
                              (DorelLogger::MessageBuilder(DL_ESTIMATED_MESSAGE_LENGTH) << msg)); \
    }                                                                                             \
  }

#define LOG_WARNING_FMT(aFormat, ...)                                  \
  {                                                                    \
    auto & dorelLoggerRef_ = GET_LOGGER();                             \
    if (dorelLoggerRef_.ShouldLog(DorelLogger::MessageType::Warning))  \
    {                                                                  \
      dorelLoggerRef_.LogWarningFmt(DL_SRC_POS, aFormat, __VA_ARGS__); \
    }                                                                  \
  }

#define LOG_WARNING(msg)                                                                \
  {                                                                                     \
    auto & dorelLoggerRef_ = GET_LOGGER();                                              \
    if (dorelLoggerRef_.ShouldLog(DorelLogger::MessageType::Warning))                   \
    {                                                                                   \
      dorelLoggerRef_.LogWarning(                                                       \
        DL_SRC_POS, (DorelLogger::MessageBuilder(DL_ESTIMATED_MESSAGE_LENGTH) << msg)); \
    }                                                                                   \
  }

#define LOG_ERROR_FMT(aFormat, ...)                                     \
  {                                                                     \
    DorelLogger::ErrorCode lastError = DorelLogger::Os::GetLastError(); \
    lastError;                                                          \
    auto & dorelLoggerRef_ = GET_LOGGER();                              \
    if (dorelLoggerRef_.ShouldLog(DorelLogger::MessageType::Error))     \
    {                                                                   \
      dorelLoggerRef_.LogErrorFmt(DL_SRC_POS, aFormat, __VA_ARGS__);    \
    }                                                                   \
  }

#define LOG_ERROR(msg)                                                                             \
  {                                                                                                \
    DorelLogger::ErrorCode lastError = DorelLogger::Os::GetLastError();                            \
    lastError;                                                                                     \
    auto & dorelLoggerRef_ = GET_LOGGER();                                                         \
    if (dorelLoggerRef_.ShouldLog(DorelLogger::MessageType::Error))                                \
    {                                                                                              \
      dorelLoggerRef_.LogError(DL_SRC_POS,                                                         \
                               (DorelLogger::MessageBuilder(DL_ESTIMATED_MESSAGE_LENGTH) << msg)); \
    }                                                                                              \
  }

#endif  //_DOREL_LOGGER_LOGGER_MACROS_H_
