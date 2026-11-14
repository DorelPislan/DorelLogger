#ifndef _DOREL_LOGGER_CURRENT_THREAD_NAME_SETTER_H_
#define _DOREL_LOGGER_CURRENT_THREAD_NAME_SETTER_H_

#include <cassert>
#include <cstdint>
//
#include "../logger/Logger.h"
#include "../platform/Os.h"

namespace DorelLogger
{
/**
 * Helper class for setting current thread name to a Logger object.
 * It sets the name on c-tor and, on d-tor, clears all data the Logger keeps for the current
 *   thread (name and id).
 *
 * Usage rules:
 *  - instantiate it as a named local variable in thread's function (a temporary would clear
 *      the name immediately)
 *  - it must be destroyed on the same thread that created it
 *  - do not nest instances on the same thread: the inner one clears the outer one's name
 *  - the Logger object must outlive this object
 */
class CurrentThreadNameSetter
{
public:
  // class c-tor
  [[nodiscard]] CurrentThreadNameSetter(Logger & aLogger, std::wstring aName)
    : mLogger(aLogger)
    , mOwnerThreadId(Os::GetCurrentThreadId())
  {
    mLogger.SetCurrentThreadName(std::move(aName));
  }

  // class d-tor
  ~CurrentThreadNameSetter()
  {
    assert(mOwnerThreadId == Os::GetCurrentThreadId() &&
           "CurrentThreadNameSetter destroyed on a different thread");

    mLogger.ClearCurrentThreadData();
  }

  CurrentThreadNameSetter(const CurrentThreadNameSetter &)             = delete;
  CurrentThreadNameSetter & operator=(const CurrentThreadNameSetter &) = delete;
  CurrentThreadNameSetter(CurrentThreadNameSetter &&)                  = delete;
  CurrentThreadNameSetter & operator=(CurrentThreadNameSetter &&)      = delete;

private:
  Logger & mLogger;

  // id of the thread that created this object; used to detect destruction on another thread
  uint32_t mOwnerThreadId;

};  // class CurrentThreadNameSetter

}  // namespace DorelLogger

#endif  //_DOREL_LOGGER_CURRENT_THREAD_NAME_SETTER_H_
