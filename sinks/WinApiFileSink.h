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
#include <string>
//
#include "DelayedFileOpenSupport.h"
#include "SinkBase.h"

namespace DorelLogger
{

class FormatResolver;

/**
 * Sink writing to a file through the Win32 file API.
 *
 * Not thread-safe: calls must be serialized by the caller. Logger does this, since it calls its
 *   sinks while holding its own lock. Members changed on every message (the file handle opened at
 *   first use, the statistics, the UTF-8 conversion buffer) rely on that.
 */
class WinApiFileSink : public SinkBase
{
public:
  using FileOpener = std::function<HANDLE()>;

  // Encoding of the text written to the file.
  // The BOM (if any) is written only when the opened file is empty. When appending to an existing
  //   file, use the encoding that file already has: it is not detected.
  enum class FileEncoding
  {
    Utf16Le,  // UTF-16 little endian with BOM (default)
    Utf8,     // UTF-8 without BOM
    Utf8Bom,  // UTF-8 with BOM
  };

  // class - ctor
  WinApiFileSink();

  // class c-tor
  WinApiFileSink(const std::filesystem::path & aFilePath,
                 bool                          aAllowWriteSharing,
                 std::wstring                  aFormat,
                 bool                          aCollectStatistics,
                 FileEncoding                  aEncoding = FileEncoding::Utf16Le);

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

  // Must be called before the file is opened (a delayed open counts as not opened yet).
  // Returns false, and changes nothing, if the file is already open.
  bool         SetEncoding(FileEncoding aEncoding);
  FileEncoding GetEncoding() const;

private:
  HANDLE mLogFile = INVALID_HANDLE_VALUE;

  FileEncoding mEncoding = FileEncoding::Utf16Le;

  // reused between messages to avoid an allocation per message when writing UTF-8
  // It never shrinks: its capacity stays at the size of the longest message written so far
  //   (in UTF-8 bytes) until the sink is destroyed. Only used for UTF-8 encodings.
  std::string mUtf8Buffer;

  DelayedFileOpenSupport mDelayedFileOpenSupport;

  int LogMessage(FormatResolver & aResolver) override;

  void PrepareOpenedFile();
  void AddBOM();
};
};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_WIN_API_FILE_SINK_H_
