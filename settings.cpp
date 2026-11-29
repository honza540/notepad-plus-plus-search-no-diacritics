#include "settings.h"
#include <windows.h>
#include <utility>
search::Options loadSettings(const std::wstring& path) {
    search::Options o;
    o.ignoreDiacritics = GetPrivateProfileIntW(L"Search", L"IgnoreDiacritics", 1, path.c_str()) != 0;
    o.matchCase = GetPrivateProfileIntW(L"Search", L"MatchCase", 0, path.c_str()) != 0;
    o.wholeWord = GetPrivateProfileIntW(L"Search", L"WholeWord", 0, path.c_str()) != 0;
    o.wrap = GetPrivateProfileIntW(L"Search", L"WrapAround", 1, path.c_str()) != 0;
    return o;
}
bool saveSettings(const std::wstring& path, search::Options o) {
    if (path.empty()) return false;
    bool ok = true;
    for (auto pair : {std::pair<const wchar_t*, bool>{L"IgnoreDiacritics", o.ignoreDiacritics}, {L"MatchCase", o.matchCase}, {L"WholeWord", o.wholeWord}, {L"WrapAround", o.wrap}})
        ok = (WritePrivateProfileStringW(L"Search", pair.first, pair.second ? L"1" : L"0", path.c_str()) != 0) && ok;
    return ok;
}
