#include "npp_api.h"
#include <string>
#include <iostream>
#include <cstring>
#include <stdexcept>
#define CHECK(x) do { ++checks; if (!(x)) throw std::runtime_error("Failed: " #x); } while (0)
namespace {
std::string text = u8"kůň kun KŮŇ";
std::wstring config;
int view = 0, codepage = CP_UTF8, marked = 0, current = 3, value = 42, registered = 0;
size_t start = 0, end = 0;
HWND host{};
LRESULT CALLBACK mock(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (h == host) switch (m) {
    case NPPM_GETCURRENTSCINTILLA: *reinterpret_cast<int*>(l) = view; return TRUE;
    case NPPM_GETPLUGINSCONFIGDIR:
        if (!l) return config.size();
        if (w <= config.size()) return FALSE;
        wcscpy_s(reinterpret_cast<wchar_t*>(l), w, config.c_str()); return TRUE;
    case NPPM_MODELESSDIALOG: registered += w == 0 ? 1 : -1; return l;
    case NPPM_ALLOCATEINDICATOR: *reinterpret_cast<int*>(l) = 12; return TRUE;
    default: return DefWindowProcW(h, m, w, l);
    }
    switch (m) {
    case SCI_GETLENGTH: return text.size();
    case SCI_GETCODEPAGE: return codepage;
    case SCI_GETTEXT: memcpy(reinterpret_cast<void*>(l), text.c_str(), text.size() + 1); return text.size();
    case SCI_GETSELECTIONSTART: return start;
    case SCI_GETSELECTIONEND: return end;
    case SCI_SETSEL: start = w; end = l; return 0;
    case SCI_GETINDICATORCURRENT: return current;
    case SCI_SETINDICATORCURRENT: current = static_cast<int>(w); return 0;
    case SCI_GETINDICATORVALUE: return value;
    case SCI_SETINDICATORVALUE: value = static_cast<int>(w); return 0;
    case SCI_INDICATORCLEARRANGE: marked = 0; return 0;
    case SCI_INDICATORFILLRANGE: ++marked; return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}
int main(int argc, char** argv) {
    int checks = 0;
    try {
        CHECK(argc == 2);
        wchar_t temp[MAX_PATH]; CHECK(GetTempPathW(MAX_PATH, temp));
        config = std::wstring(temp) + L"SearchNoDiacritics-test-" + std::to_wstring(GetCurrentProcessId());
        CHECK(CreateDirectoryW(config.c_str(), nullptr));
        WNDCLASSW wc{}; wc.lpfnWndProc = mock; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"SearchNoDiacriticsMock";
        CHECK(RegisterClassW(&wc));
        host = CreateWindowW(wc.lpszClassName, L"", 0, 0, 0, 0, 0, nullptr, nullptr, wc.hInstance, nullptr);
        CHECK(host);
        HMODULE module = LoadLibraryA(argv[1]); CHECK(module);
        for (auto name : {"setInfo", "getName", "getFuncsArray", "beNotified", "messageProc", "isUnicode"}) CHECK(GetProcAddress(module, name));
        auto setInfo = reinterpret_cast<void (__cdecl*)(NppData)>(GetProcAddress(module, "setInfo"));
        auto functions = reinterpret_cast<FuncItem* (__cdecl*)(int*)>(GetProcAddress(module, "getFuncsArray"));
        auto notify = reinterpret_cast<void (__cdecl*)(void*)>(GetProcAddress(module, "beNotified"));
        HWND editor = CreateWindowW(wc.lpszClassName, L"", 0, 0, 0, 0, 0, nullptr, nullptr, wc.hInstance, nullptr);
        CHECK(editor);
        setInfo({host, editor, editor});
        int count = 0; auto items = functions(&count); CHECK(count == 1 && items && items[0].fn);
        items[0].fn();
        HWND dialog = FindWindowW(L"#32770", L"SearchNoDiacritics 1.0.0"); CHECK(dialog && registered == 1);
        SetDlgItemTextW(dialog, 100, L"kun");
        SendMessageW(dialog, WM_COMMAND, 101, 0); CHECK(start == 0 && end == 5);
        SendMessageW(dialog, WM_COMMAND, 101, 0); CHECK(start == 6 && end == 9);
        view = 1;
        SendMessageW(dialog, WM_COMMAND, 103, 0); CHECK(marked == 3 && current == 3 && value == 42);
        wchar_t status[128];
        SendMessageW(dialog, WM_COMMAND, 109, 0); GetDlgItemTextW(dialog, 110, status, 128); CHECK(std::wstring(status) == L"3 matches");
        SetDlgItemTextW(dialog, 100, L""); codepage = 0;
        SendMessageW(dialog, WM_COMMAND, 104, 0); CHECK(marked == 0 && current == 3 && value == 42);
        SendMessageW(dialog, WM_COMMAND, IDCANCEL, 0); CHECK(!IsWindowVisible(dialog));
        CHECK(GetFileAttributesW((config + L"\\SearchNoDiacritics.ini").c_str()) != INVALID_FILE_ATTRIBUTES);
        NMHDR notification{}; notification.code = NPPN_SHUTDOWN; notify(&notification);
        CHECK(!IsWindow(dialog) && registered == 0);
        CHECK(FreeLibrary(module)); DestroyWindow(editor); DestroyWindow(host);
        DeleteFileW((config + L"\\SearchNoDiacritics.ini").c_str()); RemoveDirectoryW(config.c_str());
        std::cout << checks << " plugin checks passed\n"; return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
