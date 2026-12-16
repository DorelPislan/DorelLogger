// LoggerTests.cpp : This file contains the 'main' function. Program execution
// begins and ends there.
//

// #define DL_DONTLOG_SRC_POS

// Memory leak tracking:
//  - MSVC Debug builds: CRT debug heap, enabled in EnableLeakTracking(). Leaks are dumped
//    to the Output window and stderr at process exit.
//  - Linux: build with -fsanitize=address -fno-omit-frame-pointer -g (LeakSanitizer reports
//    at exit), or run under: valgrind --leak-check=full ./LoggerTests
//  - macOS: run under: leaks --atExit -- ./LoggerTests  (MallocStackLogging=1 for stacks)
// _CRTDBG_MAP_ALLOC must be defined before any header includes <stdlib.h>.
#if defined(_MSC_VER) && defined(_DEBUG)
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#include <stdlib.h>
#endif

#define DL_USE_DEFAULT_LOGGER_PROVIDER

#include "../format/Format.h"
#include "../format/FormatResolver.h"
#include "../formatters/StdTypes.h"
#include "../sinks/SinkBase.h"
#include "../sinks/StdFileSink.h"
#ifdef _WIN32
#include "../formatters/WindowsSpecific.h"
#include "../sinks/MsiLogSink.h"
#include "../sinks/WinApiFileSink.h"
#include "../sinks/WinRtFileSink.h"
#include "../sinks/WindowsDebugStreamSink.h"
#define ENABLE_ATL_CSTRING_FORMATTER
#define ENABLE_ATL_CCOMBSTR_FORMATTER
#endif  // _WIN32
#include "../core/LoggerMacros.h"
#include "../core/LoggerProvider.h"
#ifdef _WIN32
#include "../formatters/AtlSpecific.h"
#endif  // _WIN32
#include "../platform/ErrorCode.h"
#include "../tests/CustomFormatters.h"
#include "../utils/CurrentThreadNameSetter.h"
#include "../utils/GenericUint32Formatter.h"
#include <array>
#include <cassert>
#include <filesystem>
#include <format>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <memory>
#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

using namespace DorelLogger;

namespace
{
const wchar_t * const kMessageFormat =
  L"Year is:{Year}, [PID={+12ProcessId}] [TID={+20ThreadId}] FullFilePath=\"{20FilePathFull}\"  "
  L"ShortFilePath=\"{20FilePathShort}\" -> Fcn={FuncName}():{4LineNo} -> Msg is={Msg}";
};

int TestFormat()
{
  std::array<const wchar_t *, 5> kTestFormats = {
    L"{X}", L"{", L"Year={Year} }Escape} Month={+5MonthNo} Day={27DayNo} PID={ProcessId}",
    L"Year={Year} Month={MonthNo} Day={DayNo} PID={ProcessId}", L"Message is: {Msg}"
  };
  for (const auto & fmtStr : kTestFormats)
  {
    Format fmt;
    if (!fmt.Set(fmtStr))
    {
      for (const auto & err : fmt.GetErrors())
      {
        // Log to stderr or a fallback sink — don't use the logger itself!
        std::wcerr << L"Format error at position " << err.mPosition << L": " << err.mDescription
                   << std::endl;
      }
    }
  }

  const wchar_t * kFormats[] = {
    L"Year={Year} }Escape} Month={+5MonthNo} Day={27DayNo} PID={ProcessId}", nullptr
  };

  for (auto ptr = kFormats; *ptr; ptr++)
  {
    DorelLogger::Format fmt;

    std::wstring originalFormat(*ptr);

    fmt.Set(originalFormat);

    std::wstring restoredFormat;
    for (const auto tk : fmt)
    {
      restoredFormat += tk.ToString();
    }
    // TEST_EXPECT_TRUE(originalFormat == restoredFormat);
    if (restoredFormat != originalFormat)
    {
      return -1;
    }
  }
  return 0;
}

#ifdef _WIN32
int TestWindowsDebugSink()
{
  Logger log;

  auto wdsSink = std::make_unique<WindowsDebugStreamSink>();
  wdsSink->SetMessageFormat(
    L"Year is:{Year}, [PID={+12ProcessId}] [TID={+20ThreadId}] FullFilePath=\"{20FilePathFull}\"  "
    L"ShortFilePath=\"{20FilePathShort}\" -> Fcn={FuncName}():{4LineNo} -> Msg is={Msg}");

  log.AddSink(std::move(wdsSink));

  log.SetMinLogLevel(MessageType::All);

  log.SetProcessName(L"Test Process Name");

  log.LogMessageFmt(MessageType::Info, DL_SRC_POS,
                    L" Mesage passed with format = {} -> {} and HRESULT={:A}", 234, L"text",
                    ErrorCode::FromHresult(E_APPLICATION_VIEW_EXITING));
  log.LogMessage(MessageType::Info, DL_SRC_POS, L"Raw message!");

  return 0;
}
#endif  // _WIN32

