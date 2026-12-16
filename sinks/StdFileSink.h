#pragma once

#ifndef _DOREL_LOGGER_STD_FILE_SINK_H_
#define _DOREL_LOGGER_STD_FILE_SINK_H_

#include <filesystem>
#include <fstream>
#include <functional>
#include <string_view>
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

  // Encoding of files opened by the sink (OpenFile, OpenFileAtFirstUse).
  // Not applied to a stream from a custom opener: it keeps its own locale and gets no BOM.
  // The BOM (if any) is written only when the opened file is empty. When appending to an existing
  //   file, use the encoding that file already has: it is not detected.
  enum class FileEncoding
  {
    Utf8,     // UTF-8 without BOM (default)
    Utf8Bom,  // UTF-8 with BOM
    Utf16Le,  // UTF-16 little endian with BOM; the file is opened in binary mode and lines end
              //   with the platform EOL (\r\n on Windows), as in WinApiFileSink
  };

  // class - ctor
  StdFileSink();

  // class - dtor
  ~StdFileSink();

  static const wchar_t * const kName;

  // Files opened by the sink are written in the encoding set with SetEncoding (UTF-8 by default).
  // Returns false if a file is already open or the file cannot be opened.
  bool OpenFile(std::filesystem::path aFilePath, bool aTruncate);
  bool OpenFileAtFirstUse(std::filesystem::path aFilePath, bool aTruncate);

  // the opener is called at first use; it returns the opened stream,
  // or a stream that is not open on failure; the sink owns the stream.
  // The stream keeps the locale the opener gave it: with the default "C" locale, characters it
  //   cannot encode make that message fail (the sink then recovers for the next messages);
  //   imbue a locale that encodes them before opening the file.
  bool SetCustomOpener(FileOpener aCustomOpener);

  // Must be called before the file is opened (a delayed open counts as not opened yet).
  // Returns false, and changes nothing, if the file is already open.
  bool         SetEncoding(FileEncoding aEncoding);
  FileEncoding GetEncoding() const;

private:
  std::wofstream mLogStream;

  FileEncoding mEncoding = FileEncoding::Utf8;

  // appended to every message: "\n" for text mode streams (the stream converts it),
  //   the platform EOL for binary mode streams (Utf16Le)
  std::wstring_view mEol = L"\n";

  DelayedFileOpenSupport mDelayedFileOpenSupport;

  int LogMessage(FormatResolver & aResolver) override;
};
};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_STD_FILE_SINK_H_
