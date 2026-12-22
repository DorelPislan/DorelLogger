#include "SinkBase.h"
//
#include "../format/FormatResolver.h"

namespace DorelLogger
{

SinkBase::SinkBase(std::wstring aName)
  : mName(std::move(aName))
  , mMinLogLevel(MessageType::All)
{
}

const std::wstring & SinkBase::GetName()
{
  return mName;
}

void SinkBase::SetMessageFormat(std::wstring_view aFormat)
{
  mFormat.Set(aFormat);
}

void SinkBase::SetMinLogLevel(MessageType aNewMin)
{
  mMinLogLevel = aNewMin;
}

MessageType SinkBase::GetMinLogLevel() const
{
  return mMinLogLevel;
}

bool SinkBase::ShouldLog(MessageType aType) const
{
  return aType >= mMinLogLevel;
}

void SinkBase::SetEscapeControlChars(bool aEscape)
{
  mEscapeControlChars = aEscape;
}

void SinkBase::CollectStatistics(bool aCollect)
{
  mCollectStatistics = aCollect;
}

void SinkBase::DumpStatistics(FormatResolver & aResolver)
{
  if (!mCollectStatistics)
    return;

  auto statsData = mStats.GetFlatResults(mName);

  aResolver.SetMessage(statsData);

  this->LogMessage(aResolver);
}

const Format & SinkBase::GetMessageFormat() const
{
  return mFormat;
}

std::wstring SinkBase::ComputeFullMessage(FormatResolver & aResolver)
{
  // system messages (prolog/epilog/statistics) bypass the level filter, unless the sink is off
  const bool isSystemMsg = aResolver.IsSystemMessage();
  const bool shouldLog   = isSystemMsg ? mMinLogLevel != MessageType::NoLogging
                                       : SinkBase::ShouldLog(aResolver.GetMessageType());
  if (!shouldLog)
    return {};

  // by reference: no copy of the format per message
  const Format * formatFromResolver = aResolver.GetFormat();
  const Format & formatToUse =
    formatFromResolver ? *formatFromResolver : SinkBase::GetMessageFormat();

  std::wstring fullMsg = aResolver.Resolve(formatToUse, mEscapeControlChars && !isSystemMsg);

  // statistics describe the user's messages only
  if (!isSystemMsg)
    SinkBase::CollectStatistics(aResolver, fullMsg);

  return fullMsg;
}

void SinkBase::CollectStatistics(const FormatResolver & aResolver, const std::wstring & aFullMsg)
{
  if (!mCollectStatistics)
    return;

  mStats.AnalyzeMessage(aResolver, aFullMsg);
}

}  // namespace DorelLogger
