#pragma once

#ifndef _DOREL_LOGGER_DELAYED_FILE_OPEN_SUPPORT_H_
#define _DOREL_LOGGER_DELAYED_FILE_OPEN_SUPPORT_H_

#include <functional>
#include <memory>
#include <tuple>

namespace DorelLogger
{

/**
 * Helper for sinks that open their file only when the first message is logged.
 *
 * One open attempt is made per registration: whether the open function returns
 * false or throws, the registration is dropped and a new one may be made.
 *
 * Not thread-safe: calls must be serialized by the caller. Logger does this,
 * since it calls its sinks while holding its own lock.
 *
 * Not copyable or movable: the functions usually capture the owning sink's 'this'.
 */
class DelayedFileOpenSupport
{
public:
  using FileIsOpenFunction = std::function<bool()>;
  using OpenFileFunction   = std::function<bool()>;

  DelayedFileOpenSupport() = default;

  DelayedFileOpenSupport(const DelayedFileOpenSupport &)             = delete;
  DelayedFileOpenSupport & operator=(const DelayedFileOpenSupport &) = delete;
  DelayedFileOpenSupport(DelayedFileOpenSupport &&)                  = delete;
  DelayedFileOpenSupport & operator=(DelayedFileOpenSupport &&)      = delete;

  // Registers the functions used to open the file at first use.
  // Returns false if a function is empty, the file is already open
  // or an open is already pending.
  bool PrepareDelayedFileOpen(FileIsOpenFunction aFileIsOpenFcn, OpenFileFunction aOpenFileFcn);

  // Runs the pending open, if any. Returns true if the file is open after the call.
  bool OpenFileDelayed();

private:
  using DelayOpenParams = std::tuple<FileIsOpenFunction, OpenFileFunction>;

  std::unique_ptr<DelayOpenParams> mDelayOpenParams;  // null when no open is pending
};

};  // namespace DorelLogger

#endif  //_DOREL_LOGGER_DELAYED_FILE_OPEN_SUPPORT_H_
