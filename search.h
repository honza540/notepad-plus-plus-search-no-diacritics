#pragma once
#include <string>
#include <vector>
#include <optional>

namespace search {
struct Options { bool ignoreDiacritics = true, matchCase = false, wholeWord = false, wrap = true; };
struct Hit { size_t start, end; };
// Positions are UTF-8 byte offsets, as required by Scintilla.
std::vector<Hit> find(const std::string& text, const std::wstring& query, Options options);
std::optional<Hit> navigate(const std::vector<Hit>& hits, size_t start, size_t end, bool previous, bool wrap);
}
