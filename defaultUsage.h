#ifndef _DOREL_LOGGER_DEFAULT_USAGE_H_
#define _DOREL_LOGGER_DEFAULT_USAGE_H_

// clang-format off

#include "formatters/StdTypes.h"

#ifdef _WIN32
#include "formatters/WindowsSpecific.h"
#include "formatters/AtlSpecific.h"
#endif

#include "core/Version.h"
#include "core/LoggerProvider.h"
#include "core/LoggerMacros.h"

#include "utils/LoggingUtilities.h"

// clang-format on

#endif  // _DOREL_LOGGER_DEFAULT_USAGE_H_
