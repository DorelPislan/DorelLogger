#ifndef _DOREL_LOGGER_ERROR_CODE_H_
#define _DOREL_LOGGER_ERROR_CODE_H_

#include <concepts>
#include <cstdint>
#include <format>
#include <string>
#include <type_traits>

#ifdef _WIN32
#include <Windows.h>
#endif  // _WIN32

namespace DorelLogger
{

/**
 * Wrapper class over an error code like HRESULT or
 * value returned by ::GetLastError().
 * This is required in order to allow more formatting
 * options for error code when used with std::format()
 *
 * Construct from any integral value (Win32 error, errno, ...).
 * On Windows, HRESULT and most winerror.h constants are both 'long',
 * so constructing from a 'long' is rejected: use FromHresult() or
 * FromWin32() to state the intent explicitly.
 */
struct ErrorCode
{
  template <std::integral T>
    requires(!std::is_same_v<T, bool>)
  constexpr ErrorCode(T aCode)
    : mCode(static_cast<uint32_t>(aCode))
  {
#ifdef _WIN32
    static_assert(!std::is_same_v<T, long>,
                  "Ambiguous 'long' error code (HRESULT or winerror.h constant): "
                  "use ErrorCode::FromHresult() or ErrorCode::FromWin32()");
#endif
  }

#ifdef _WIN32
  static constexpr ErrorCode FromWin32(DWORD aCode) { return ErrorCode(aCode); }

  static constexpr ErrorCode FromHresult(HRESULT aHr)
  {
    ErrorCode res(static_cast<uint32_t>(aHr));
    res.mIsHresult = true;
    return res;
  }
#endif  // _WIN32

  operator uint32_t() const { return mCode; }

  std::wstring GetText() const;

  uint32_t mCode;
  bool     mIsHresult = false;

  static std::wstring GetTextForErrorCode(uint32_t aCode);
};

namespace Detail
{
/**
 * Reports an invalid format spec without using exceptions.
 * Intentionally NOT constexpr: when it is reached while std::format checks the
 * format string at compile time, the format string stops being a constant
 * expression and compilation fails, with this function in the error trace.
 * When reached at runtime (std::vformat with a runtime string) it does nothing
 * and the caller falls back to the default formatting.
 */
inline void InvalidErrorCodeFormatSpec(const char * /*aReason*/) noexcept
{
}
}  // namespace Detail

};  // namespace DorelLogger

template <>
struct std::formatter<DorelLogger::ErrorCode, wchar_t>
{
  // we support:
  //  (empty): decimal value
  //  x:  hex value with lower case
  //  X:  hex value with upper case
  //  0x or 0X: hex value as above but prefixed with 0x
  //  D:  text describing the value
  //  A:  value and text (hex for HRESULT, decimal otherwise)
  enum class Style
  {
    Decimal,
    Hex,
    Text,
    ValueAndText
  };

  Style mStyle      = Style::Decimal;
  bool  mZeroPrefix = false;
  bool  mUpperCase  = false;

  template <class ParseContext>
  constexpr ParseContext::iterator parse(ParseContext & aContext)
  {
    auto it  = aContext.begin();
    auto end = aContext.end();

    // On an invalid spec: fail compilation (compile-time check) or, at runtime,
    // fall back to decimal and skip the rest of the spec. No exceptions are used.
    auto invalid = [&](const char * aReason)
    {
      DorelLogger::Detail::InvalidErrorCodeFormatSpec(aReason);
      mStyle      = Style::Decimal;
      mZeroPrefix = false;
      mUpperCase  = false;
      while (it != end && *it != L'}')
        ++it;
      return it;
    };

    if (it == end || *it == L'}')
      return it;

    if (*it == L'0')
    {
      mZeroPrefix = true;
      ++it;
      if (it == end || (*it != L'x' && *it != L'X'))
        return invalid("Invalid ErrorCode format: '0' must be followed by 'x' or 'X'.");
    }

    switch (*it)
    {
    case L'x':
      mStyle = Style::Hex;
      break;
    case L'X':
      mStyle     = Style::Hex;
      mUpperCase = true;
      break;
    case L'D':
      mStyle = Style::Text;
      break;
    case L'A':
      mStyle = Style::ValueAndText;
      break;
    default:
      return invalid("Invalid ErrorCode format: expected x, X, 0x, 0X, D or A.");
    }
    ++it;

    if (it != end && *it != L'}')
      return invalid("Invalid ErrorCode format: unexpected trailing characters.");

    return it;
  }

  template <typename FormatContext>
  auto format(DorelLogger::ErrorCode aCode, FormatContext & aFormatContext) const
  {
    auto out = aFormatContext.out();

    switch (mStyle)
    {
    case Style::Hex:
      if (mZeroPrefix)
        out = std::format_to(out, L"0x");
      return mUpperCase ? std::format_to(out, L"{:X}", aCode.mCode)
                        : std::format_to(out, L"{:x}", aCode.mCode);

    case Style::Text:
      return std::format_to(out, L"{}", DorelLogger::ErrorCode::GetTextForErrorCode(aCode.mCode));

    case Style::ValueAndText:
      if (aCode.mIsHresult)
        return std::format_to(out, L"0x{:X}({})", aCode.mCode,
                              DorelLogger::ErrorCode::GetTextForErrorCode(aCode.mCode));
      return std::format_to(out, L"{}({})", aCode.mCode,
                            DorelLogger::ErrorCode::GetTextForErrorCode(aCode.mCode));

    case Style::Decimal:
    default:
      return std::format_to(out, L"{}", aCode.mCode);
    }
  }
};  // struct std::formatter<DorelLogger::ErrorCode, wchar_t>

namespace DorelLogger
{
// this must be defined after std::formatter specialization
inline std::wstring ErrorCode::GetText() const
{
  return std::format(L"{:A}", *this);
}
};  // namespace DorelLogger

#endif  // _DOREL_LOGGER_ERROR_CODE_H_
