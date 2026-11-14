#ifndef _DOREL_LOGGER_GLOBAL_VARIABLES_H_
#define _DOREL_LOGGER_GLOBAL_VARIABLES_H_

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
 *   std::thread::id. An entry is created the first time a thread accesses it and stays until
 *   ClearCurrentThreadData() is called from that thread.
 *
 * Synchronization: this class has NO internal locking. The owner (Logger) must serialize all
 *   calls with its own mutex: thread data accessors mutate the map (lazy creation of entries).
 */
class GlobalVariables
{
public:
  // Data kept for each thread that logs
  struct ThreadInfo
  {
    std::wstring mName;    // set by the user; empty if not set
    std::wstring mFlatId;  // OS thread id converted to string
  };

  // class c-tor
  GlobalVariables();

  const std::wstring & GetCurrentProcessId() const;
  const std::wstring & GetCurrentProcessName() const;
  const std::wstring & GetCustomVarValue() const;

  // Returns the data of the calling thread, creating it on first access.
  // The reference stays valid until the calling thread calls ClearCurrentThreadData()
  //   (unordered_map nodes are not relocated on rehash).
  const ThreadInfo & GetCurrentThreadInfo() const;

  void SetProcessName(std::wstring aName);
  void SetCurrentThreadName(std::wstring aName);
  void SetCustomVarValue(std::wstring aValue);

  // Removes the data stored for the calling thread. Call it before a thread exits to avoid
  //   accumulating entries (and to prevent a reused thread id from inheriting the name).
  void ClearCurrentThreadData();

private:
  ThreadInfo & GetOrCreateThreadInfo() const;

  std::wstring mFlatProcessId;

  std::wstring mProcessName;

  std::wstring mCustomVarValue;

  mutable std::unordered_map<std::thread::id, ThreadInfo> mThreads;
};

};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_GLOBAL_VARIABLES_H_
