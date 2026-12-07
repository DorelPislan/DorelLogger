#pragma once

#ifndef _DOREL_LOGGER_WIN_API_FILE_SINK_H_
#define _DOREL_LOGGER_WIN_API_FILE_SINK_H_

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif  // !WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif  // !NOMINMAX

#include <Windows.h>
#include <filesystem>
#include <functional>
//
#include "DelayedFileOpenSupport.h"
#include "SinkBase.h"

namespace DorelLogger
{

class FormatResolver;

class WinApiFileSink : public SinkBase
{
public:
  using FileOpener = std::function<HANDLE()>;

  // class - ctor
  WinApiFileSink();

  // class c-tor
  WinApiFileSink(const std::filesystem::path & aFilePath,
                 bool                          aAllowWriteSharing,
                 std::wstring                  aFormat,
                 bool                          aCollectStatistics);

  // class - dtor
  ~WinApiFileSink();

  static const wchar_t * const kName;

  bool OpenFile(const std::filesystem::path & aFilePath, bool aAllowWriteSharing, bool aTruncate);
  bool OpenFileAtFirstUse(const std::filesystem::path & aFilePath,
                          bool                          aAllowWriteSharing,
                          bool                          aTruncate);

  // the opener is called at first use; it returns the opened handle or
  // INVALID_HANDLE_VALUE on failure; the sink owns and closes the handle.
  // When write sharing is allowed, open with FILE_APPEND_DATA instead of GENERIC_WRITE
  // so writes from different handles do not overwrite each other.
  bool SetCustomOpener(FileOpener aCustomOpener);

private:
  HANDLE mLogFile = INVALID_HANDLE_VALUE;

  DelayedFileOpenSupport mDelayedFileOpenSupport;

  int LogMessage(FormatResolver & aResolver) override;

  void PrepareOpenedFile();
  void AddBOM();
};
};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_WIN_API_FILE_SINK_H_
