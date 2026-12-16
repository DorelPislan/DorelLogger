#include "StdFileSink.h"
//
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <locale>
#include <system_error>
//
#include "../format/FormatResolver.h"
#include "../platform/Os.h"

namespace DorelLogger
{

namespace
{
/**
 * Output-only codecvt facet that writes wchar_t text as UTF-8.
 *
 * The default "C" locale of a wofstream cannot encode most non-ASCII characters: the first such
 *   character puts the stream in a failed state and every later message is silently lost.
 *   (MSVC's own ".UTF-8" locale is not usable either: its wchar_t codecvt mis-encodes text.)
 *
 * This facet never fails: invalid input (lone surrogates, out of range values) is written as
 *   U+FFFD. wchar_t is UTF-16 on Windows and UTF-32 elsewhere. A high surrogate may arrive alone
 *   (MSVC's filebuf converts one wchar_t per call), so it is kept in the conversion state until
 *   its low surrogate comes.
 */
class Utf8OutputCodecvt : public std::codecvt<wchar_t, char, std::mbstate_t>
{
public:
  explicit Utf8OutputCodecvt(size_t aRefs = 0)
    : std::codecvt<wchar_t, char, std::mbstate_t>(aRefs)
  {
  }

protected:
  result do_out(state_type &     aState,
                const wchar_t *  aFrom,
                const wchar_t *  aFromEnd,
                const wchar_t *& aFromNext,
                char *           aTo,
                char *           aToEnd,
                char *&          aToNext) const override
  {
    aFromNext = aFrom;
    aToNext   = aTo;

    while (aFromNext != aFromEnd)
    {
      // at most 2 code points per input unit: U+FFFD for a dangling surrogate + the current one
      char     bytes[8];
      size_t   bytesCount = 0;
      uint32_t pending    = LoadPendingSurrogate(aState);
      uint32_t newPending = 0;

      uint32_t cp = static_cast<uint32_t>(*aFromNext);
      if constexpr (sizeof(wchar_t) == 2)
        cp &= 0xFFFF;

      if (IsHighSurrogate(cp))
      {
        if (pending)
          bytesCount += EncodeUtf8(kReplacementChar, bytes + bytesCount);
        newPending = cp;
      }
      else if (IsLowSurrogate(cp))
      {
        cp = pending ? 0x10000 + ((pending - 0xD800) << 10) + (cp - 0xDC00) : kReplacementChar;
        bytesCount += EncodeUtf8(cp, bytes + bytesCount);
      }
      else
      {
        if (pending)
          bytesCount += EncodeUtf8(kReplacementChar, bytes + bytesCount);
        bytesCount += EncodeUtf8(cp, bytes + bytesCount);
      }

      if (static_cast<size_t>(aToEnd - aToNext) < bytesCount)
        return partial;  // no room: this unit is left unconsumed, the state is unchanged

      std::memcpy(aToNext, bytes, bytesCount);
      aToNext += bytesCount;
      StorePendingSurrogate(aState, newPending);
      ++aFromNext;
    }
    return ok;
  }

  result do_unshift(state_type & aState, char * aTo, char * aToEnd, char *& aToNext) const override
  {
    aToNext = aTo;
    if (!LoadPendingSurrogate(aState))
      return noconv;

    char   bytes[4];
    size_t bytesCount = EncodeUtf8(kReplacementChar, bytes);
    if (static_cast<size_t>(aToEnd - aTo) < bytesCount)
      return partial;

    std::memcpy(aTo, bytes, bytesCount);
    aToNext = aTo + bytesCount;
    StorePendingSurrogate(aState, 0);
    return ok;
  }

  result do_in(state_type &,
               const char *       aFrom,
               const char *,
               const char *&      aFromNext,
               wchar_t *          aTo,
               wchar_t *,
               wchar_t *&         aToNext) const override
  {
    // the sink only writes
    aFromNext = aFrom;
    aToNext   = aTo;
    return error;
  }

  int  do_encoding() const noexcept override { return 0; }  // variable length
  bool do_always_noconv() const noexcept override { return false; }
  int  do_max_length() const noexcept override { return 4; }

  int do_length(state_type &, const char * aFrom, const char * aFromEnd, size_t) const override
  {
    return static_cast<int>(aFromEnd - aFrom);
  }

private:
  static constexpr uint32_t kReplacementChar = 0xFFFD;

  static_assert(sizeof(std::mbstate_t) >= sizeof(uint16_t), "no room for a pending surrogate");

  static bool IsHighSurrogate(uint32_t aCp) { return aCp >= 0xD800 && aCp <= 0xDBFF; }
  static bool IsLowSurrogate(uint32_t aCp) { return aCp >= 0xDC00 && aCp <= 0xDFFF; }

