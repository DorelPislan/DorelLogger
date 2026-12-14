# DorelLogger
My proposal about logging in C++ 
Name is temporary and I am opened to suggestions :)

Why yet another logging library ?
Because spdlog is too complex and it does not use << for composing messages.

How to use it:
- include this header (preferably in a precompiled header):
#include "defaultUsage.h"
- before using a Logger object you need to set its sinks - destinations where it will put log messages
There are some pre-built sinks. Choose one or many or create your own.

Sample code for init:

Logger log;
auto wdsSink = std::make_unique<WindowsDebugStreamSink>();
wdsSink->SetMessageFormat(<a string that referes built-invariables>);
log.AddSink(std::move(wdsSink));

For actual logging use something like this:
log.LogMessage(ISink::MessageType::Info, SRC_POS, L"Raw message!");

Better use macros defines in LoggerMacros.h so you can write:
LOG_ERROR("Something failed with Error"  << errorCode);

In order to use macros you need to define another macro, called GET_LOGGER that return an object of type Logger.
LoggerProvider class defines this macro - if not already defined.
 


## Versioning

DorelLogger follows [Semantic Versioning](https://semver.org): `MAJOR.MINOR.PATCH`.
Breaking changes increase MAJOR, new features increase MINOR, and bug fixes increase PATCH.

Because the library is consumed as source, "breaking" means a change that stops existing user code
from compiling or changes its behavior: public class/method signatures, macro names and behavior,
message format variable syntax, or observable sink behavior.

- The current version is defined in `core/Version.h` (included by `defaultUsage.h`):
  `DOREL_LOGGER_VERSION_MAJOR`, `_MINOR`, `_PATCH`, `DOREL_LOGGER_VERSION`
  (`MAJOR * 10000 + MINOR * 100 + PATCH`), `DOREL_LOGGER_VERSION_STRING` and `DOREL_LOGGER_VERSION_WSTRING`.

  ```cpp
  #if DOREL_LOGGER_VERSION >= 20100  // 2.1.0 or newer
  ...
  #endif
  ```
- Every release is tagged `vMAJOR.MINOR.PATCH`. Pin a submodule to a release with `git checkout v2.0.0`.
- Changes are listed in [CHANGELOG.md](CHANGELOG.md).

Release steps: bump the numbers in `core/Version.h`, move the `Unreleased` entries in `CHANGELOG.md`
under the new version, commit as "Release x.y.z", then tag `vx.y.z` and push the tag.
