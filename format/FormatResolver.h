#ifndef _DOREL_LOGGER_FORMAT_RESOLVER_H_
#define _DOREL_LOGGER_FORMAT_RESOLVER_H_

#include <optional>
#include <string>
//
#include "../logger/GlobalVariables.h"
#include "../platform/Os.h"
#include "../sinks/ISink.h"
#include "FormatTraits.h"

namespace DorelLogger
{

class Format;

/**
 * Class responsible for combining format of a sink withe the message to log
 * into string that will be sent to sink
 */
class FormatResolver
{
public:
  // class c-tor
  FormatResolver(const GlobalVariables & aGlobalVars,
                 MessageType             aMessageType,
                 const char *            aSourceFile,
                 const char *            aSourceFunction,
                 size_t                  aSourceLine,
                 std::wstring_view       aMessage);

  MessageType GetMessageType() const;

  const char * GetSourceFile() const;
  const char * GetSourceFunction() const;
  size_t       GetSourceLine() const;

  const std::wstring_view & GetMessageBody() const;

  // useful for logging statistic data
  void SetMessage(std::wstring_view aMessage);

  void           SetFormat(const Format * aFormat);
  const Format * GetFormat() const;

  std::wstring Resolve(const Format & aFormat);

private:
  const GlobalVariables & mGlobalVars;

  mutable std::optional<DateAndTime> mCachedTime;

  // data of the logging thread; looked up once per message, shared by all sinks
  mutable const GlobalVariables::ThreadInfo * mCachedThreadInfo{ nullptr };

  const Format * mFormat{ nullptr };  // when this is set the Sink will use this instead of its own

  MessageType       mMessageType;
  const char *      mSourceFile;
  const char *      mSourceFunction;
  size_t            mSourceLine;
  std::wstring_view mMessage;

  // cached values

  std::wstring ResolveVar(FormatTraits::VariableId aVarId);

  std::pair<int, int> ComputePadding(int                         aValueLength,
                                     int                         aReqWidth,
                                     FormatTraits::AlignmentType aAlgn);

  const wchar_t * GetMessageTypeString();

  const DateAndTime & GetCurrentTime() const
  {
    if (!mCachedTime)
    {
      mCachedTime = Os::GetCurrentDateAndTime();
    }

    return *mCachedTime;
  }

  const GlobalVariables::ThreadInfo & GetThreadInfo() const
  {
    if (!mCachedThreadInfo)
    {
      mCachedThreadInfo = &mGlobalVars.GetCurrentThreadInfo();
    }

    return *mCachedThreadInfo;
  }

  static std::wstring ToWideString(std::string_view aNarrowString);
};

}  // namespace DorelLogger
#endif  //_DOREL_LOGGER_FORMAT_RESOLVER_H_