  // the pending high surrogate (0 = none) is kept in the first bytes of the conversion state,
  //   which the stream zero-initializes and passes back on every call
  static uint32_t LoadPendingSurrogate(const state_type & aState)
  {
    uint16_t pending = 0;
    std::memcpy(&pending, &aState, sizeof(pending));
    return pending;
  }

  static void StorePendingSurrogate(state_type & aState, uint32_t aPending)
  {
    const auto pending = static_cast<uint16_t>(aPending);
    std::memcpy(&aState, &pending, sizeof(pending));
  }

  // writes the UTF-8 form of aCp (U+FFFD if aCp is not a valid scalar value); returns the length
  static size_t EncodeUtf8(uint32_t aCp, char * aOut)
  {
    if (aCp > 0x10FFFF || IsHighSurrogate(aCp) || IsLowSurrogate(aCp))
      aCp = kReplacementChar;

    if (aCp < 0x80)
    {
      aOut[0] = static_cast<char>(aCp);
      return 1;
    }
    if (aCp < 0x800)
    {
      aOut[0] = static_cast<char>(0xC0 | (aCp >> 6));
      aOut[1] = static_cast<char>(0x80 | (aCp & 0x3F));
      return 2;
    }
    if (aCp < 0x10000)
    {
      aOut[0] = static_cast<char>(0xE0 | (aCp >> 12));
      aOut[1] = static_cast<char>(0x80 | ((aCp >> 6) & 0x3F));
      aOut[2] = static_cast<char>(0x80 | (aCp & 0x3F));
      return 3;
    }
    aOut[0] = static_cast<char>(0xF0 | (aCp >> 18));
    aOut[1] = static_cast<char>(0x80 | ((aCp >> 12) & 0x3F));
    aOut[2] = static_cast<char>(0x80 | ((aCp >> 6) & 0x3F));
    aOut[3] = static_cast<char>(0x80 | (aCp & 0x3F));
    return 4;
  }
};

/**
 * Output-only codecvt facet that writes wchar_t text as UTF-16 little endian.
 *
 * Where wchar_t is UTF-16 (Windows) each unit is written as is, lone surrogates included, so the
 *   bytes match what WinApiFileSink writes. Where wchar_t is UTF-32, code points above U+FFFF
 *   become surrogate pairs and invalid values (surrogates, above U+10FFFF) become U+FFFD.
 *
 * The file must be opened in binary mode: in text mode every 0x0A byte (the low byte of '\n'
 *   but also of characters such as U+010A) would be expanded to 0x0D 0x0A on Windows.
 */
class Utf16LeOutputCodecvt : public std::codecvt<wchar_t, char, std::mbstate_t>
{
public:
  explicit Utf16LeOutputCodecvt(size_t aRefs = 0)
    : std::codecvt<wchar_t, char, std::mbstate_t>(aRefs)
  {
  }

protected:
  result do_out(state_type &,
                const wchar_t *  aFrom,
                const wchar_t *  aFromEnd,
                const wchar_t *& aFromNext,
                char *           aTo,
                char *           aToEnd,
                char *&          aToNext) const override
  {
    aFromNext = aFrom;
    aToNext   = aTo;

    while (aFromNext != aFromEnd)
    {
      char   bytes[4];
      size_t bytesCount = 0;

      uint32_t cp = static_cast<uint32_t>(*aFromNext);
      if constexpr (sizeof(wchar_t) == 2)
      {
        bytesCount = PutUnit(cp & 0xFFFF, bytes);
      }
      else
      {
        if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
          cp = kReplacementChar;

        if (cp >= 0x10000)
        {
          cp -= 0x10000;
          bytesCount = PutUnit(0xD800 + (cp >> 10), bytes);
          bytesCount += PutUnit(0xDC00 + (cp & 0x3FF), bytes + bytesCount);
        }
        else
        {
          bytesCount = PutUnit(cp, bytes);
        }
      }

      if (static_cast<size_t>(aToEnd - aToNext) < bytesCount)
        return partial;  // no room: this unit is left unconsumed

      std::memcpy(aToNext, bytes, bytesCount);
      aToNext += bytesCount;
      ++aFromNext;
    }
    return ok;
  }

  result do_unshift(state_type &, char * aTo, char *, char *& aToNext) const override
  {
    aToNext = aTo;
    return noconv;  // stateless
  }

  result do_in(state_type &,
               const char *       aFrom,
               const char *,
               const char *&      aFromNext,
               wchar_t *          aTo,
               wchar_t *,
               wchar_t *&         aToNext) const override
  {
    // the sink only writes
    aFromNext = aFrom;
    aToNext   = aTo;
    return error;
  }

