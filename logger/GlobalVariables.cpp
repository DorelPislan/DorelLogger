#include "GlobalVariables.h"
//
#include <filesystem>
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

GlobalVariables::ThreadInfo & GlobalVariables::GetOrCreateThreadInfo() const
{
  // std::this_thread::get_id() is cheap on every platform; the OS thread id (a syscall on Linux)
  //   is read only once, when the entry is created
  auto [it, inserted] = mThreads.try_emplace(std::this_thread::get_id());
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

const GlobalVariables::ThreadInfo & GlobalVariables::GetCurrentThreadInfo() const
{
  return GetOrCreateThreadInfo();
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
  GetOrCreateThreadInfo().mName = std::move(aName);
}

void GlobalVariables::SetCustomVarValue(std::wstring aValue)
{
  mCustomVarValue = std::move(aValue);
}

void GlobalVariables::ClearCurrentThreadData()
{
  mThreads.erase(std::this_thread::get_id());
}

};  // namespace DorelLogger
