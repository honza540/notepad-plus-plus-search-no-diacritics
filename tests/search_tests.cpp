#include "search.h"
#include "settings.h"
#include <windows.h>
#include <iostream>
#include <stdexcept>
#define CHECK(x) do { ++checks; if (!(x)) throw std::runtime_error("Failed: " #x); } while (0)
int main() {
    int checks = 0;
    try {
        search::Options o;
        std::wstring lower = L"áäčďéěíĺľňóôŕřšťúůýž";
        std::wstring upper = L"ÁÄČĎÉĚÍĹĽŇÓÔŔŘŠŤÚŮÝŽ";
        std::wstring plain = L"aacdeeillnoorrstuuyz";
        auto utf8 = [](const std::wstring& w) {
            int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
            std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr); return s;
        };
        CHECK(lower.size() == plain.size());
        for (size_t i = 0; i < lower.size(); ++i) {
            auto l = std::wstring(1, lower[i]), u = std::wstring(1, upper[i]), p = std::wstring(1, plain[i]);
            CHECK(search::find(utf8(l), p, o).size() == 1);
            CHECK(search::find(utf8(p), l, o).size() == 1);
            CHECK(search::find(utf8(u), p, o).size() == 1);
            CHECK(search::find(utf8(p), u, o).size() == 1);
            o.matchCase = true;
            CHECK(search::find(utf8(u), p, o).empty());
            CHECK(search::find(utf8(l), p, o).size() == 1);
            o.matchCase = false;
        }
        CHECK(search::find(u8"😀 kůň kúň KŮŇ", L"kun", o).size() == 3);
        auto h = search::find(u8"😀 ku\u030an\u030c!", L"kůň", o);
        CHECK(h.size() == 1 && h[0].start == 5 && h[0].end == 12);
        o.ignoreDiacritics = false;
        CHECK(search::find(u8"kůň kun", L"kun", o).size() == 1);
        CHECK(search::find(u8"ku\u030an\u030c", L"kůň", o).size() == 1);
        o.ignoreDiacritics = true; o.wholeWord = true;
        CHECK(search::find(u8"kůň kůň_ xkůň kůň2 kůňá (kůň)", L"kun", o).size() == 2);
        o.wholeWord = false;
        CHECK(search::find("aaaa", L"aa", o).size() == 2);
        CHECK(search::find("abc", L"", o).empty());
        CHECK(search::find("abc", L"\u0301", o).empty());
        CHECK(search::find(std::string("a\0a", 3), L"a", o).size() == 2);
        CHECK(search::find(u8"😀", L"\U0001f600", o).size() == 1);
        for (auto invalid : {std::string("\xc0\xaf", 2), std::string("\xf0\x9f", 2), std::string("\xed\xa0\x80", 3)}) {
            bool threw = false; try { search::find(invalid, L"a", o); } catch (const std::runtime_error&) { threw = true; } CHECK(threw);
        }
        std::vector<search::Hit> hits{{1, 3}, {5, 7}};
        CHECK(search::navigate(hits, 0, 0, false, false)->start == 1);
        CHECK(search::navigate(hits, 1, 3, false, false)->start == 5);
        CHECK(!search::navigate(hits, 5, 7, false, false));
        CHECK(search::navigate(hits, 5, 7, false, true)->start == 1);
        CHECK(search::navigate(hits, 5, 7, true, false)->start == 1);
        CHECK(!search::navigate(hits, 1, 3, true, false));
        CHECK(search::navigate(hits, 1, 3, true, true)->start == 5);
        CHECK(!search::navigate({}, 0, 0, false, true));
        wchar_t temp[MAX_PATH], file[MAX_PATH];
        CHECK(GetTempPathW(MAX_PATH, temp) != 0);
        CHECK(GetTempFileNameW(temp, L"snd", 0, file) != 0);
        auto defaults = loadSettings(file);
        CHECK(defaults.ignoreDiacritics && defaults.wrap && !defaults.matchCase && !defaults.wholeWord);
        for (int mask = 0; mask < 16; ++mask) {
            o = {bool(mask & 1), bool(mask & 2), bool(mask & 4), bool(mask & 8)};
            CHECK(saveSettings(file, o));
            auto actual = loadSettings(file);
            CHECK(actual.ignoreDiacritics == o.ignoreDiacritics && actual.matchCase == o.matchCase && actual.wholeWord == o.wholeWord && actual.wrap == o.wrap);
        }
        CHECK(!saveSettings(L"", o));
        CHECK(DeleteFileW(file));
        std::cout << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
