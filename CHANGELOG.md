# Changelog

## 1.0.0

Initial public pre-release, imported from the supplied SearchNoDiacritics 1.0.0 source archive and reviewed before publication.

- Native Windows x64 Notepad++ plugin, built with C++17 and CMake.
- Bidirectional Czech and Slovak accent-insensitive literal search, including uppercase and decomposed Unicode text.
- Find Next, Previous, Count, Mark All, Clear Marks, Match Case, Whole Word, and Wrap Around.
- Correct original UTF-8 byte selections and complete Unicode cluster highlighting.
- Persistent search options in the Notepad++ plugin configuration directory.
- Registered native modeless dialog with keyboard navigation, access keys, and shutdown cleanup.
- Fixes for locale-dependent uppercase detection, empty-query mark clearing, missing counter, stale status at navigation boundaries, and indicator state preservation.
- Explicit invalid-UTF-8 handling, bounded document size, and exception containment at plugin callbacks.
- Automated search, settings, DLL, and real Notepad++ load tests; MSVC x64 CI and tagged pre-release packaging.

See README.md for documented encoding, search, size, and UI limits.
