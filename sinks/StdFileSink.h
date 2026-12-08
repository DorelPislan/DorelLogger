#pragma once

#ifndef _DOREL_LOGGER_STD_FILE_SINK_H_
#define _DOREL_LOGGER_STD_FILE_SINK_H_

#include <filesystem>
#include <fstream>
#include <functional>
//
#include "DelayedFileOpenSupport.h"
#include "SinkBase.h"

namespace DorelLogger
{

class FormatResolver;

class StdFileSink : public SinkBase
{
public:
  using FileOpener = std::function<std::wofstream()>;

  // class - ctor
  StdFileSink();

  // class - dtor
  ~StdFileSink();

  static const wchar_t * const kName;

  bool OpenFile(std::filesystem::path aFilePath, bool aTruncate);
  bool OpenFileAtFirstUse(std::filesystem::path aFilePath, bool aTruncate);

  // the opener is called at first use; it returns the opened stream,
  // or a stream that is not open on failure; the sink owns the stream.
  bool SetCustomOpener(FileOpener aCustomOpener);

private:
  std::wofstream mLogStream;

  DelayedFileOpenSupport mDelayedFileOpenSupport;

  int LogMessage(FormatResolver & aResolver) override;
};
};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_STD_FILE_SINK_H_
