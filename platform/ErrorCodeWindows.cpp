#include "ErrorCode.h"

namespace DorelLogger
{

/*static*/ std::wstring ErrorCode::GetTextForErrorCode(uint32_t aCode)
{
  DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK;

  LPWSTR msgBuf = nullptr;
  DWORD  len    = ::FormatMessageW(flags, nullptr, aCode, 0, reinterpret_cast<LPWSTR>(&msgBuf),
                                   0, nullptr);

  if (len == 0)
  {
    if (msgBuf != nullptr)
      ::LocalFree(msgBuf);
    return L"<ERROR>";
  }

  if (msgBuf == nullptr)
  {
    return L"<UNKNOWN>";
  }

  std::wstring res(msgBuf, len);

  ::LocalFree(msgBuf);

  // FORMAT_MESSAGE_MAX_WIDTH_MASK turns the trailing line break into spaces
  auto lastNonSpace = res.find_last_not_of(L" \t\r\n");
  res.erase(lastNonSpace == std::wstring::npos ? 0 : lastNonSpace + 1);

  return res;
}
};  // namespace DorelLogger
