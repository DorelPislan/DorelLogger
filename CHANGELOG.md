# Changelog

All notable changes to DorelLogger are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [2.0.0] - 2026-12-14

First versioned release. It captures the state of the library after its development
since February 2025.

### Added
- `Logger` with multiple sinks, per-sink message format and log level.
- Stream-style (`<<`) logging macros (`LOG_ERROR`, `LOG_ERROR_FMT`, ...) in `core/LoggerMacros.h`,
  with automatic capture of the last OS error.
- Default logger provider (`core/LoggerProvider.h`), enabled by a macro.
- Sinks: `StdFileSink`, `WinApiFileSink`, `WinRtFileSink`, `WindowsDebugStreamSink`, `MsiLogSink`.
- Delayed file opening for file-based sinks (`DelayedFileOpenSupport`), with consistent
  handling of open failures.
- Custom file opener support for `StdFileSink`, `WinApiFileSink` and `WinRtFileSink`.
- Message format variables, including date/time and system messages.
- Formatters for standard, Windows and ATL types, and `DL_DEFINE_FORMATTER_SPECIALIZATION_FOR_TYPE`
  for user types.
- `ErrorCode` and `Os` platform abstractions for Windows, Linux and macOS.
- `CurrentThreadNameSetter` helper for naming the current thread in log messages.
- Version macros in `core/Version.h` (`DOREL_LOGGER_VERSION`, `DOREL_LOGGER_VERSION_STRING`, ...).

[Unreleased]: https://github.com/DorelPislan/DorelLogger/compare/v2.0.0...HEAD
[2.0.0]: https://github.com/DorelPislan/DorelLogger/releases/tag/v2.0.0
