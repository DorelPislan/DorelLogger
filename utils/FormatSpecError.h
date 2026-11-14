#ifndef _DOREL_LOGGER_FORMAT_SPEC_ERROR_H_
#define _DOREL_LOGGER_FORMAT_SPEC_ERROR_H_

namespace DorelLogger
{

/**
 * Reports an invalid std::formatter<> format spec without using exceptions.
 * Intentionally NOT constexpr: when it is reached while std::format checks the
 * format string at compile time, the format string stops being a constant
 * expression and compilation fails, with this function in the error trace.
 * At runtime (std::vformat with a runtime string) it does nothing.
 */
inline void InvalidFormatSpec(const char * /*aReason*/) noexcept
{
}

/**
 * Use from a formatter's parse() instead of throwing std::format_error:
 *   return DorelLogger::RejectFormatSpec(it, aContext.end(), "reason");
 * Fails compilation for compile-time checked format strings; at runtime it
 * skips the rest of the spec (up to '}') so formatting continues with
 * whatever options were parsed so far.
 */
template <typename Iterator>
constexpr Iterator RejectFormatSpec(Iterator aIt, Iterator aEnd, const char * aReason) noexcept
{
  InvalidFormatSpec(aReason);
  while (aIt != aEnd && *aIt != '}')
    ++aIt;
  return aIt;
}

};  // namespace DorelLogger

#endif  // _DOREL_LOGGER_FORMAT_SPEC_ERROR_H_