int TestStdFileSink()
{
  Logger log;

  auto stdFileSink = std::make_unique<StdFileSink>();
  stdFileSink->SetMessageFormat(kMessageFormat);

  stdFileSink->OpenFileAtFirstUse(L"StdFileSink.log", false);

  log.AddSink(std::move(stdFileSink));

  log.SetMinLogLevel(MessageType::All);

  log.LogMessage(MessageType::Info, DL_SRC_POS, L"Some info");
  log.LogMessage(MessageType::Error, DL_SRC_POS, L"Some error");

  return 0;
}

int TestStdFileSinkCustomOpener()
{
  Logger log;

  auto stdFileSink = std::make_unique<StdFileSink>();
  stdFileSink->SetMessageFormat(kMessageFormat);

  stdFileSink->SetCustomOpener(
    []()
    {
      return std::wofstream(L"StdFileSinkCustom.log", std::ios::out | std::ios::app);
    });

  log.AddSink(std::move(stdFileSink));

  log.SetMinLogLevel(MessageType::All);

  log.LogMessage(MessageType::Info, DL_SRC_POS, L"Some info");
  log.LogMessage(MessageType::Error, DL_SRC_POS, L"Some error");

  return 0;
}

#ifdef _WIN32
int TestWinRtFileSinkCustomOpener()
{
  Logger log;
  auto   winRtFileSink = std::make_unique<WinRtFileSink>();

  winRtFileSink->SetMessageFormat(kMessageFormat);

  wchar_t crtDir[MAX_PATH];
  ::GetCurrentDirectory(_countof(crtDir), crtDir);

  std::wstring dirPath = crtDir;

  winRtFileSink->SetCustomOpener(
    [dirPath]()
    {
      using namespace winrt::Windows::Storage;

      StorageFolder folder = StorageFolder::GetFolderFromPathAsync(dirPath).get();

      return folder
        .CreateFileAsync(L"WinRtFileSinkCustom.log", CreationCollisionOption::OpenIfExists)
        .get();
    });

  log.AddSink(std::move(winRtFileSink));

  log.SetMinLogLevel(MessageType::All);

  log.LogMessage(MessageType::Info, DL_SRC_POS, L"Some info");
  log.LogMessage(MessageType::Error, DL_SRC_POS, L"Some error");

  return 0;
}

int TestWinRtFileSink()
{
  Logger log;
  auto   winRtFileSink = std::make_unique<WinRtFileSink>();

  winRtFileSink->SetMessageFormat(kMessageFormat);

  wchar_t crtDir[MAX_PATH];
  ::GetCurrentDirectory(_countof(crtDir), crtDir);

  std::filesystem::path filePath = crtDir;
  filePath.append(L"WinRtFileSink.log");

  winRtFileSink->OpenFileAtFirstUse(filePath, false);

  log.AddSink(std::move(winRtFileSink));

  log.SetMinLogLevel(MessageType::All);

  log.LogMessage(MessageType::Info, DL_SRC_POS, L"Some info");
  log.LogMessage(MessageType::Error, DL_SRC_POS, L"Some error");

  return 0;
}

