#include "WinApiFileSink.h"
//
#include <cassert>
//
#include "../format/FormatResolver.h"
#include "../platform/ErrorCode.h"
#include "../platform/Os.h"

namespace DorelLogger
{

const wchar_t * const WinApiFileSink::kName = L"WinApiFileSink";

WinApiFileSink::WinApiFileSink()
  : SinkBase(kName)
{
}

WinApiFileSink::WinApiFileSink(const std::filesystem::path & aFilePath,
                               bool                          aAllowWriteSharing,
                               std::wstring                  aFormat,
                               bool                          aCollectStatistics)
  : SinkBase(kName)
{
  OpenFile(aFilePath, aAllowWriteSharing,
           false);  // hope it does not fail otherwise we need to throw
  SetMessageFormat(aFormat);
  CollectStatistics(aCollectStatistics);
}

WinApiFileSink::~WinApiFileSink()
{
  if (mLogFile != INVALID_HANDLE_VALUE)
  {
    ::CloseHandle(mLogFile);
  }
}

bool WinApiFileSink::OpenFile(const std::filesystem::path & aFilePath,
                              bool                          aAllowWriteSharing,
                              bool                          aTruncate)
{
  if (mLogFile != INVALID_HANDLE_VALUE)
    return false;

  DWORD shareMode  = FILE_SHARE_READ | (aAllowWriteSharing ? FILE_SHARE_WRITE : 0);
  DWORD accessMode = aAllowWriteSharing ? FILE_APPEND_DATA : GENERIC_WRITE;

  mLogFile =
    ::CreateFile(aFilePath.c_str(), accessMode, shareMode, nullptr,
                 (aTruncate ? CREATE_ALWAYS : OPEN_ALWAYS), FILE_ATTRIBUTE_NORMAL, nullptr);
  if (mLogFile == INVALID_HANDLE_VALUE)
  {
    const DWORD lastError = ::GetLastError();

    std::wstring msg = std::format(L"Opening log file [{}] returned: {}\n", aFilePath.c_str(),
                                   ErrorCode::FromWin32(lastError).GetText());
    ::OutputDebugString(msg.c_str());

    // keep the open error available to the caller
    ::SetLastError(lastError);

    return false;
  }

  PrepareOpenedFile();

  return true;
}

void WinApiFileSink::PrepareOpenedFile()
{
  AddBOM();

  // needed when the handle was not opened with FILE_APPEND_DATA only
  ::SetFilePointer(mLogFile, 0, nullptr, FILE_END);
}

bool WinApiFileSink::OpenFileAtFirstUse(const std::filesystem::path & aFilePath,
                                        bool                          aAllowWriteSharing,
                                        bool                          aTruncate)
{
  return mDelayedFileOpenSupport.PrepareDelayedFileOpen(
    [this]()
    {
      return mLogFile != INVALID_HANDLE_VALUE;
    },
    [this, aFilePath, aAllowWriteSharing, aTruncate]()
    {
      return this->OpenFile(aFilePath, aAllowWriteSharing, aTruncate);
    });
}

bool WinApiFileSink::SetCustomOpener(FileOpener aCustomOpener)
{
  return mDelayedFileOpenSupport.PrepareDelayedFileOpen(
    [this]()
    {
      return mLogFile != INVALID_HANDLE_VALUE;
    },
    [this, customOpener = std::move(aCustomOpener)]()
    {
      HANDLE file = customOpener();

      // some Windows APIs report failure with NULL instead of INVALID_HANDLE_VALUE
      if (file == INVALID_HANDLE_VALUE)
        return false;

      mLogFile = file;
      PrepareOpenedFile();

      return true;
    });
}

int WinApiFileSink::LogMessage(FormatResolver & aResolver)
{
  if (mLogFile == INVALID_HANDLE_VALUE)
  {
    mDelayedFileOpenSupport.OpenFileDelayed();

    if (mLogFile == INVALID_HANDLE_VALUE)
      return -1;
  }

  auto fullMsg = SinkBase::ComputeFullMessage(aResolver);
  if (fullMsg.empty())
    return 0;

  assert(mLogFile != INVALID_HANDLE_VALUE);

  fullMsg.append(Os::GetEol());

  DWORD bytesToWrite = static_cast<DWORD>(fullMsg.size() * sizeof(fullMsg[0]));
  DWORD bytesWritten = 0;

  if (!::WriteFile(mLogFile, fullMsg.c_str(), bytesToWrite, &bytesWritten, nullptr))
    return -1;

  // ISink contract: number of chars written
  return static_cast<int>(bytesWritten / sizeof(fullMsg[0]));
}

void WinApiFileSink::AddBOM()
{
  LARGE_INTEGER fileSize{};
  if (!::GetFileSizeEx(mLogFile, &fileSize))
    return;

  if (fileSize.QuadPart == 0)
  {
    unsigned char kBOM[2] = { 0xFF, 0xFE };

    DWORD bytesWritten = 0;
    ::WriteFile(mLogFile, kBOM, sizeof(kBOM), &bytesWritten, nullptr);
  }
}

}  // namespace DorelLogger