  int  do_encoding() const noexcept override { return 0; }  // variable length where UTF-32
  bool do_always_noconv() const noexcept override { return false; }
  int  do_max_length() const noexcept override { return 4; }

  int do_length(state_type &, const char * aFrom, const char * aFromEnd, size_t) const override
  {
    return static_cast<int>(aFromEnd - aFrom);
  }

private:
  static constexpr uint32_t kReplacementChar = 0xFFFD;

  // writes one UTF-16 unit, low byte first; returns the length
  static size_t PutUnit(uint32_t aUnit, char * aOut)
  {
    aOut[0] = static_cast<char>(aUnit & 0xFF);
    aOut[1] = static_cast<char>((aUnit >> 8) & 0xFF);
    return 2;
  }
};
}  // namespace

const wchar_t * const StdFileSink::kName = L"StdFileSink";

StdFileSink::StdFileSink()
  : SinkBase(kName)
{
}

StdFileSink::~StdFileSink()
{
  if (mLogStream.is_open())
  {
    mLogStream.flush();
    mLogStream.close();
  }
}

bool StdFileSink::OpenFile(std::filesystem::path aFilePath, bool aTruncate)
{
  if (mLogStream.is_open())
    return false;

  std::ios::openmode mode = std::ios::out | (aTruncate ? std::ios::trunc : std::ios::app);

  // the facet must be set before the file is opened
  if (mEncoding == FileEncoding::Utf16Le)
  {
    mLogStream.imbue(std::locale(mLogStream.getloc(), new Utf16LeOutputCodecvt()));

    // binary: text mode would expand every 0x0A byte of the UTF-16 output; the EOL is then
    //   written by the sink itself
    mode |= std::ios::binary;
    mEol = Os::GetEol();
  }
  else
  {
    mLogStream.imbue(std::locale(mLogStream.getloc(), new Utf8OutputCodecvt()));

    mEol = L"\n";  // text mode: the stream turns it into the platform EOL
  }

  mLogStream.open(aFilePath, mode);

  if (!mLogStream.is_open())
    return false;

  if (mEncoding != FileEncoding::Utf8)
  {
    std::error_code ec;
    const auto      fileSize = std::filesystem::file_size(aFilePath, ec);

    // U+FEFF goes through the facet: EF BB BF in UTF-8, FF FE in UTF-16LE
    if (!ec && fileSize == 0)
      mLogStream.put(static_cast<wchar_t>(0xFEFF));
  }

  return true;
}

bool StdFileSink::SetEncoding(FileEncoding aEncoding)
{
  // the BOM has already been written for the current encoding
  if (mLogStream.is_open())
    return false;

  mEncoding = aEncoding;
  return true;
}

StdFileSink::FileEncoding StdFileSink::GetEncoding() const
{
  return mEncoding;
}

bool StdFileSink::OpenFileAtFirstUse(std::filesystem::path aFilePath, bool aTruncate)
{
  return mDelayedFileOpenSupport.PrepareDelayedFileOpen(
    [this]()
    {
      return mLogStream.is_open();
    },
    [this, aFilePath, aTruncate]()
    {
      return this->OpenFile(aFilePath, aTruncate);
    });
}

bool StdFileSink::SetCustomOpener(FileOpener aCustomOpener)
{
  return mDelayedFileOpenSupport.PrepareDelayedFileOpen(
    [this]()
    {
      return mLogStream.is_open();
    },
    [this, customOpener = std::move(aCustomOpener)]()
    {
      std::wofstream stream = customOpener();

      if (!stream.is_open())
        return false;

      mLogStream = std::move(stream);
      mEol       = L"\n";  // the opener's stream is assumed to be in text mode

      return true;
    });
}

int StdFileSink::LogMessage(FormatResolver & aResolver)
{
  // Lazy initialization check
  if (!mLogStream.is_open())
  {
    mDelayedFileOpenSupport.OpenFileDelayed();

    if (!mLogStream.is_open())
      return -1;  // Failed to open
  }

  auto fullMsg = SinkBase::ComputeFullMessage(aResolver);
  if (fullMsg.empty())
    return 0;

  assert(mLogStream.is_open());

  fullMsg.append(mEol);

  // write to file
  mLogStream << fullMsg;

  if (!mLogStream.good())
  {
    // A stream from a custom opener keeps its own locale, which may not encode every character.
    // A failed stream ignores all later writes, so clear the error: one bad message must not
    //   silence the log for the rest of the session.
    mLogStream.clear();
    return -1;
  }

  return static_cast<int>(fullMsg.size());
}

}  // namespace DorelLogger
