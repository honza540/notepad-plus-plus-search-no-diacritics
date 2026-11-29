# API compatibility and source review

The supplied `SearchNoDiacritics-1.0.0-source.zip` is the source of this project (SHA-256 `D82D80ED688CCACE765C1A933D98ED83F0D78C19D4DD89989FB3623FC4A3EB8F`). Its original single-file implementation was reviewed in full, along with its CMake configuration and PowerShell scripts. The existing repository MIT license is retained.

## API baseline

The interface was checked against the official Notepad++ source at commit `9d328a9ee8cf72ed6aec52a7430f9aeda1fa2a06`:

- [PluginInterface.h](https://github.com/notepad-plus-plus/notepad-plus-plus/blob/9d328a9ee8cf72ed6aec52a7430f9aeda1fa2a06/PowerEditor/src/MISC/PluginsManager/PluginInterface.h)
- [Notepad_plus_msgs.h](https://github.com/notepad-plus-plus/notepad-plus-plus/blob/9d328a9ee8cf72ed6aec52a7430f9aeda1fa2a06/PowerEditor/src/MISC/PluginsManager/Notepad_plus_msgs.h)
- [Scintilla.h](https://github.com/notepad-plus-plus/notepad-plus-plus/blob/9d328a9ee8cf72ed6aec52a7430f9aeda1fa2a06/scintilla/include/Scintilla.h)

`npp_api.h` independently declares the minimal ABI used by the original plugin; upstream GPL headers or implementation are not bundled. x64 structure sizes are checked at compilation. The six C-linkage exports use the expected calling conventions and return types. `beNotified` reads only the common leading `NMHDR` of `SCNotification`.

The plugin uses `NPPM_GETCURRENTSCINTILLA` for split views, `NPPM_MODELESSDIALOG` for keyboard routing, `NPPM_GETPLUGINSCONFIGDIR` for configuration, `NPPM_ALLOCATEINDICATOR` for conflict-free marking, and `NPPN_SHUTDOWN` for window cleanup. Scintilla positions use pointer-sized values. Windows libraries provide normalization and case mapping.

## Review findings and resolutions

| Original issue | Resolution and verification |
| --- | --- |
| C locale `iswupper` misses accented capitals | Invariant Windows case mapping and normalization; every Czech/Slovak letter tested |
| Search code tied directly to checkbox windows | Separate tested search core; UI reads options once per action |
| No persistent options | Notepad++ configuration path, INI defaults, all 16 option combinations round-tripped |
| Missing Count command | Explicit Count action and dialog integration check |
| Clear Marks blocked by empty query or non-UTF-8 document | Clear before query/encoding validation; integration regression check |
| Only precomposed accents supported | Canonical normalization with mapping back to complete original clusters |
| Malformed UTF-8 guessed by leading byte | Strict Windows UTF-8 validation; truncated, overlong, and surrogate encodings tested |
| Indicator value not preserved | RAII restores both current indicator and indicator value; integration check |
| No dialog registration or cleanup | Native resource dialog, modeless registration and shutdown unregistration tests |
| C++ exceptions could cross plugin callbacks | Callback exception boundaries report failure without unwinding into host |
| Search could allocate excessive memory | 16 MiB input limit, documented synchronous execution |
| No automated build or release validation | Release-enabled tests, MSVC x64 CI, dependency and real-host load checks |

The real-host smoke check establishes DLL loading in Notepad++ 8.9.9.1. It is not a complete manual accessibility, appearance, or interactive UX assessment. The mock-host integration test checks commands and state transitions independently. Known limits are documented in README.md.
