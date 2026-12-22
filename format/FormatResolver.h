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

  // System messages (session prolog/epilog, statistics) are written by every sink regardless of
  //   its min log level, except by sinks set to MessageType::NoLogging.
  void SetSystemMessage(bool aIsSystemMessage);
  bool IsSystemMessage() const;

  const char * GetSourceFile() const;
  const char * GetSourceFunction() const;
  size_t       GetSourceLine() const;

  const std::wstring_view & GetMessageBody() const;

  // useful for logging statistic data
  void SetMessage(std::wstring_view aMessage);

  void           SetFormat(const Format * aFormat);
  const Format * GetFormat() const;

  // When aEscapeControlChars is true, control characters in the values of the variables are
  //   replaced by escape sequences (see EscapeControlChars()); the text of the format is kept as
  //   is.
  std::wstring Resolve(const Format & aFormat, bool aEscapeControlChars = false);

  // Replaces the characters that could forge or hide log lines with visible escape sequences:
  //   CR/LF -> \r \n, other C0/C1 controls and DEL -> \xHH, Unicode line/paragraph separators and
  //   bidirectional controls -> \uHHHH. Tab is kept. Backslash is not escaped.
  static void EscapeControlChars(std::wstring & aValue);

private:
  const GlobalVariables & mGlobalVars;

  mutable std::optional<DateAndTime> mCachedTime;

  // data of the logging thread; looked up once per message, shared by all sinks
  mutable const GlobalVariables::ThreadInfo * mCachedThreadInfo{ nullptr };

  const Format * mFormat{ nullptr };  // when this is set the Sink will use this instead of its own

  MessageType       mMessageType;
  bool              mIsSystemMessage{ false };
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

  const DateAndTime & GetCurrentTime() const;

  const GlobalVariables::ThreadInfo & GetThreadInfo() const;

  static std::wstring ToWideString(std::string_view aNarrowString);
};

}  // namespace DorelLogger
#endif  //_DOREL_LOGGER_FORMAT_RESOLVER_H_
