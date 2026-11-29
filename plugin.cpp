#include "npp_api.h"
#include "search.h"
#include "settings.h"
#include <exception>
#include <stdexcept>

namespace {
NppData npp{};
HINSTANCE instance{};
HWND dialog{};
int indicator = -1;
std::wstring settingsPath;
ShortcutKey shortcut{true, true, false, 'F'};
LRESULT sci(HWND h, UINT m, WPARAM w = 0, LPARAM l = 0) { return SendMessageW(h, m, w, l); }
HWND editor() {
    int view = 0;
    SendMessageW(npp.npp, NPPM_GETCURRENTSCINTILLA, 0, reinterpret_cast<LPARAM>(&view));
    return view == 1 ? npp.second : npp.main;
}
void status(const std::wstring& text) { SetDlgItemTextW(dialog, 110, text.c_str()); }
search::Options options() {
    return {IsDlgButtonChecked(dialog, 105) == BST_CHECKED, IsDlgButtonChecked(dialog, 106) == BST_CHECKED,
            IsDlgButtonChecked(dialog, 107) == BST_CHECKED, IsDlgButtonChecked(dialog, 108) == BST_CHECKED};
}
void persist() {
    if (!saveSettings(settingsPath, options())) status(L"Could not save settings.");
}
struct IndicatorState {
    HWND h;
    LRESULT current, value;
    explicit IndicatorState(HWND editor) : h(editor), current(sci(h, SCI_GETINDICATORCURRENT)), value(sci(h, SCI_GETINDICATORVALUE)) {
        sci(h, SCI_SETINDICATORCURRENT, indicator);
        sci(h, SCI_SETINDICATORVALUE, 1);
    }
    ~IndicatorState() { sci(h, SCI_SETINDICATORCURRENT, current); sci(h, SCI_SETINDICATORVALUE, value); }
};
void run(int action) {
    HWND h = editor();
    auto length = sci(h, SCI_GETLENGTH);
    if (action == 104) {
        if (indicator >= 0) { IndicatorState guard(h); sci(h, SCI_INDICATORCLEARRANGE, 0, length); }
        status(L"Marks cleared.");
        return;
    }
    if (sci(h, SCI_GETCODEPAGE) != CP_UTF8) { status(L"Convert the document to UTF-8 first."); return; }
    if (length < 0 || length > 16 * 1024 * 1024) { status(L"Document limit: 16 MiB."); return; }
    int queryLength = GetWindowTextLengthW(GetDlgItem(dialog, 100));
    std::wstring query(static_cast<size_t>(queryLength) + 1, 0);
    GetDlgItemTextW(dialog, 100, query.data(), queryLength + 1);
    query.resize(queryLength);
    if (query.empty()) { status(L"Enter search text."); return; }
    std::string bytes(static_cast<size_t>(length) + 1, 0);
    sci(h, SCI_GETTEXT, bytes.size(), reinterpret_cast<LPARAM>(bytes.data()));
    bytes.resize(length);
    auto o = options();
    auto hits = search::find(bytes, query, o);
    std::wstring message = std::to_wstring(hits.size()) + L" matches";
    if (action == 103) {
        if (indicator < 0 && !SendMessageW(npp.npp, NPPM_ALLOCATEINDICATOR, 1, reinterpret_cast<LPARAM>(&indicator))) indicator = -1;
        if (indicator < 0) { status(L"Indicator allocation failed."); return; }
        IndicatorState guard(h);
        sci(h, SCI_INDICATORCLEARRANGE, 0, length);
        sci(h, SCI_INDICSETSTYLE, indicator, 7);
        sci(h, SCI_INDICSETFORE, indicator, RGB(255, 180, 0));
        sci(h, SCI_INDICSETALPHA, indicator, 90);
        for (auto hit : hits) sci(h, SCI_INDICATORFILLRANGE, hit.start, hit.end - hit.start);
    } else if (action != 109) {
        auto hit = search::navigate(hits, sci(h, SCI_GETSELECTIONSTART), sci(h, SCI_GETSELECTIONEND), action == 102, o.wrap);
        if (hit) {
            sci(h, SCI_SETSEL, hit->start, hit->end);
            sci(h, SCI_SCROLLCARET);
        } else if (!hits.empty()) message += L"; no more in this direction";
    }
    status(message);
}
INT_PTR CALLBACK procedure(HWND h, UINT m, WPARAM w, LPARAM) {
    try {
        if (m == WM_INITDIALOG) { dialog = h; return TRUE; }
        if (m == WM_COMMAND) {
            int id = LOWORD(w);
            if (id == IDCANCEL) { persist(); ShowWindow(h, SW_HIDE); return TRUE; }
            if ((id >= 101 && id <= 104) || id == 109 || id == IDOK) { run(id == IDOK ? 101 : id); return TRUE; }
            if (id >= 105 && id <= 108 && HIWORD(w) == BN_CLICKED) { persist(); return TRUE; }
        }
        if (m == WM_CLOSE) { persist(); ShowWindow(h, SW_HIDE); return TRUE; }
    } catch (const std::exception&) { status(L"Search failed: invalid Unicode or insufficient memory."); }
    catch (...) { status(L"Search failed."); }
    return FALSE;
}
void __cdecl show() {
    try {
        if (!dialog) {
            auto length = SendMessageW(npp.npp, NPPM_GETPLUGINSCONFIGDIR, 0, 0);
            if (length > 0 && length < 32768) {
                std::wstring path(static_cast<size_t>(length) + 1, 0);
                if (SendMessageW(npp.npp, NPPM_GETPLUGINSCONFIGDIR, path.size(), reinterpret_cast<LPARAM>(path.data()))) {
                    path.resize(length);
                    CreateDirectoryW(path.c_str(), nullptr);
                    settingsPath = path + L"\\SearchNoDiacritics.ini";
                }
            }
            dialog = CreateDialogParamW(instance, MAKEINTRESOURCEW(1), npp.npp, procedure, 0);
            if (!dialog) throw std::runtime_error("Dialog creation failed");
            SendMessageW(npp.npp, NPPM_MODELESSDIALOG, 0, reinterpret_cast<LPARAM>(dialog));
            auto o = settingsPath.empty() ? search::Options{} : loadSettings(settingsPath);
            CheckDlgButton(dialog, 105, o.ignoreDiacritics ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(dialog, 106, o.matchCase ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(dialog, 107, o.wholeWord ? BST_CHECKED : BST_UNCHECKED);
            CheckDlgButton(dialog, 108, o.wrap ? BST_CHECKED : BST_UNCHECKED);
            if (settingsPath.empty()) status(L"Settings directory unavailable.");
        }
        ShowWindow(dialog, SW_SHOW);
        SetForegroundWindow(dialog);
        SetFocus(GetDlgItem(dialog, 100));
    } catch (...) { MessageBoxW(npp.npp, L"Could not open search dialog.", L"SearchNoDiacritics", MB_OK | MB_ICONERROR); }
}
FuncItem functions[] = {{L"Search without diacritics", show, 0, false, &shortcut}};
}
extern "C" {
__declspec(dllexport) void __cdecl setInfo(NppData data) { npp = data; }
__declspec(dllexport) const wchar_t* __cdecl getName() { return L"SearchNoDiacritics"; }
__declspec(dllexport) FuncItem* __cdecl getFuncsArray(int* count) { if (count) *count = 1; return functions; }
__declspec(dllexport) void __cdecl beNotified(void* notification) {
    if (notification && static_cast<NMHDR*>(notification)->code == NPPN_SHUTDOWN && dialog) {
        SendMessageW(npp.npp, NPPM_MODELESSDIALOG, 1, reinterpret_cast<LPARAM>(dialog));
        DestroyWindow(dialog);
        dialog = nullptr;
    }
}
__declspec(dllexport) LRESULT __cdecl messageProc(UINT, WPARAM, LPARAM) { return TRUE; }
__declspec(dllexport) BOOL __cdecl isUnicode() { return TRUE; }
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) { instance = h; DisableThreadLibraryCalls(h); }
    return TRUE;
}
