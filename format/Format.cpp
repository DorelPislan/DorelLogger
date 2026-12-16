#include "Format.h"
//
#include <cassert>
#include <format>

namespace DorelLogger
{
Format::Token::Token()
{
}

Format::Token::Token(FormatTraits::AlignmentType aAlignment,
                     int                         aWidth,
                     FormatTraits::VariableId    aId,
                     int                         aTrimLeftOrKeepRightLength,
                     std::wstring_view           aVerbatimSuffix)
  : mAlignment(aAlignment)
  , mWidth(aWidth)
  , mId(aId)
  , mString(aVerbatimSuffix)
  , mTrimLeftOrKeepRightLength(aTrimLeftOrKeepRightLength)
{
}

Format::Token::Token(std::wstring_view aVerbatim)
  : mId(FormatTraits::VariableId::Verbatim)
{
  mString = std::move(aVerbatim);
}

std::wstring Format::Token::ToString() const
{
  if (mId == FormatTraits::VariableId::Verbatim)
    return std::wstring(mString);

  std::wstring str;
  str += FormatTraits::kFormatStart;

  auto algnMarker = FormatTraits::GetAlignmentMarker(mAlignment);
  if (algnMarker)
    str += algnMarker;

  str += FormatTraits::GetWidthString(mWidth);

  std::wstring_view varId = FormatTraits::GetVarIdString(mId);
  str.append(varId.begin(), varId.end());

  str += FormatTraits::kFormatEnd;

  return str;
}

/////////////////////////////////////////////////////////////////
Format::Format(const Format & aOther)
{
  Set(aOther.mFormat);
}

Format::Format(Format && aOther)
{
  *this = std::move(aOther);
}

Format & Format::operator=(const Format & aOther)
{
  if (this != &aOther)
    Set(aOther.mFormat);

  return *this;
}

Format & Format::operator=(Format && aOther)
{
  if (this != &aOther)
  {
    mFormat = std::move(aOther.mFormat);
    mErrors.reset();
    Parse();  // the views must refer to the string now owned by this object

    // leave the source empty and consistent: its tokens pointed into the moved string
    aOther.mFormat.clear();
    aOther.mTokens.clear();
    aOther.mErrors.reset();
  }
  return *this;
}

bool Format::Set(std::wstring_view aFormat)
{
  mFormat = aFormat;
  mErrors.reset();

  Parse();

  return !HasErrors();
}

Format::TokensContainer::const_iterator Format::begin() const
{
  return mTokens.begin();
}

Format::TokensContainer::const_iterator Format::end() const
{
  return mTokens.end();
}

bool Format::HasErrors() const
{
  return mErrors.has_value() && !mErrors->empty();
}

const std::vector<Format::ParseError> & Format::GetErrors() const
{
  return mErrors.value();
}

void Format::ReportError(size_t aPosition, std::wstring aDescription)
{
  if (!mErrors.has_value())
  {
    mErrors.emplace();
  }
  mErrors->push_back({ aPosition, std::move(aDescription) });
}

void Format::Parse()
{
  mTokens.clear();
  const wchar_t * crtVerbatimStart  = mFormat.data();
  size_t          crtVerbatimLength = 0;

  for (auto it = mFormat.begin(), end = mFormat.end(); it != end;)
  {
    if (*it == FormatTraits::kFormatStart)
    {
      it++;

      size_t tokenStartPos = static_cast<size_t>(it - mFormat.begin());

      if (it == end)
      {
        ReportError(tokenStartPos, L"Incomplete variable reference: unexpected end after '{'");
        break;
      }

      if (*it == FormatTraits::kFormatStart)  // escape sequence
      {
        // TODO: end current verbatim sequence and create another one with only 1 char
        crtVerbatimLength++;
        continue;
      }
      // add previous verbatim section, if any
      if (crtVerbatimLength > 0)
      {
        mTokens.push_back(Token({ crtVerbatimStart, crtVerbatimLength }));
        crtVerbatimLength = 0;
      }
      Token crtToken = ExtractToken(it, end);
      if (crtToken.mId == FormatTraits::VariableId::NoId)
      {
        ReportError(tokenStartPos, L"Invalid variable ID");
        SkipInvalidToken(it, end);

        // prepare next verbatim section
        if (it != end)
        {
          crtVerbatimStart  = &(*it);
          crtVerbatimLength = 0;
        }
        continue;
      }
      mTokens.push_back(crtToken);

      if (it != end)
      {
        // prepare next token
        crtVerbatimStart  = &(*it);
        crtVerbatimLength = 0;
      }
    }
    else  // Verbatim char
    {
      crtVerbatimLength++;
      it++;
    }
  }
  if (crtVerbatimLength)
  {
    mTokens.push_back(Token({ crtVerbatimStart, crtVerbatimLength }));
  }
}

void Format::SkipInvalidToken(std::wstring::const_iterator &       aIt,
                              const std::wstring::const_iterator & aEnd)
{
  while ((aIt != aEnd) && (*aIt != FormatTraits::kFormatEnd))
    aIt++;

  if (aIt != aEnd)
  {
    aIt++;  // consume the '}'
  }
}

Format::Token Format::ExtractToken(std::wstring::const_iterator & aIt,
                                   std::wstring::const_iterator & aEnd)
{
  // aIt points to the next char after FormatStartMarker

  if (aIt == aEnd)
    return Token();
  FormatTraits::AlignmentType alignment = ExtractAlignment(aIt, aEnd);

  if (aIt == aEnd)
    return Token();
  int width = ExtractNumber(aIt, aEnd);

  if (aIt == aEnd)
    return Token();
  FormatTraits::VariableId varId = ExtractVarId(aIt, aEnd);

  if (aIt == aEnd)
    return Token();
  int trimLeftOrKeepRightLength = ExtractTrimLeftOrKeepRightLength(aIt, aEnd);

  if (aIt == aEnd)
    return Token();
  auto verbatimSuffix = ExtractVerbatimSuffix(aIt, aEnd);

  // force valid tokens; the suffix may have consumed the rest of the format
  if ((aIt == aEnd) || (*aIt != FormatTraits::kFormatEnd))
    return Token();

  aIt++;  // ending } is there and it must be consumed

  Token tk(alignment, width, varId, trimLeftOrKeepRightLength, verbatimSuffix);

  return tk;
}

FormatTraits::AlignmentType Format::ExtractAlignment(std::wstring::const_iterator & aIt,
                                                     std::wstring::const_iterator & /*aEnd*/)
{
  auto ch   = *aIt;
  auto algn = FormatTraits::AlignmentType::Left;

  if (ch == FormatTraits::kLeftAlignmentMarker)
  {
    algn = FormatTraits::AlignmentType::Left;
    aIt++;
  }
  else if (ch == FormatTraits::kCenterAlignmentMarker)
  {
    algn = FormatTraits::AlignmentType::Center;
    aIt++;
  }
  else if (ch == FormatTraits::kRightAlignmentMarker)
  {
    algn = FormatTraits::AlignmentType::Right;
    aIt++;
  }
  return algn;
}

int Format::ExtractNumber(std::wstring::const_iterator & aIt, std::wstring::const_iterator & aEnd)
{
  const auto numberStart = aIt;

  int  number  = 0;
  bool clamped = false;
  for (; aIt != aEnd; aIt++)
  {
    auto dg = *aIt;

    bool chIsDigit = (dg >= '0') && (dg <= '9');
    if (!chIsDigit)
    {
      break;
    }

    // saturate instead of overflowing; the digits are still consumed
    if (!clamped)
    {
      number = number * 10 + (dg - '0');
      if (number > FormatTraits::kMaxNumberValue)
      {
        number  = FormatTraits::kMaxNumberValue;
        clamped = true;
      }
    }
  }

  if (clamped)
  {
    ReportError(static_cast<size_t>(numberStart - mFormat.cbegin()),
                std::format(L"Number too large: limited to {}", FormatTraits::kMaxNumberValue));
  }
  return number;
}

FormatTraits::VariableId Format::ExtractVarId(std::wstring::const_iterator & aIt,
                                              std::wstring::const_iterator & aEnd)
{
  const wchar_t * varNameStart  = &(*aIt);
  size_t          varNameLength = 1;

  std::wstring_view varName;

  for (; aIt != aEnd;)
  {
    auto crtChar = *aIt;
    if (crtChar == FormatTraits::kFormatEnd)
      break;

    if ((crtChar == FormatTraits::kTrimLeftMarker) || (crtChar == FormatTraits::kKeepRightMarker) ||
        (crtChar == FormatTraits::kVerbatimSuffixMarker))
      break;

    varName = std::wstring_view(varNameStart, varNameLength);
    aIt++;
    varNameLength++;
  }

  auto varId = FormatTraits::GetVarIdFromVarName(varName);

  if (varId == FormatTraits::VariableId::NoId)
    return FormatTraits::VariableId::NoId;

  return varId;
}

int Format::ExtractTrimLeftOrKeepRightLength(std::wstring::const_iterator & aIt,
                                             std::wstring::const_iterator & aEnd)
{
  if (*aIt == FormatTraits::kTrimLeftMarker)
  {
    aIt++;
    int length = ExtractNumber(aIt, aEnd);
    if (length)
      return -length;
  }
  else if (*aIt == FormatTraits::kKeepRightMarker)
  {
    aIt++;
    int length = ExtractNumber(aIt, aEnd);
    return length;
  }
  return 0;
}

std::wstring_view Format::ExtractVerbatimSuffix(std::wstring::const_iterator & aIt,
                                                std::wstring::const_iterator & aEnd)
{
  if (*aIt != FormatTraits::kVerbatimSuffixMarker)
    return {};

  aIt++;

  // the suffix is everything up to the closing '}' (or the end of the format, which makes
  //   the token invalid); it may be empty
  const auto start = aIt;
  while ((aIt != aEnd) && (*aIt != FormatTraits::kFormatEnd))
    aIt++;

  // build the view from offsets: never dereference aIt, which may be aEnd
  const size_t offset = static_cast<size_t>(start - mFormat.cbegin());
  const size_t count  = static_cast<size_t>(aIt - start);
  return std::wstring_view(mFormat.data() + offset, count);
}

};  // namespace DorelLogger
