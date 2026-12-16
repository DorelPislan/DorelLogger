# Changelog

All notable changes to DorelLogger are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [2.1.0] - 2026-12-16

### Added
- `WinApiFileSink::SetEncoding()`: files can be written in UTF-16LE with BOM (default, as before),
  UTF-8 or UTF-8 with BOM. Text that is not valid UTF-16 is written as U+FFFD in UTF-8.
- `StdFileSink::SetEncoding()`: files opened by the sink can be written in UTF-8 (default),
  UTF-8 with BOM or UTF-16LE with BOM (same bytes as `WinApiFileSink`). The BOM is written only
  when the file is empty. Streams returned by a custom opener are not affected.
- `SetEncoding()` must be called before the file is opened; it returns `false` afterwards.

### Security
- Format parser: a format ending inside a variable reference (e.g. `{Msg:`) read past the end
  of the format string. Such formats are now rejected.
- Format numbers (width, trim, keep) could overflow `int`; they are now limited to 9999
  (larger values are clamped and reported as format errors).
- `StdFileSink`: one character the stream could not encode stopped all later logging.
  Files opened by the sink are now written in UTF-8, and the sink recovers after a failed write.
- Narrow strings (`std::string`, `char *`, `CStringA`, source file paths) were sign-extended when
  widened, producing invalid `wchar_t` values for bytes >= 0x80.
- `CComBSTR` formatter dereferenced NULL for an empty `CComBSTR`.
- Log injection: control characters in variable values (CR/LF, other controls, Unicode line
  separators and bidirectional controls) are now escaped by default, so logged data cannot forge
  log lines. Use `SetEscapeControlChars(false)` on a sink to write values unchanged.
- `Format` objects can now be copied and moved safely (the copy no longer refers to the source's
  string).

### Changed
- `StdFileSink` writes UTF-8 (no BOM) to files it opens itself.
- Sink statistics use 64-bit counters.

### Fixed
- The `LOG_*` macros named their local logger reference `logger`, which hid a user variable with
  that name used in the message. It is now `dorelLoggerRef_`.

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

[Unreleased]: https://github.com/DorelPislan/DorelLogger/compare/v2.1.0...HEAD
[2.1.0]: https://github.com/DorelPislan/DorelLogger/compare/v2.0.0...v2.1.0
[2.0.0]: https://github.com/DorelPislan/DorelLogger/releases/tag/v2.0.0
