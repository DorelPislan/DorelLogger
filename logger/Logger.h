#ifndef _DOREL_LOGGER_LOGGER_H_
#define _DOREL_LOGGER_LOGGER_H_

#include <atomic>
#include <cstdint>
#include <exception>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
//
#include "../sinks/ISink.h"
#include "../utils/Types.h"
#include "GlobalVariables.h"

namespace DorelLogger
{

/**
 * General purpose Logger class
 *
 * Thread safety: all public methods can be called concurrently from any thread.
 * Logging calls never throw: errors raised by formatting or by a sink are swallowed
 *   (a placeholder text replaces a message that could not be formatted).
 */
class Logger
{
public:
  // Class constructor
  Logger();

  // class d-tor
  // Writes the session epilog and the statistics, then disables logging and releases the sinks.
  ~Logger();

  Logger(const Logger &)             = delete;
  Logger & operator=(const Logger &) = delete;

  // Adds a sink. Returns false if aSink is null.
  // Several sinks may share a name (names are per sink type, e.g. two StdFileSink objects);
  //   RemoveSink() and WithSink() act on the first sink added with that name.
  bool AddSink(std::unique_ptr<ISink> aSink);
  bool RemoveSink(const std::wstring & aName);

  // Calls aFn(ISink &) for the first sink named aName while holding the logger's lock, so the sink
  //   can neither be removed nor used for logging by another thread during the call.
  // Returns false if there is no such sink.
  // Do not log through this logger from inside aFn (it would deadlock).
  template <typename Fn>
  bool WithSink(const std::wstring & aName, Fn && aFn)
  {
    const std::lock_guard<MutexType> lock(mSyncer);

    for (const auto & sink : mSinks)
    {
      if (sink->GetName() == aName)
      {
        std::forward<Fn>(aFn)(*sink);
        return true;
      }
    }
    return false;
  }

  void SetProcessName(std::wstring aName);
  void SetCurrentThreadName(std::wstring aName);
  void SetCustomVarValue(std::wstring aValue);

  // Releases the per-thread data (thread name/id) kept for the calling thread.
  // Optional: the data is released automatically when the thread exits.
  void ClearCurrentThreadData();

  void SetMinLogLevel(MessageType aMinLogLevel);
  bool ShouldLog(MessageType aMsgType) const;

  void SetSessionProlog(std::wstring aFormattedMessage);
  void SetSessionEpilog(std::wstring aFormattedMessage);

  // The format string is checked at compile time against the arguments.
  template <typename... Args>
  void LogMessageFmt(MessageType                  aMessageType,
                     const char *                 aSourceFile,
                     const char *                 aSourceFunction,
                     size_t                       aSourceLine,
                     std::wformat_string<Args...> aMessageFormat,
                     Args &&... aArgs)
  {
    if (!ShouldLog(aMessageType))
      return;

    std::wstring message;
    try
    {
      message = std::format(aMessageFormat, std::forward<Args>(aArgs)...);
    }
    catch (const std::exception & e)
    {
      message = FormattingFailedMessage(e.what());
    }
    catch (...)
    {
      message = FormattingFailedMessage(nullptr);
    }

    LogMessage(aMessageType, aSourceFile, aSourceFunction, aSourceLine, message);
  }

  template <typename... Args>
  void LogTraceFmt(const char *                 aSourceFile,
                   const char *                 aSourceFunction,
                   size_t                       aSourceLine,
                   std::wformat_string<Args...> aMessageFormat,
                   Args &&... aArgs)
  {
    LogMessageFmt<Args...>(MessageType::Trace, aSourceFile, aSourceFunction, aSourceLine,
                           aMessageFormat, std::forward<Args>(aArgs)...);
  }

  template <typename... Args>
  void LogInfoFmt(const char *                 aSourceFile,
                  const char *                 aSourceFunction,
                  size_t                       aSourceLine,
                  std::wformat_string<Args...> aMessageFormat,
                  Args &&... aArgs)
  {
    LogMessageFmt<Args...>(MessageType::Info, aSourceFile, aSourceFunction, aSourceLine,
                           aMessageFormat, std::forward<Args>(aArgs)...);
  }

  template <typename... Args>
  void LogWarningFmt(const char *                 aSourceFile,
                     const char *                 aSourceFunction,
                     size_t                       aSourceLine,
                     std::wformat_string<Args...> aMessageFormat,
                     Args &&... aArgs)
  {
    LogMessageFmt<Args...>(MessageType::Warning, aSourceFile, aSourceFunction, aSourceLine,
                           aMessageFormat, std::forward<Args>(aArgs)...);
  }

  template <typename... Args>
  void LogErrorFmt(const char *                 aSourceFile,
                   const char *                 aSourceFunction,
                   size_t                       aSourceLine,
                   std::wformat_string<Args...> aMessageFormat,
                   Args &&... aArgs)
  {
    LogMessageFmt<Args...>(MessageType::Error, aSourceFile, aSourceFunction, aSourceLine,
                           aMessageFormat, std::forward<Args>(aArgs)...);
  }

  void LogMessage(MessageType       aMessageType,
                  const char *      aSourceFile,
                  const char *      aSourceFunction,
                  size_t            aSourceLine,
                  std::wstring_view aMessage);

  void LogTrace(const char *      aSourceFile,
                const char *      aSourceFunction,
                size_t            aSourceLine,
                std::wstring_view aMessage);

  void LogInfo(const char *      aSourceFile,
               const char *      aSourceFunction,
               size_t            aSourceLine,
               std::wstring_view aMessage);

  void LogWarning(const char *      aSourceFile,
                  const char *      aSourceFunction,
                  size_t            aSourceLine,
                  std::wstring_view aMessage);

  void LogError(const char *      aSourceFile,
                const char *      aSourceFunction,
                size_t            aSourceLine,
                std::wstring_view aMessage);

private:
  // object that synchronizes access to code that changes members of this class
  MutexType mSyncer;

  std::vector<std::unique_ptr<ISink>> mSinks;

  // read on every logging call without taking the lock
  std::atomic<MessageType> mMinLogLevel;

  GlobalVariables mGlobalVars;

  std::optional<std::wstring> mSessionProlog;
  std::optional<std::wstring> mSessionEpilog;

  // set (under mSyncer) when the first message is logged, right after the prolog
  bool mPrologDone{ false };

  // total number of messages logged so far
  std::atomic<uint64_t> mMsgsCount = 0;

  // Sends a prolog/epilog to all sinks, then clears it. Must be called with mSyncer held.
  void LogMsgWithCustomFormat(std::optional<std::wstring> & aMsgFormat);

  // Must be called with mSyncer held.
  void DumpStatistics();

  // Calls aSink.LogMessage, swallowing any exception so one failing sink does not stop the others
  static void SafeSinkLog(ISink & aSink, FormatResolver & aResolver) noexcept;

  // Returns the placeholder text logged instead of a message that could not be formatted
  //   (empty if even that cannot be built)
  static std::wstring FormattingFailedMessage(const char * aReason) noexcept;
};

}  // namespace DorelLogger
#endif  //_DOREL_LOGGER_LOGGER_H_
