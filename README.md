# SearchNoDiacritics

SearchNoDiacritics 1.0.0 is a native Windows x64 plugin for Notepad++ that searches Czech and Slovak text without requiring matching accents. Licensed under MIT.

For example, `kun`, `kůň`, and `kúň` find each other. Uppercase and lowercase letters follow the **Match Case** option. All Czech and Slovak accented letters are supported, including `ä`, `ĺ`, `ľ`, `ô`, and `ŕ`. Precomposed and decomposed Unicode text are supported. Document text is never modified.

## Requirements and installation

- Windows 11 x64 and Notepad++ x64. The automated host smoke test targets **Notepad++ 8.9.9.1**.
- No Python, .NET, or separately installed Visual C++ runtime is required. The release DLL uses the static MSVC runtime and Windows system libraries.

Download `SearchNoDiacritics-1.0.0-x64.zip` from [Releases](https://github.com/honza540/notepad-plus-plus-search-no-diacritics/releases). Close Notepad++, then copy the `SearchNoDiacritics` folder into its `plugins` folder. The result must be `plugins/SearchNoDiacritics/SearchNoDiacritics.dll`. Restart Notepad++.

For a local build, `install.ps1` copies the Release DLL to the standard Notepad++ installation and may require administrator access. For portable or custom installations, copy the folder manually.

## Usage

Open **Plugins > SearchNoDiacritics > Search without diacritics**. The default shortcut is **Ctrl+Alt+F**, subject to other shortcut assignments; change it in Notepad++ Shortcut Mapper.

1. Enter a literal search string in **Find what**.
2. Choose **Ignore diacritics (CZ/SK)**, **Match Case**, **Whole Word**, and **Wrap Around**.
3. Use **Find Next**, **Previous**, **Mark All**, **Clear Marks**, or **Count**. Each search reports the total number of matches in the active document.

Enter finds the next result. Escape hides the dialog. Tab and access keys navigate controls. Both editor views are supported. Mark All uses a Notepad++ allocated indicator to avoid overwriting another plugin's marks. Clear Marks works even with an empty query or an unsupported document encoding.

Options are saved immediately when changed, and on closing the dialog, in `SearchNoDiacritics.ini` inside the directory supplied by `NPPM_GETPLUGINSCONFIGDIR`. Search text and document contents are not saved. A status message reports a settings write failure.

## Search behavior and limits

- Documents must use UTF-8, with or without BOM. Convert other encodings through Notepad++ first. Invalid UTF-8 is rejected.
- Literal, non-overlapping matches in the entire active document; no regular expressions, replacement, selection-only mode, or multi-file search.
- Unicode canonical normalization handles composed and decomposed accents. Ignoring diacritics removes combining marks U+0300–U+036F after decomposition; this also handles some languages beyond Czech and Slovak. Unicode case mapping uses the invariant Windows locale.
- Whole Word treats letters, digits, underscore, and combining marks as word characters. Supplementary Unicode characters are conservatively treated as word characters. This is independent of Scintilla's configurable word-character list.
- Matches select complete original Unicode clusters using UTF-8 byte offsets. Non-overlapping results are counted equally by navigation and highlighting.
- Search runs synchronously, with a 16 MiB document limit to bound memory and UI blocking. Large documents with many matches can still pause the UI.
- Marks follow Scintilla's indicator behavior after edits. Run Mark All again to refresh matches after editing or changing search options. Clear Marks affects the active document.
- Native dialog controls use Windows styling. Custom Notepad++ dark-theme rendering is not implemented.

## Build and test

Install Visual Studio 2022 Build Tools with Desktop development with C++, Windows SDK, and CMake tools. From PowerShell:

```powershell
.\build.ps1
```

Equivalent commands:

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cpack --config build/CPackConfig.cmake -C Release -B dist
```

Outputs: `build/Release/SearchNoDiacritics.dll` and `dist/SearchNoDiacritics-1.0.0-x64.zip`. The ZIP contains the DLL, README, changelog, and MIT license inside a stable `SearchNoDiacritics` folder.

Tests cover every Czech and Slovak accented letter in both directions, case handling, decomposed Unicode and exact byte ranges, whole words, navigation boundaries, wrap, malformed UTF-8, embedded NUL, settings round trips, DLL exports, dialog actions, indicator preservation, and shutdown cleanup. Checks run in Release builds and do not rely on disabled C++ assertions.

`tests/host_smoke.ps1` downloads a checksum-pinned official portable Notepad++ and verifies that it loads the built DLL in an isolated directory. It does not modify the installed editor. See [API and review notes](docs/API.md).

## Continuous integration and releases

GitHub Actions builds with MSVC x64 on pushes to `master`, pull requests, and manual dispatches. It runs CTest, the real-host load check, dependency checks, then uploads the release ZIP as a workflow artifact.

Push a `v1.0.0` tag only after the branch build passes. Tag builds repeat validation, then publish a GitHub **pre-release** and attach the ZIP. Publishing requires the workflow's scoped `contents: write` permission. Release builds use static MSVC runtime, reproducible-build flags, and source path remapping.

## Contributing

Use focused changes and include regression tests for search behavior. Never commit editor settings, generated artifacts, personal paths, document contents, or credentials. Report issues at [GitHub Issues](https://github.com/honza540/notepad-plus-plus-search-no-diacritics/issues).
