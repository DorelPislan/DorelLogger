#ifndef _DOREL_LOGGER_STATISTIC_DATA_H_
#define _DOREL_LOGGER_STATISTIC_DATA_H_

#include <array>
#include <cstdint>
#include <string>
#include <utility>
//
#include "../sinks/ISink.h"

namespace DorelLogger
{
class FormatResolver;

/**
 * Class collecting statistics data about logged messages
 * It must be used by Logger
 */
class StatisticData
{
public:
  // class c-tor
  StatisticData() = default;

  void AnalyzeMessage(const FormatResolver & aResolver, const std::wstring & aFullMsg);

  std::wstring GetFlatResults(const std::wstring & aSinkName);

private:
  // 64-bit: a long-running process easily logs more than 2^31 characters in total
  static constexpr int64_t kNoValue = INT64_MAX;

  int64_t mTotalMsgsCount = 0;

  int64_t mTotalMsgsLength = 0;
  int64_t mAvgMsgLength    = 0;

  int64_t mMinMsgLength = kNoValue;
  int64_t mMaxMsgLength = 0;

  // signed: a message is longer than its full form when the format does not contain {Msg}
  int64_t mMinHeaderLength = kNoValue;
  int64_t mMaxHeaderLength = 0;

  int64_t mMinSourceFileLength = kNoValue;
  int64_t mMaxSourceFileLength = 0;

  int64_t mMinFcnNameLength = kNoValue;
  int64_t mMaxFcnNameLength = 0;

  // size_t mMinTimeBetween2Msgs = 0;
  // size_t mMaxTimeBetween2Msgs = 0;

  using MsgTypeAndCount = std::pair<MessageType, int64_t>;

  std::array<MsgTypeAndCount, 4> mMsgsCountByType = { { { MessageType::Trace, 0 },
                                                        { MessageType::Info, 0 },
                                                        { MessageType::Warning, 0 },
                                                        { MessageType::Error, 0 } } };
};
};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_STATISTIC_DATA_H_
