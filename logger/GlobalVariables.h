#ifndef _DOREL_LOGGER_GLOBAL_VARIABLES_H_
#define _DOREL_LOGGER_GLOBAL_VARIABLES_H_

#include <shared_mutex>
#include <string>
#include <thread>
#include <unordered_map>

namespace DorelLogger
{

/**
 * Class holding values for variables that can be used in format and are independent of any
 *   individual message.
 * They are set through Logger and are used by FormatResolver when it needs to resolve
 *   a variable in format string.
 *
 * Thread specific values (thread name and thread id) are kept per instance, in a map keyed by
 *   the thread id. An entry is created the first time a thread accesses it and stays until
 *   ClearCurrentThreadData() is called from that thread.
 */
class GlobalVariables
{
public:
  // class c-tor
  GlobalVariables();

  const std::wstring & GetCurrentProcessId() const;
  const std::wstring & GetCurrentProcessName() const;
  const std::wstring & GetCurrentThreadName() const;
  const std::wstring & GetCurrentThreadId() const;
  const std::wstring & GetCustomVarValue() const;

  void SetProcessName(std::wstring aName);
  void SetCurrentThreadName(std::wstring aName);
  void SetCustomVarValue(std::wstring aValue);

  // Removes the data stored for the calling thread. Call it before a thread exits to avoid
  //   accumulating entries (and to prevent a reused thread id from inheriting the name).
  void ClearCurrentThreadData();

private:
  struct ThreadData
  {
    std::wstring mName;
    std::wstring mFlatId;
  };

  // Returns the entry of the calling thread, creating it if needed.
  // The returned reference stays valid until the calling thread clears its own entry
  //   (unordered_map nodes are not relocated on rehash) and it is only written by its owner.
  ThreadData & GetOrCreateThreadData() const;

  std::wstring mFlatProcessId;

  std::wstring mProcessName;

  std::wstring mCustomVarValue;

  mutable std::shared_mutex                                mThreadsLock;
  mutable std::unordered_map<std::thread::id, ThreadData> mThreads;
};

};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_GLOBAL_VARIABLES_H_
