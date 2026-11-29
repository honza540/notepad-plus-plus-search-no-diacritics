#pragma once
#include <windows.h>
// ABI declarations maintained independently; see docs/API.md for upstream references.
struct NppData { HWND npp, main, second; };
struct ShortcutKey { bool ctrl, alt, shift; UCHAR key; };
struct FuncItem { wchar_t name[64]; void (__cdecl *fn)(); int id; bool checked; ShortcutKey* shortcut; };
static_assert(sizeof(NppData) == 24 && sizeof(FuncItem) == 152 && sizeof(ShortcutKey) == 4, "Requires Windows x64 ABI");
constexpr UINT NPPM_GETCURRENTSCINTILLA = WM_USER + 1004;
constexpr UINT NPPM_MODELESSDIALOG = WM_USER + 1012;
constexpr UINT NPPM_GETPLUGINSCONFIGDIR = WM_USER + 1046;
constexpr UINT NPPM_ALLOCATEINDICATOR = WM_USER + 1113;
constexpr UINT NPPN_SHUTDOWN = 1009;
enum : UINT {
    SCI_GETLENGTH = 2006, SCI_GETCODEPAGE = 2137, SCI_GETTEXT = 2182,
    SCI_GETSELECTIONSTART = 2143, SCI_GETSELECTIONEND = 2145,
    SCI_SETSEL = 2160, SCI_SCROLLCARET = 2169,
    SCI_INDICSETSTYLE = 2080, SCI_INDICSETFORE = 2082, SCI_INDICSETALPHA = 2523,
    SCI_SETINDICATORCURRENT = 2500, SCI_GETINDICATORCURRENT = 2501,
    SCI_SETINDICATORVALUE = 2502, SCI_GETINDICATORVALUE = 2503,
    SCI_INDICATORFILLRANGE = 2504, SCI_INDICATORCLEARRANGE = 2505
};
