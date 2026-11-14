#ifndef _DOREL_LOGGER_CURRENT_THREAD_NAME_SETTER_H_
#define _DOREL_LOGGER_CURRENT_THREAD_NAME_SETTER_H_

#include "../logger/Logger.h"

namespace DorelLogger
{
/**
 * Helper class for settings current thread name to a Logger object.
 * It sets name on c-tor and resets name on d-tor
 *
 * It should be instantiated in thread's function
 */
class CurrentThreadNameSetter
{
public:
  // class c-tor
  CurrentThreadNameSetter(Logger & aLogger, std::wstring aName)
    : mLogger(aLogger)
  {
    mLogger.SetCurrentThreadName(std::move(aName));
  }

  // class d-tor
  ~CurrentThreadNameSetter() { mLogger.ClearCurrentThreadData(); }

private:
  Logger & mLogger;

};  // class CurrentThreadNameSetter

}  // namespace DorelLogger

#endif  //_DOREL_LOGGER_CURRENT_THREAD_NAME_SETTER_H_
