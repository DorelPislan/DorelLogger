#include "GlobalVariables.h"
//
#include <filesystem>
#include <mutex>
//
#include "../platform/Os.h"

namespace DorelLogger
{

GlobalVariables::GlobalVariables()
{
  auto processId = Os::GetCurrentProcessId();
  mFlatProcessId = std::to_wstring(processId);

  std::filesystem::path procPath = Os::GetCurrentProcessPath();
  mProcessName                   = procPath.filename().wstring();
}

GlobalVariables::ThreadData & GlobalVariables::GetOrCreateThreadData() const
{
  const auto tid = std::this_thread::get_id();
  {
    // fast path: the entry exists already, readers don't block each other
    std::shared_lock lock(mThreadsLock);
    if (auto it = mThreads.find(tid); it != mThreads.end())
      return it->second;
  }

  // first access from this thread
  std::unique_lock lock(mThreadsLock);
  auto [it, inserted] = mThreads.try_emplace(tid);
  if (inserted)
    it->second.mFlatId = std::to_wstring(Os::GetCurrentThreadId());

  return it->second;
}

const std::wstring & GlobalVariables::GetCurrentProcessId() const
{
  return mFlatProcessId;
}

const std::wstring & GlobalVariables::GetCurrentProcessName() const
{
  return mProcessName;
}

const std::wstring & GlobalVariables::GetCurrentThreadName() const
{
  return GetOrCreateThreadData().mName;
}

const std::wstring & GlobalVariables::GetCurrentThreadId() const
{
  return GetOrCreateThreadData().mFlatId;
}

const std::wstring & GlobalVariables::GetCustomVarValue() const
{
  return mCustomVarValue;
}

void GlobalVariables::SetProcessName(std::wstring aName)
{
  mProcessName = std::move(aName);
}

void GlobalVariables::SetCurrentThreadName(std::wstring aName)
{
  GetOrCreateThreadData().mName = std::move(aName);
}

void GlobalVariables::SetCustomVarValue(std::wstring aValue)
{
  mCustomVarValue = std::move(aValue);
}

void GlobalVariables::ClearCurrentThreadData()
{
  std::unique_lock lock(mThreadsLock);
  mThreads.erase(std::this_thread::get_id());
}

};  // namespace DorelLogger
