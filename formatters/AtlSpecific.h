#ifndef _DOREL_LOGGER_ATL_SPECIFIC_FORMATTERS_H_
#define _DOREL_LOGGER_ATL_SPECIFIC_FORMATTERS_H_

#ifdef ENABLE_ATL_CSTRING_FORMATTER

#include <atlstr.h>
template <>
struct std::formatter<ATL::CAtlStringW, wchar_t>
{
  template <class ParseContext>
  constexpr ParseContext::iterator parse(ParseContext & aContext)
  {
    return aContext.begin();
  }
  template <typename FormatContext>
  auto format(const ATL::CAtlStringW & aStr, FormatContext & aFormatContext) const
  {
    return std::ranges::copy_n(aStr.GetString(), aStr.GetLength(), aFormatContext.out()).out;
  }
};
template <>
struct std::formatter<ATL::CAtlStringA, wchar_t>
{
  template <class ParseContext>
  constexpr ParseContext::iterator parse(ParseContext & aContext)
  {
    return aContext.begin();
  }
  template <typename FormatContext>
  auto format(const ATL::CAtlStringA & aStr, FormatContext & aFormatContext) const
  {
    // one wchar_t per byte; through unsigned char so bytes >= 0x80 are not sign-extended
    auto         out = aFormatContext.out();
    const char * str = aStr.GetString();
    for (int i = 0, len = aStr.GetLength(); i < len; ++i)
      *out++ = static_cast<wchar_t>(static_cast<unsigned char>(str[i]));

    return out;
  }
};
#endif  // ENABLE_ATL_CSTRINGW_FORMATTER

#ifdef ENABLE_ATL_CCOMBSTR_FORMATTER

#include <atlbase.h>
template <>
struct std::formatter<ATL::CComBSTR, wchar_t>
{
  template <class ParseContext>
  constexpr ParseContext::iterator parse(ParseContext & aContext)
  {
    return aContext.begin();
  }
  template <typename FormatContext>
  auto format(const ATL::CComBSTR & aStr, FormatContext & aFormatContext) const
  {
    // An empty CComBSTR holds a NULL BSTR (which COM treats as ""): formatting it as a
    //   'const wchar_t *' would dereference NULL. Use the BSTR length instead, which is 0 for NULL
    //   and also keeps any embedded L'\0'.
    const BSTR str = aStr.m_str;
    return std::ranges::copy_n(str, static_cast<std::ptrdiff_t>(::SysStringLen(str)),
                               aFormatContext.out())
      .out;
  }
};
#endif  // ENABLE_ATL_CCOMBSTR_FORMATTER

#ifdef ENABLE_ATL_COLEDATETIME_FORMATTER

#include <atlcomtime.h>
template <>
struct std::formatter<ATL::COleDateTime, wchar_t>
{
  template <class ParseContext>
  constexpr ParseContext::iterator parse(ParseContext & aContext)
  {
    return aContext.begin();
  }
  template <typename FormatContext>
  auto format(const ATL::COleDateTime & aDateTime, FormatContext & aFormatContext) const
  {
    auto out = aFormatContext.out();

    out = std::format_to(out, L"{}-{}-{}_{}:{}:{}", aDateTime.GetYear(), aDateTime.GetMonth(),
                         aDateTime.GetDay(), aDateTime.GetHour(), aDateTime.GetMinute(),
                         aDateTime.GetSecond());

    return out;
  }
};

#endif  // ENABLE_ATL_COLEDATETIME_FORMATTER

#endif  // _DOREL_LOGGER_ATL_SPECIFIC_FORMATTERS_H_