int TestWinApiFileSink()
{
  Logger log;
  auto   winApiFileSink = std::make_unique<WinApiFileSink>();

  winApiFileSink->SetMessageFormat(kMessageFormat);

  wchar_t crtDir[MAX_PATH];
  ::GetCurrentDirectory(_countof(crtDir), crtDir);

  std::filesystem::path filePath(crtDir);
  filePath.append(L"WinApiFileSink.log");

  winApiFileSink->SetCustomOpener(
    [filePath]()
    {
      return ::CreateFile(filePath.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                          nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    });

  log.AddSink(std::move(winApiFileSink));

  log.SetMinLogLevel(MessageType::All);

  log.LogMessage(MessageType::Info, DL_SRC_POS, L"Some info");
  log.LogMessage(MessageType::Error, DL_SRC_POS, L"Some error");

  return 0;
}

namespace
{
// Logs aMessages through a WinApiFileSink using aEncoding into a truncated file and returns the
//   file's bytes.
std::string WriteWinApiFileSinkAndReadBack(const wchar_t *                        aFileName,
                                           WinApiFileSink::FileEncoding           aEncoding,
                                           std::initializer_list<const wchar_t *> aMessages)
{
  {
    Logger log;
    auto   sink = std::make_unique<WinApiFileSink>();

    sink->SetMessageFormat(L"{Msg}");
    sink->CollectStatistics(false);  // statistics would be appended to the file at the end

    // calls are kept out of assert() so they still run in Release builds
    const bool encodingSet = sink->SetEncoding(aEncoding);
    const bool fileOpened  = sink->OpenFile(aFileName, false, true);
    assert(encodingSet && fileOpened);
    assert(sink->GetEncoding() == aEncoding);

    // the BOM was already written for the current encoding
    const bool changedAfterOpen = sink->SetEncoding(WinApiFileSink::FileEncoding::Utf8);
    assert(!changedAfterOpen);
    assert(sink->GetEncoding() == aEncoding);
    (void)encodingSet, (void)fileOpened, (void)changedAfterOpen;

    log.AddSink(std::move(sink));
    log.SetMinLogLevel(MessageType::All);

    for (const auto * msg : aMessages)
      log.LogMessage(MessageType::Info, DL_SRC_POS, msg);
  }

  std::ifstream file(aFileName, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}
}  // namespace

void TestWinApiFileSinkEncodings()
{
  using Encoding = WinApiFileSink::FileEncoding;

  // S with comma below, check mark, emoji (a surrogate pair in UTF-16)
  const wchar_t * kText = L"\x0218" L"tefan \x2713 \U0001F600";
  // an unpaired high surrogate: not valid UTF-16, must become U+FFFD in UTF-8
  const wchar_t * kBadText = L"bad\xD800!";

  std::string eol;
  for (wchar_t ch : Os::GetEol())
    eol += static_cast<char>(ch);

  const std::string kUtf8Lines = "\xC8\x98tefan \xE2\x9C\x93 \xF0\x9F\x98\x80" + eol +  //
                                 "bad\xEF\xBF\xBD!" + eol;

  assert(WriteWinApiFileSinkAndReadBack(L"WinApiFileSinkUtf8.log", Encoding::Utf8,
                                        { kText, kBadText }) == kUtf8Lines);

  assert(WriteWinApiFileSinkAndReadBack(L"WinApiFileSinkUtf8Bom.log", Encoding::Utf8Bom,
                                        { kText, kBadText }) == "\xEF\xBB\xBF" + kUtf8Lines);

  // default encoding is unchanged: UTF-16LE with BOM, text written as is
  std::wstring utf16Text = std::wstring(kText) + std::wstring(Os::GetEol());

  std::string expectedUtf16 = "\xFF\xFE";
  expectedUtf16.append(reinterpret_cast<const char *>(utf16Text.data()),
                       utf16Text.size() * sizeof(wchar_t));

  assert(WinApiFileSink().GetEncoding() == Encoding::Utf16Le);
  assert(WriteWinApiFileSinkAndReadBack(L"WinApiFileSinkUtf16.log", Encoding::Utf16Le, { kText }) ==
         expectedUtf16);
}
#endif  // _WIN32

int TestMessageBuilder()
{
  MessageBuilder msg;

  msg << 2;
  msg << ' ';

  msg << -5;
  msg << ' ';

  msg << 3.1415;
  msg << ' ';

  msg << -2.7168;
  msg << ' ';

  msg << "[ASCII string]";
  msg << ' ';

  msg << L"[Unicode string]";
  msg << ' ';

  msg << nullptr;
  msg << ' ';

  char * nullAsciiPtr = nullptr;
  msg << nullAsciiPtr;
  msg << ' ';

  wchar_t * nullWidePtr = nullptr;
  msg << nullWidePtr;
  msg << ' ';

  {
    int         num  = 42;
    std::string name = "John";

    std::string formatted_str =
      std::format("My name is {1} and my favorite number is {0}", num, name);
  }
  {
    std::string str("aString");
    msg << str;

    // auto res = std::format(L"{}", str);
    // res += std::format(L"{}", std::string("ssds"));
  }
  msg << std::string("std::string");
  msg << ' ';

  msg << std::wstring(L"std::wstring");
  msg << ' ';

  msg << 'c';
  msg << ' ';

  char ch = '{';
  msg << ch;
  msg << ' ';

  size_t nr = 325675;
  msg << nr;
  msg << ' ';

  {
    std::vector<int> ints{ 1, 2, 3, 4 };

    auto flatVec = std::format(L"{}", ints);

    msg << ints;
    msg << ' ';
  }
  {
    std::vector<std::wstring> words = { L"hello", L"world", L"cpp" };

    auto flatWords = std::format(L"{}", words);

    msg << words;
    msg << ' ';
  }
  {
    std::pair<int, std::wstring> myPair = { 34, L"whatever" };

    auto flatPair = std::format(L"{}", myPair);

    msg << myPair;
    msg << ' ';
  }

  std::wstring_view wideView = L"some  string view";
  msg << wideView;
  msg << ' ';

  std::string_view asciiView = "some  ASCII string view";
  msg << asciiView;
  msg << ' ';

  {
    std::filesystem::path crtPath = std ::filesystem::current_path();

    auto flatPath = std::format(L"{}", crtPath);
    msg << crtPath;
    msg << ' ';
  }

  QuotableString a("be"), a2(R"( " be " )");
  QuotableString b("a question");
  a2;

  auto qs = std::format("To {0} or not to {0}, that is {1}.\n", a, b);

#ifdef _WIN32
  GUID guid = { 0x008ca0b1, 0x55b4, 0x4c56, { 0xbf, 0xd2, 0x94, 0x9e, 0x8c, 0x85, 0x6d, 0x75 } };

  auto flatGuid = std::format(L"{:x}", guid);

  msg << guid;
  msg << ' ';

  HRESULT hr = E_APPLICATION_VIEW_EXITING;

  auto flatHr = std::format(L"{:X}", hr);

  auto flatCustomHr1 = std::format(L"{:x}", ErrorCode::FromHresult(hr));
  auto flatCustomHr2 = std::format(L"{:X}", ErrorCode::FromHresult(hr));
  auto flatCustomHr3 = std::format(L"{:D}", ErrorCode::FromHresult(hr));
  auto flatCustomHr4 = std::format(L"{:A}", ErrorCode::FromHresult(hr));

  auto flatCustomHrAll = std::format(L"{0:x}={0:X}={0:D}={0:A}", ErrorCode::FromHresult(hr));

  uint32_t errCode = ERROR_BAD_ARGUMENTS;

  auto flatErrorCode =
    std::format(L"{0:}=={0:x}={0:X}== {0:0x}={0:0X}=={0:D}={0:A}", ErrorCode(errCode));

  msg << hr;
  msg << ' ';

  msg << ErrorCode::FromHresult(hr);
  msg << ' ';
#endif  // _WIN32

  return 0;
}

enum class TestEnum
{
  Value1 = 0,
  Value2 = 1,
  Value3 = 2
};
DL_DEFINE_VALUES_STRINGS_ARRAY(kTestEnum_ValsStrings,
                               DL_VAL_STR(TestEnum::Value1),
                               DL_VAL_STR(TestEnum::Value2),
                               DL_VAL_STR(TestEnum::Value3));
DL_DEFINE_FORMATTER_SPECIALIZATION_FOR_TYPE(TestEnum, kTestEnum_ValsStrings);

enum AnotherTestEnum
{
  AnotherValue1,
  AnotherValue2,
  AnotherValue3
};
DL_DEFINE_VALUES_STRINGS_ARRAY(kAnotherTestEnumValsByMacro,
                               DL_VAL_STR(AnotherValue1),
                               DL_VAL_STR(AnotherTestEnum::AnotherValue2),
                               DL_VAL_STR(AnotherTestEnum::AnotherValue3));
DL_DEFINE_FORMATTER_SPECIALIZATION_FOR_TYPE(AnotherTestEnum, kAnotherTestEnumValsByMacro);

#ifdef _WIN32
DL_DEFINE_VALUES_STRINGS_ARRAY(kValsFromDefines,
                               DL_VAL_STR(ERROR_SUCCESS),
                               DL_VAL_STR(ERROR_ACCESS_DENIED));
#endif  // _WIN32

void TestEnumFormatter()
{
#ifdef _WIN32
  std::wstring str =
    LoggingUtilities::GetFlagNameOr(ERROR_FILE_NOT_FOUND, kValsFromDefines, L"Flag not found");

  assert(str == L"Flag not found");
#endif  // _WIN32

  TestEnum val1 = TestEnum::Value1;
  TestEnum val2 = TestEnum::Value2;
  TestEnum val3 = TestEnum::Value3;

  std::wstring enumStringsFromVars = std::format(L" Value1={},"
                                                 L" Value2={:F},"
                                                 L" Value3={}",
                                                 val1, val2, val3);
  assert(enumStringsFromVars == L" Value1=Value1, Value2=TestEnum::Value2, Value3=Value3");

  std::wstring enumStringsFromLiterals =
    std::format(L" Value1={},"
                L" Value2={:F},"
                L" Value3={}",
                TestEnum::Value1, TestEnum::Value2, TestEnum::Value3);
  assert(enumStringsFromLiterals == L" Value1=Value1, Value2=TestEnum::Value2, Value3=Value3");

  AnotherTestEnum anotherTestEnumVal1 = AnotherTestEnum::AnotherValue1;

  std::wstring anotherEnumStringsFromLiterals = std::format(
    L" Value1_FromVar={:F},"
    L" Value2_FromLiteral={:V},"
    L" Value3_FromLiteral={:F}",
    anotherTestEnumVal1, AnotherTestEnum::AnotherValue2, AnotherTestEnum::AnotherValue3);

  assert(anotherEnumStringsFromLiterals ==
         L" Value1_FromVar=AnotherValue1, Value2_FromLiteral=AnotherValue2, "
         L"Value3_FromLiteral=AnotherTestEnum::AnotherValue3");
}

#ifdef _WIN32
DL_DEFINE_VALUES_STRINGS_ARRAY(kWinErroCodesStrings,
                               DL_VAL_STR(ERROR_SUCCESS),
                               DL_VAL_STR(ERROR_ACCESS_DENIED),
                               DL_VAL_STR(ERROR_FILE_NOT_FOUND),
                               DL_VAL_STR(ERROR_SUCCESS_RESTART_REQUIRED),
                               DL_VAL_STR(ERROR_ACCOUNT_EXPIRED));
DL_DEFINE_VALUE_WRAPPER_CLASS(WinErrorCode);
DL_DEFINE_FORMATTER_SPECIALIZATION_FOR_TYPE(WinErrorCode, kWinErroCodesStrings);

void TestValueWrapperClass()
{
  WinErrorCode err1(ERROR_SUCCESS);
  WinErrorCode err2(ERROR_ACCESS_DENIED);

  auto str1 = std::format(L"Error1={}", err1);
  assert(str1 == L"Error1=ERROR_SUCCESS");

  auto str2 = std::format(L"Error2={}", err2);
  assert(str2 == L"Error2=ERROR_ACCESS_DENIED");
}
#endif  // _WIN32

// Type whose formatter always throws: checks that a formatting error does not escape a log call
struct ThrowOnFormat
{
};

template <>
struct std::formatter<ThrowOnFormat, wchar_t>
{
  template <class ParseContext>
  constexpr ParseContext::iterator parse(ParseContext & aContext)
  {
    return aContext.begin();
  }

  std::wformat_context::iterator format(const ThrowOnFormat &, std::wformat_context &) const
  {
    throw std::runtime_error("boom");
  }
};

namespace
{
// Sink keeping the messages in memory, so the tests can check what was logged
class MemorySink : public SinkBase
{
public:
  explicit MemorySink(std::vector<std::wstring> & aOut)
    : SinkBase(L"MemorySink")
    , mOut(aOut)
  {
    SetMessageFormat(L"{Msg}");
    CollectStatistics(false);
  }

  int LogMessage(FormatResolver & aResolver) override
  {
    auto msg = ComputeFullMessage(aResolver);
    if (msg.empty())
      return 0;

    mOut.push_back(msg);
    return static_cast<int>(msg.size());
  }

private:
  std::vector<std::wstring> & mOut;
};

// Sink that always fails
class ThrowingSink : public SinkBase
{
public:
  ThrowingSink()
    : SinkBase(L"ThrowingSink")
  {
    CollectStatistics(false);
  }

  int LogMessage(FormatResolver &) override { throw std::runtime_error("sink failure"); }
};
}  // namespace

void TestLoggerBehavior()
{
  std::vector<std::wstring> lines;
  {
    Logger log;
    log.SetMinLogLevel(MessageType::All);

    assert(!log.AddSink(nullptr));
    // a failing sink must not stop the others nor throw into the caller
    assert(log.AddSink(std::make_unique<ThrowingSink>()));
    assert(log.AddSink(std::make_unique<MemorySink>(lines)));

    // the prolog/epilog must reach a sink even if its min level would filter them
    assert(log.WithSink(L"MemorySink",
                        [](ISink & aSink)
                        {
                          aSink.SetMinLogLevel(MessageType::Warning);
                        }));
    assert(!log.WithSink(L"NoSuchSink", [](ISink &) {}));

    log.SetSessionProlog(L"PROLOG");
    log.SetSessionEpilog(L"EPILOG");

    log.LogMessage(MessageType::Info, DL_SRC_POS, L"filtered by the sink");
    log.LogMessageFmt(MessageType::Error, DL_SRC_POS, L"error {}", 42);
    log.LogMessageFmt(MessageType::Error, DL_SRC_POS, L"{}", ThrowOnFormat{});

    // per-thread data is created on the worker and released automatically when it exits
    std::thread(
      [&log]
      {
        log.SetCurrentThreadName(L"Worker");
        log.LogMessage(MessageType::Error, DL_SRC_POS, L"from worker");
      })
      .join();
  }

  const std::vector<std::wstring> expected = { L"PROLOG", L"error 42",
                                               L"[DorelLogger: message formatting failed: boom]",
                                               L"from worker", L"EPILOG" };
  assert(lines == expected);
}

// Builds a wchar_t string from code points (UTF-16 on Windows, UTF-32 elsewhere). Used instead of
//   non-ASCII literals, whose meaning would depend on the encoding the compiler reads this file in.
std::wstring WideFromCodePoints(std::initializer_list<char32_t> aCodePoints)
{
  std::wstring result;
  for (char32_t cp : aCodePoints)
  {
    if (sizeof(wchar_t) == 2 && cp >= 0x10000)
    {
      cp -= 0x10000;
      result.push_back(static_cast<wchar_t>(0xD800 + (cp >> 10)));
      result.push_back(static_cast<wchar_t>(0xDC00 + (cp & 0x3FF)));
    }
    else
    {
      result.push_back(static_cast<wchar_t>(cp));
    }
  }
  return result;
}

void TestFormatParserBounds()
{
  // formats that end inside a token: rejected, without reading past the end of the string
  //   (the long ones live on the heap, where an over-read is caught by AddressSanitizer)
  const wchar_t * const kTruncatedFormats[] = {
    L"{Msg:",
    L"{Msg:abc",
    L"{-10Msg+5:x",
    L"a verbatim prefix long enough to put the format on the heap {Msg:",
    L"a verbatim prefix long enough to put the format on the heap {Msg:abc",
  };
  for (const auto * fmtStr : kTruncatedFormats)
  {
    Format fmt;
    assert(!fmt.Set(fmtStr));
  }

  GlobalVariables vars;
  auto            resolve = [&vars](std::wstring_view aFormat, std::wstring_view aMessage)
  {
    Format         fmt;
    const bool     parsedOk = fmt.Set(aFormat);
    FormatResolver resolver(vars, MessageType::Info, nullptr, nullptr, 0, aMessage);
    return std::pair<bool, std::wstring>(parsedOk, resolver.Resolve(fmt));
  };

  // empty and non-empty verbatim suffixes
  assert(resolve(L"[{Msg:}]", L"m") == std::make_pair(true, std::wstring(L"[m]")));
  assert(resolve(L"[{Msg+2:()}]", L"abc") == std::make_pair(true, std::wstring(L"[bc()]")));

  // numbers too large are clamped (and reported), never overflowed
  {
    auto [parsedOk, result] = resolve(L"{99999999999999999999Msg}", L"m");
    assert(!parsedOk);
    assert(result.size() == static_cast<size_t>(FormatTraits::kMaxNumberValue));
  }
  {
    auto [parsedOk, result] = resolve(L"{Msg-99999999999}", L"abc");
    assert(!parsedOk);
    assert(result.empty());
  }
}

std::string ReadTextFile(const std::filesystem::path & aPath)
{
  std::ifstream in(aPath);  // text mode: CRLF is read back as LF on Windows
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::string ReadBinaryFile(const std::filesystem::path & aPath)
{
  std::ifstream in(aPath, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::unique_ptr<StdFileSink> MakeBareStdFileSink()
{
  auto sink = std::make_unique<StdFileSink>();
  sink->SetMessageFormat(L"{Msg}");
  sink->CollectStatistics(false);
  return sink;
}

void TestStdFileSinkEncoding()
{
  // files opened by the sink are UTF-8; non-ASCII text must not stop the logging
  const std::filesystem::path utf8Path = L"StdFileSinkUtf8.log";
  {
    Logger log;
    log.SetMinLogLevel(MessageType::All);

    auto sink = MakeBareStdFileSink();
    assert(sink->OpenFile(utf8Path, true));
    log.AddSink(std::move(sink));

    std::wstring loneSurrogate = L"bad=";
    loneSurrogate.push_back(static_cast<wchar_t>(0xD800));
    loneSurrogate.push_back(L'x');

    log.LogMessage(MessageType::Info, DL_SRC_POS, WideFromCodePoints({ U'u', U's', U'e', U'r', U'=', 0x0103, 0x4E2D, 0x1F600 }));
    log.LogMessage(MessageType::Info, DL_SRC_POS, loneSurrogate);
    log.LogMessage(MessageType::Info, DL_SRC_POS, L"still logging");
  }
  const std::string expectedUtf8 = "user="
                                   "\xC4\x83"           // U+0103
                                   "\xE4\xB8\xAD"       // U+4E2D
                                   "\xF0\x9F\x98\x80"   // U+1F600 (a surrogate pair on Windows)
                                   "\n"
                                   "bad="
                                   "\xEF\xBF\xBD"       // lone surrogate -> U+FFFD
                                   "x\n"
                                   "still logging\n";
  assert(ReadTextFile(utf8Path) == expectedUtf8);

  // a stream from a custom opener keeps its default "C" locale, which cannot encode some text:
  //   that message fails, but the following ones must still be written
  const std::filesystem::path customPath = L"StdFileSinkCustomRecover.log";
  {
    Logger log;
    log.SetMinLogLevel(MessageType::All);

    auto sink = MakeBareStdFileSink();
    sink->SetCustomOpener(
      [customPath]()
      {
        return std::wofstream(customPath, std::ios::out | std::ios::trunc);
      });
    log.AddSink(std::move(sink));

    log.LogMessage(MessageType::Info, DL_SRC_POS, L"before");
    log.LogMessage(MessageType::Info, DL_SRC_POS, WideFromCodePoints({ U'u', U's', U'e', U'r', U'=', 0x4E2D }));
    log.LogMessage(MessageType::Info, DL_SRC_POS, L"after");
  }
  const std::string customText = ReadTextFile(customPath);
  assert(customText.starts_with("before\n"));
  assert(customText.ends_with("after\n"));

  // Utf8Bom: the BOM is written when the file is created, not again when appending to it
  assert(StdFileSink().GetEncoding() == StdFileSink::FileEncoding::Utf8);

  const std::filesystem::path bomPath = L"StdFileSinkUtf8Bom.log";
  {
    Logger log;
    log.SetMinLogLevel(MessageType::All);

    auto sink = MakeBareStdFileSink();

    // calls are kept out of assert() so they still run in Release builds
    const bool encodingSet = sink->SetEncoding(StdFileSink::FileEncoding::Utf8Bom);
    const bool fileOpened  = sink->OpenFile(bomPath, true);
    assert(encodingSet && fileOpened);

    // the BOM was already written for the current encoding
    const bool changedAfterOpen = sink->SetEncoding(StdFileSink::FileEncoding::Utf8);
    assert(!changedAfterOpen);
    assert(sink->GetEncoding() == StdFileSink::FileEncoding::Utf8Bom);
    (void)encodingSet, (void)fileOpened, (void)changedAfterOpen;

    log.AddSink(std::move(sink));
    log.LogMessage(MessageType::Info, DL_SRC_POS, L"first");
  }
  {
    Logger log;
    log.SetMinLogLevel(MessageType::All);

    // a delayed open is not an open file yet, so the encoding can still be set
    auto       sink        = MakeBareStdFileSink();
    const bool delayedOpen = sink->OpenFileAtFirstUse(bomPath, false);
    const bool encodingSet = sink->SetEncoding(StdFileSink::FileEncoding::Utf8Bom);
    assert(delayedOpen && encodingSet);
    (void)delayedOpen, (void)encodingSet;

    log.AddSink(std::move(sink));
    log.LogMessage(MessageType::Info, DL_SRC_POS, L"second");
  }
  assert(ReadTextFile(bomPath) == "\xEF\xBB\xBF" "first\nsecond\n");

  // Utf16Le: same bytes as WinApiFileSink (BOM FF FE, platform EOL); U+010A has a 0x0A low byte,
  //   which text mode would expand on Windows
  const std::filesystem::path utf16Path = L"StdFileSinkUtf16.log";
  for (bool append : { false, true })
  {
    Logger log;
    log.SetMinLogLevel(MessageType::All);

    auto sink = MakeBareStdFileSink();

    // the second pass appends through a delayed open: no second BOM
    const bool encodingSet = sink->SetEncoding(StdFileSink::FileEncoding::Utf16Le);
    const bool fileOpened  = append ? sink->OpenFileAtFirstUse(utf16Path, false)
                                    : sink->OpenFile(utf16Path, true);
    assert(encodingSet && fileOpened);
    (void)encodingSet, (void)fileOpened;

    log.AddSink(std::move(sink));
    log.LogMessage(MessageType::Info, DL_SRC_POS,
                   append ? std::wstring(L"b") : WideFromCodePoints({ U'a', 0x010A, 0x1F600 }));
  }

  std::string utf16Eol;
  for (wchar_t ch : Os::GetEol())
  {
    utf16Eol += static_cast<char>(ch);
    utf16Eol += '\0';
  }

  std::string expectedUtf16("\xFF\xFE"                    // BOM
                            "a\0"                         // U+0061
                            "\x0A\x01"                    // U+010A
                            "\x3D\xD8\x00\xDE",           // U+1F600 as a surrogate pair
                            10);
  expectedUtf16 += utf16Eol;
  expectedUtf16 += std::string("b\0", 2);
  expectedUtf16 += utf16Eol;

  assert(ReadBinaryFile(utf16Path) == expectedUtf16);
}

void TestNarrowStringWidening()
{
  // bytes >= 0x80 become U+0080..U+00FF, not sign-extended values like 0xFFC3
  MessageBuilder msg;
  msg << std::string("\xC3\xA9") << std::string_view("\xFF") << "\x80";
  assert(static_cast<const std::wstring &>(msg) == WideFromCodePoints({ 0xC3, 0xA9, 0xFF, 0x80 }));

#ifdef _WIN32
  CStringA narrowStr("\xE9");
  assert(std::format(L"{}", narrowStr) == WideFromCodePoints({ 0xE9 }));
#endif  // _WIN32
}

#ifdef _WIN32
void TestComBstrFormatter()
{
  // an empty CComBSTR holds a NULL BSTR
  const CComBSTR emptyBstr;
  assert(std::format(L"[{}]", emptyBstr) == L"[]");

  const CComBSTR bstr(L"abc");
  assert(std::format(L"[{}]", bstr) == L"[abc]");
}
#endif  // _WIN32

void TestControlCharsEscaping()
{
  const std::wstring forged = L"user=x\r\n2026-12-16 [ERROR] forged line";
  const std::wstring others =
    WideFromCodePoints({ U'a', 0x1B, 0x7F, 0x85, U'\t', 0x2028, 0x202E, 0x2066, U'b' });

  // escaped by default; system messages (prolog) are written as they are
  std::vector<std::wstring> lines;
  {
    Logger log;
    log.SetMinLogLevel(MessageType::All);
    log.AddSink(std::make_unique<MemorySink>(lines));
    log.SetSessionProlog(L"PROLOG\nline 2");

    log.LogMessage(MessageType::Info, DL_SRC_POS, forged);
    log.LogMessage(MessageType::Info, DL_SRC_POS, others);
  }
  const std::vector<std::wstring> expected = {
    L"PROLOG\nline 2",
    L"user=x\\r\\n2026-12-16 [ERROR] forged line",
    L"a\\x1B\\x7F\\x85\t\\u2028\\u202E\\u2066b",
  };
  assert(lines == expected);

  // the sink can opt out
  std::vector<std::wstring> rawLines;
  {
    Logger log;
    log.SetMinLogLevel(MessageType::All);
    log.AddSink(std::make_unique<MemorySink>(rawLines));
    assert(log.WithSink(L"MemorySink",
                        [](ISink & aSink)
                        {
                          aSink.SetEscapeControlChars(false);
                        }));

    log.LogMessage(MessageType::Info, DL_SRC_POS, forged);
  }
  assert(rawLines == std::vector<std::wstring>{ forged });

  // every variable is escaped, after trimming; the text of the format is not
  GlobalVariables vars;
  vars.SetCustomVarValue(L"a\nb");

  Format fmt;
  assert(fmt.Set(L"[{CustVar}] {Msg+3:\n}"));

  FormatResolver resolver(vars, MessageType::Info, nullptr, nullptr, 0, L"xyz\ncd");
  assert(resolver.Resolve(fmt, true) == L"[a\\nb] \\ncd\n");
  assert(resolver.Resolve(fmt, false) == L"[a\nb] \ncd\n");
}

void TestFormatCopyAndMove()
{
  // tokens of a copy/move must refer to the new object's string, not to the source
  GlobalVariables vars;
  auto            resolve = [&vars](const Format & aFormat)
  {
    FormatResolver resolver(vars, MessageType::Info, nullptr, nullptr, 0, L"m");
    return resolver.Resolve(aFormat);
  };

  const wchar_t * const kFormats[] = {
    L"<{Msg}>",  // short: stored inside the string object itself (SSO)
    L"a format long enough to be allocated on the heap <{Msg}>",
  };
  for (const auto * fmtStr : kFormats)
  {
    std::wstring expected(fmtStr);
    expected.replace(expected.find(L"{Msg}"), 5, L"m");

    auto original = std::make_unique<Format>();
    original->Set(fmtStr);

    Format copied(*original);
    Format copyAssigned;
    copyAssigned = *original;
    Format moved(std::move(*original));
    Format moveAssigned;
    moveAssigned = std::move(copyAssigned);

    original.reset();  // views still pointing into it would now dangle

    assert(resolve(copied) == expected);
    assert(resolve(moved) == expected);
    assert(resolve(moveAssigned) == expected);
  }
}

void EnableLeakTracking()
{
#if defined(_MSC_VER) && defined(_DEBUG)
  // Leaks are dumped at process exit, after static/singleton destructors have run,
  // so the logger singleton is not reported as a false positive.
  _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
  _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_DEBUG | _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);

  //_CrtSetBreakAlloc(963);  // uncomment to break on a specific leak's allocation number
#endif
  // Linux / macOS: nothing to do in code; see the comment at the top of this file.
}

int main()
{
  EnableLeakTracking();

  std::cout << "Hello World!\n";

  auto srcLoc = std::source_location::current();
  srcLoc;
  {
    // init logger here
    auto & logger = GET_LOGGER();
    logger;

#ifdef _WIN32
    auto wdsSink = std::make_unique<WindowsDebugStreamSink>();
    wdsSink->SetMessageFormat(
      L"Year is:{Year} Month is:{MonthNo}({MonthName}) Day is:{DayNo}({DayName}), Hour "
      L"is:{Hour24}({Hour12}), Minute is {Minute}, Second is {Second}, Milisec={MiliSec} and "
      L"NanoSec={NanoSec}"
      L"[PID={ProcessId}] [TID={ThreadId}] [TNAME={ThreadName}] "
      L"FullFilePath=\"{20FilePathFull-10}\"  "
      L"ShortFilePath=\"{20FilePathShort}\" -> Fcn={FuncName+10:()}():{4LineNo} -> Msg is={Msg}");

    logger.AddSink(std::move(wdsSink));
#endif  // _WIN32

    logger.SetMinLogLevel(MessageType::All);
  }
  CurrentThreadNameSetter ctns(GET_LOGGER(), L"MainThread");

  LOG_TRACE(L"This is the first TRACE " << L" from Test project");
  LOG_TRACE_FMT(L"This is the second TRACE with param={}", L" param ");

  LOG_WARNING(L"This is the first WARNING " << L" from Test project");
  LOG_WARNING_FMT(L"This is the second WARNING with param={}", L" param ");

  LOG_INFO(L"Some message with INT param = " << 1234);

  LOG_INFO_FMT(L"Mesage with args={} --- {}", 345, L" my argument");

  ErrorCode er = 7u;
  er;
  ErrorCode err2(7u);
  LOG_ERROR(L"Value of error is: " << err2.GetText());

  LOG_ERROR_FMT(L"The value of last Error is={:A}", lastError);

#ifdef _WIN32
  CStringW wideStr(L"Wide Str");
  CStringA narrowStr(L"Narrow String");

  auto strCombination = std::format(L"Wide='{}' and Narrow='{}'", wideStr, narrowStr);
  assert(strCombination == L"Wide='Wide Str' and Narrow='Narrow String'");
#endif  // _WIN32

  auto                  processPath = Os::GetCurrentProcessPath();
  std::filesystem::path procPath    = processPath;
  auto                  procName    = procPath.filename().wstring();
#ifdef _WIN32
  assert(procName == L"LoggerTests.exe");
#else
  assert(procName == L"LoggerTests");
#endif

  TestFormat();
  TestStdFileSink();
  TestStdFileSinkCustomOpener();
  TestMessageBuilder();
  TestEnumFormatter();
  TestLoggerBehavior();
  TestFormatParserBounds();
  TestStdFileSinkEncoding();
  TestNarrowStringWidening();
  TestControlCharsEscaping();
  TestFormatCopyAndMove();
#ifdef _WIN32
  TestComBstrFormatter();
  TestWindowsDebugSink();
  TestWinRtFileSink();
  TestWinRtFileSinkCustomOpener();
  TestWinApiFileSink();
  TestWinApiFileSinkEncodings();
  TestValueWrapperClass();
#endif  // _WIN32
  // TestResolver();
  // TestLogger();
}
