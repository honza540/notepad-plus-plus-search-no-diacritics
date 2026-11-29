#include "search.h"
#include <windows.h>
#include <stdexcept>
#include <algorithm>

namespace search {
namespace {
struct Text { std::wstring value; std::vector<size_t> start, end; };
bool combining(wchar_t c) { return c >= 0x300 && c <= 0x36f; }
bool word(wchar_t c) { return c == L'_' || (c >= 0xd800 && c <= 0xdfff) || IsCharAlphaNumericW(c) || combining(c); }
std::wstring normalize(std::wstring value, Options options) {
    const auto form = options.ignoreDiacritics ? NormalizationD : NormalizationC;
    int length = NormalizeString(form, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (length <= 0) throw std::runtime_error("Unicode normalization failed");
    std::wstring result(static_cast<size_t>(length), 0);
    length = NormalizeString(form, value.data(), static_cast<int>(value.size()), result.data(), length);
    if (length <= 0) throw std::runtime_error("Unicode normalization failed");
    result.resize(length);
    if (options.ignoreDiacritics)
        result.erase(std::remove_if(result.begin(), result.end(), combining), result.end());
    if (!options.matchCase && !result.empty()) {
        length = LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, result.data(), static_cast<int>(result.size()), nullptr, 0, nullptr, nullptr, 0);
        if (length <= 0) throw std::runtime_error("Unicode case mapping failed");
        std::wstring lower(static_cast<size_t>(length), 0);
        if (!LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, result.data(), static_cast<int>(result.size()), lower.data(), length, nullptr, nullptr, 0))
            throw std::runtime_error("Unicode case mapping failed");
        result = std::move(lower);
    }
    return result;
}
Text decode(const std::string& bytes, Options options) {
    Text result;
    for (size_t i = 0; i < bytes.size();) {
        size_t start = i;
        std::wstring cluster;
        do {
            unsigned char c = static_cast<unsigned char>(bytes[i]);
            int count = c < 0x80 ? 1 : c >= 0xc2 && c <= 0xdf ? 2 : c >= 0xe0 && c <= 0xef ? 3 : c >= 0xf0 && c <= 0xf4 ? 4 : 0;
            wchar_t out[2];
            int n = count && i + count <= bytes.size() ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data() + i, count, out, 2) : 0;
            if (!n) throw std::runtime_error("Invalid UTF-8 document");
            if (!cluster.empty() && !combining(out[0])) break;
            cluster.append(out, n);
            i += count;
        } while (i < bytes.size());
        auto normalized = normalize(cluster, options);
        result.value += normalized;
        result.start.insert(result.start.end(), normalized.size(), start);
        result.end.insert(result.end.end(), normalized.size(), i);
    }
    return result;
}
}
std::vector<Hit> find(const std::string& bytes, const std::wstring& query, Options options) {
    if (query.empty()) return {};
    auto q = normalize(query, options);
    if (q.empty()) return {};
    auto text = decode(bytes, options);
    std::vector<Hit> hits;
    for (size_t p = 0; (p = text.value.find(q, p)) != std::wstring::npos; p += q.size()) {
        size_t end = p + q.size();
        // Never select only part of a normalized cluster or surrogate pair.
        if ((p && text.start[p] == text.start[p - 1]) || (end < text.value.size() && text.start[end] == text.start[end - 1])) continue;
        if (options.wholeWord && ((p && word(text.value[p - 1])) || (end < text.value.size() && word(text.value[end])))) continue;
        hits.push_back({text.start[p], text.end[end - 1]});
    }
    return hits;
}
std::optional<Hit> navigate(const std::vector<Hit>& hits, size_t start, size_t end, bool previous, bool wrap) {
    if (hits.empty()) return std::nullopt;
    if (previous) {
        for (auto i = hits.rbegin(); i != hits.rend(); ++i) if (i->end <= start) return *i;
        if (wrap) return hits.back();
    } else {
        for (auto hit : hits) if (hit.start >= end) return hit;
        if (wrap) return hits.front();
    }
    return std::nullopt;
}
}
