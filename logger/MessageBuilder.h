#ifndef _DOREL_LOGGER_MESSAGE_BUILDER_H_
#define _DOREL_LOGGER_MESSAGE_BUILDER_H_

#include <format>
#include <string>

namespace DorelLogger
{

/**
 * Class used to compose message to be logged from multiple
 * values using << operator
 */
class MessageBuilder : public std::wstring
{
public:
  // class c-tor
  MessageBuilder(size_t aEstimatedMessageLength = 0)
  {
    if (aEstimatedMessageLength > 0)
      this->reserve(aEstimatedMessageLength);
  }

  const wchar_t * data() const { return this->c_str(); }

  MessageBuilder & operator<<(char * aStr)
  {
    return this->operator<<(static_cast<const char *>(aStr));
  }

  MessageBuilder & operator<<(const char * aStr)
  {
    if (aStr)
    {
      std::string_view strView(aStr);

      (*this) << strView;
    }
    else
    {
      (*this).append(L"<nullStr>");
    }
    return (*this);
  }

  /**
   * We also need this overload because std::format() does not want
   * to mix with ascii string
   */
  MessageBuilder & operator<<(const std::string_view & aStrView)
  {
    // each byte becomes one wchar_t (Latin-1); go through unsigned char so bytes >= 0x80 are not
    //   sign-extended into invalid values like 0xFFC3
    this->reserve(this->size() + aStrView.size());
    for (char ch : aStrView)
      this->push_back(static_cast<wchar_t>(static_cast<unsigned char>(ch)));

    return (*this);
  }

  MessageBuilder & operator<<(wchar_t * aStr)
  {
    return this->operator<<(static_cast<const wchar_t *>(aStr));
  }

  MessageBuilder & operator<<(const wchar_t * aStr)
  {
    if (aStr)
    {
      (*this).append(aStr);
    }
    else
    {
      (*this).append(L"<nullStr>");
    }
    return (*this);
  }

  /**
   *  This is required because we format in a wstring and std::format does not want
   * to put std::string in a std::wstring
   */
  MessageBuilder & operator<<(const std::string & aStr)
  {
    return (*this) << std::string_view(aStr);
  }

  // since we use std::format for conversion the code is the same for every type
  // so its perfect for a template function
  // we can extend the possibilities of this class by providing a custom
  // formatter for any custom type
  template <typename ArgumentType>
  MessageBuilder & operator<<(const ArgumentType & aVal)
  {
    auto res = std::format(L"{}", aVal);
    this->append(res);

    return *this;
  }
};

};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_MESSAGE_BUILDER_H_
