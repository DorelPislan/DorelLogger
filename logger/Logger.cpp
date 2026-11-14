#include "Logger.h"
//
#include <mutex>
//
#include "../format/Format.h"
#include "../format/FormatResolver.h"
#include "../platform/Os.h"

namespace DorelLogger
{

Logger::Logger()
  : mMinLogLevel(MessageType::Info)
{
}

Logger::~Logger()
{
  const std::lock_guard<MutexType> lock(mSyncer);

  LogMsgWithCustomFormat(mSessionEpilog);

  DumpStatistics();

  // Code that runs after this object is gone (static destructors, threads still running at
  //   exit) may still reach it through GET_LOGGER(). Make it a no-op as far as possible:
  //   ShouldLog() becomes false and there are no sinks left to write to.
  mMinLogLevel.store(MessageType::NoLogging, std::memory_order_relaxed);
  mSinks.clear();
}

bool Logger::AddSink(std::unique_ptr<ISink> aSink)
{
  if (!aSink)
    return false;

  const std::lock_guard<MutexType> lock(mSyncer);

  mSinks.push_back(std::move(aSink));
  return true;
}

bool Logger::RemoveSink(const std::wstring & aName)
{
  const std::lock_guard<MutexType> lock(mSyncer);

  for (auto it = mSinks.begin(); it != mSinks.end(); ++it)
  {
    if ((*it)->GetName() == aName)
    {
      mSinks.erase(it);
      return true;
    }
  }
  return false;
}

void Logger::SetProcessName(std::wstring aName)
{
  const std::lock_guard<MutexType> lock(mSyncer);

  mGlobalVars.SetProcessName(std::move(aName));
}

void Logger::SetCurrentThreadName(std::wstring aName)
{
  const std::lock_guard<MutexType> lock(mSyncer);

  mGlobalVars.SetCurrentThreadName(std::move(aName));
}

void Logger::ClearCurrentThreadData()
{
  const std::lock_guard<MutexType> lock(mSyncer);

  mGlobalVars.ClearCurrentThreadData();
}

void Logger::SetCustomVarValue(std::wstring aValue)
{
  const std::lock_guard<MutexType> lock(mSyncer);

  mGlobalVars.SetCustomVarValue(std::move(aValue));
}

void Logger::SetMinLogLevel(MessageType aMinLogLevel)
{
  mMinLogLevel.store(aMinLogLevel, std::memory_order_relaxed);
}

bool Logger::ShouldLog(MessageType aMsgType) const
{
  return aMsgType >= mMinLogLevel.load(std::memory_order_relaxed);
}

void Logger::SetSessionProlog(std::wstring aFormattedMessage)
{
  const std::lock_guard<MutexType> lock(mSyncer);

  mSessionProlog = std::move(aFormattedMessage);
}

void Logger::SetSessionEpilog(std::wstring aFormattedMessage)
{
  const std::lock_guard<MutexType> lock(mSyncer);

  mSessionEpilog = std::move(aFormattedMessage);
}

void Logger::LogMessage(MessageType       aMessageType,
                        const char *      aSourceFile,
                        const char *      aSourceFunction,
                        size_t            aSourceLine,
                        std::wstring_view aMessage)
{
  // this test is useful if the MACROS are not used and the user calls directly this method
  if (!ShouldLog(aMessageType))
    return;

  try
  {
    const std::lock_guard<MutexType> lock(mSyncer);

    ++mMsgsCount;

    // decided under the lock, so no other message can reach the sinks before the prolog
    if (!mPrologDone)
    {
      mPrologDone = true;
      LogMsgWithCustomFormat(mSessionProlog);
    }

    FormatResolver resolver(mGlobalVars, aMessageType, aSourceFile, aSourceFunction, aSourceLine,
                            aMessage);

    for (auto & sink : mSinks)
    {
      SafeSinkLog(*sink, resolver);
    }
  }
  catch (...)
  {
    // logging must never throw into the caller (e.g. std::system_error from the mutex)
  }
}

void Logger::LogTrace(const char *      aSourceFile,
                      const char *      aSourceFunction,
                      size_t            aSourceLine,
                      std::wstring_view aMessage)
{
  LogMessage(MessageType::Trace, aSourceFile, aSourceFunction, aSourceLine, aMessage);
}

void Logger::LogInfo(const char *      aSourceFile,
                     const char *      aSourceFunction,
                     size_t            aSourceLine,
                     std::wstring_view aMessage)
{
  LogMessage(MessageType::Info, aSourceFile, aSourceFunction, aSourceLine, aMessage);
}

void Logger::LogWarning(const char *      aSourceFile,
                        const char *      aSourceFunction,
                        size_t            aSourceLine,
                        std::wstring_view aMessage)
{
  LogMessage(MessageType::Warning, aSourceFile, aSourceFunction, aSourceLine, aMessage);
}

void Logger::LogError(const char *      aSourceFile,
                      const char *      aSourceFunction,
                      size_t            aSourceLine,
                      std::wstring_view aMessage)
{
  LogMessage(MessageType::Error, aSourceFile, aSourceFunction, aSourceLine, aMessage);
}

void Logger::LogMsgWithCustomFormat(std::optional<std::wstring> & aMsgFormat)
{
  if (!aMsgFormat)
    return;

  FormatResolver resolver(mGlobalVars, MessageType::All, nullptr, nullptr, 0, {});
  // prolog/epilog are not filtered by the sinks' min log level
  resolver.SetSystemMessage(true);

  Format customFormat;
  customFormat.Set(*aMsgFormat);

  resolver.SetFormat(&customFormat);

  for (auto & sink : mSinks)
  {
    SafeSinkLog(*sink, resolver);
  }
  aMsgFormat.reset();
}

void Logger::DumpStatistics()
{
  Format customFormat;
  customFormat.Set(L"{Msg}");

  FormatResolver resolver(mGlobalVars, MessageType::Info, nullptr, nullptr, 0, {});

  // statistics are not filtered by the sinks' min log level
  resolver.SetSystemMessage(true);
  resolver.SetFormat(&customFormat);

  for (auto & sink : mSinks)
  {
    try
    {
      sink->DumpStatistics(resolver);
    }
    catch (...)
    {
    }
  }
}

/*static*/ void Logger::SafeSinkLog(ISink & aSink, FormatResolver & aResolver) noexcept
{
  try
  {
    aSink.LogMessage(aResolver);
  }
  catch (...)
  {
    // a failing sink must not prevent the others from logging, nor throw into the caller
  }
}

/*static*/ std::wstring Logger::FormattingFailedMessage(const char * aReason) noexcept
{
  try
  {
    std::wstring msg = L"[DorelLogger: message formatting failed";
    if (aReason && *aReason)
    {
      msg += L": ";

      // what() strings are expected to be ASCII; widen them byte by byte
      for (const char * p = aReason; *p; ++p)
        msg += static_cast<wchar_t>(static_cast<unsigned char>(*p));
    }
    msg += L"]";
    return msg;
  }
  catch (...)
  {
    return {};
  }
}

}  // namespace DorelLogger
