#define IDI_ICON1 101
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>

#include <string>
#include <vector>
#include <cstdlib>
#include <cwchar>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")

struct Profile {
    int width = 1920;
    int height = 1080;
    UINT modifiers = 0;
    UINT key = 0;
    bool registered = false;
};

std::vector<Profile> profiles;

HWND hMain = nullptr;
HWND hList = nullptr;
HWND hWidth = nullptr;
HWND hHeight = nullptr;
HWND hStatus = nullptr;


NOTIFYICONDATAW trayIcon{};

std::wstring iniPath;
bool capturingHotkey = false;

const wchar_t CLASS_NAME[] = L"ResolutionSwitcherWindow";
const wchar_t APP_TITLE[] = L"Resolution Switcher";

const int ID_LIST = 101;
const int ID_WIDTH = 102;
const int ID_HEIGHT = 103;
const int ID_ADD = 104;
const int ID_REMOVE = 105;
const int ID_APPLY = 106;
const int ID_HOTKEY = 107;

const int ID_TRAY_OPEN = 201;
const int ID_TRAY_EXIT = 202;

const int HOTKEY_ID_BASE = 1000;
const int MAX_PROFILES = 100;

const UINT WM_TRAYICON = WM_APP + 1;

// --------------------------------------------------
// STATUS AND SETTINGS
// --------------------------------------------------

void SetStatus(const std::wstring& message) {
    if (hStatus)
        SetWindowTextW(hStatus, message.c_str());
}

std::wstring GetExeDirectory() {
    wchar_t path[MAX_PATH]{};

    GetModuleFileNameW(nullptr, path, MAX_PATH);

    std::wstring result(path);
    size_t slash = result.find_last_of(L"\\/");

    if (slash != std::wstring::npos)
        result.resize(slash + 1);

    return result;
}

void InitializeIniPath() {
    iniPath = GetExeDirectory() + L"settings.ini";
}

// --------------------------------------------------
// HOTKEY DISPLAY
// --------------------------------------------------

std::wstring KeyName(UINT key) {
    if (key >= 'A' && key <= 'Z')
        return std::wstring(1, (wchar_t)key);

    if (key >= '0' && key <= '9')
        return std::wstring(1, (wchar_t)key);

    if (key >= VK_F1 && key <= VK_F24)
        return L"F" + std::to_wstring(key - VK_F1 + 1);

    switch (key) {
    case VK_SPACE: return L"Space";
    case VK_TAB: return L"Tab";
    case VK_RETURN: return L"Enter";
    case VK_BACK: return L"Backspace";
    case VK_INSERT: return L"Insert";
    case VK_DELETE: return L"Delete";
    case VK_HOME: return L"Home";
    case VK_END: return L"End";
    case VK_PRIOR: return L"Page Up";
    case VK_NEXT: return L"Page Down";
    case VK_UP: return L"Up";
    case VK_DOWN: return L"Down";
    case VK_LEFT: return L"Left";
    case VK_RIGHT: return L"Right";
    case VK_OEM_1: return L";";
    case VK_OEM_PLUS: return L"=";
    case VK_OEM_COMMA: return L",";
    case VK_OEM_MINUS: return L"-";
    case VK_OEM_PERIOD: return L".";
    case VK_OEM_2: return L"/";
    case VK_OEM_3: return L"`";
    case VK_OEM_4: return L"[";
    case VK_OEM_5: return L"\\";
    case VK_OEM_6: return L"]";
    case VK_OEM_7: return L"'";

    default: {
        UINT scan = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
        LONG keyData = (LONG)(scan << 16);

        wchar_t name[64]{};

        if (GetKeyNameTextW(keyData, name, 64) > 0)
            return name;

        return L"Key " + std::to_wstring(key);
    }
    }
}

std::wstring HotkeyName(const Profile& p) {
    if (!p.key)
        return L"No hotkey";

    std::wstring result;

    if (p.modifiers & MOD_CONTROL) result += L"Ctrl + ";
    if (p.modifiers & MOD_ALT) result += L"Alt + ";
    if (p.modifiers & MOD_SHIFT) result += L"Shift + ";
    if (p.modifiers & MOD_WIN) result += L"Win + ";

    result += KeyName(p.key);

    return result;
}

// --------------------------------------------------
// SAVE AND LOAD SETTINGS
// --------------------------------------------------

void SaveSettings() {
    if (iniPath.empty())
        return;

    WritePrivateProfileStringW(
        L"Settings",
        L"Count",
        std::to_wstring(profiles.size()).c_str(),
        iniPath.c_str()
    );

    for (size_t i = 0; i < profiles.size(); ++i) {
        std::wstring section = L"Profile" + std::to_wstring(i);

        WritePrivateProfileStringW(
            section.c_str(), L"Width",
            std::to_wstring(profiles[i].width).c_str(),
            iniPath.c_str()
        );

        WritePrivateProfileStringW(
            section.c_str(), L"Height",
            std::to_wstring(profiles[i].height).c_str(),
            iniPath.c_str()
        );

        WritePrivateProfileStringW(
            section.c_str(), L"Modifiers",
            std::to_wstring(profiles[i].modifiers).c_str(),
            iniPath.c_str()
        );

        WritePrivateProfileStringW(
            section.c_str(), L"Key",
            std::to_wstring(profiles[i].key).c_str(),
            iniPath.c_str()
        );
    }
}

void LoadSettings() {
    profiles.clear();

    int count = GetPrivateProfileIntW(
        L"Settings", L"Count", -1, iniPath.c_str()
    );

    if (count < 0) {
        // Default profiles.
        profiles.push_back({
            1568, 1080, MOD_CONTROL | MOD_ALT, VK_F5, false
        });

        profiles.push_back({
            1440, 1080, MOD_CONTROL | MOD_ALT, VK_F6, false
        });

        profiles.push_back({
            1280, 1080, MOD_CONTROL | MOD_ALT, VK_F7, false
        });

        profiles.push_back({
            1080, 1080, MOD_CONTROL | MOD_ALT, VK_F9, false
        });

        SaveSettings();
        return;
    }

    if (count > MAX_PROFILES)
        count = MAX_PROFILES;

    for (int i = 0; i < count; ++i) {
        std::wstring section = L"Profile" + std::to_wstring(i);

        Profile p;

        p.width = GetPrivateProfileIntW(
            section.c_str(), L"Width", 1920, iniPath.c_str()
        );

        p.height = GetPrivateProfileIntW(
            section.c_str(), L"Height", 1080, iniPath.c_str()
        );

        p.modifiers = (UINT)GetPrivateProfileIntW(
            section.c_str(), L"Modifiers", 0, iniPath.c_str()
        );

        p.key = (UINT)GetPrivateProfileIntW(
            section.c_str(), L"Key", 0, iniPath.c_str()
        );

        p.registered = false;

        profiles.push_back(p);
    }
}

// --------------------------------------------------
// PROFILE LIST
// --------------------------------------------------

void RefreshList(int selectIndex = -1) {
    if (!hList)
        return;

    SendMessageW(hList, LB_RESETCONTENT, 0, 0);

    for (const auto& p : profiles) {
        std::wstring item =
            std::to_wstring(p.width) + L" x " +
            std::to_wstring(p.height) + L"   [" +
            HotkeyName(p) + L"]";

        SendMessageW(
            hList,
            LB_ADDSTRING,
            0,
            (LPARAM)item.c_str()
        );
    }

    if (!profiles.empty()) {
        if (selectIndex < 0 ||
            selectIndex >= (int)profiles.size()) {
            selectIndex = 0;
        }

        SendMessageW(
            hList,
            LB_SETCURSEL,
            selectIndex,
            0
        );
    }
}

// --------------------------------------------------
// REGISTER HOTKEYS
// --------------------------------------------------

bool RegisterProfileHotkeys() {
    if (!hMain)
        return false;

    for (int i = 0; i < MAX_PROFILES; ++i)
        UnregisterHotKey(hMain, HOTKEY_ID_BASE + i);

    for (auto& p : profiles)
        p.registered = false;

    bool allRegistered = true;

    for (size_t i = 0; i < profiles.size(); ++i) {
        Profile& p = profiles[i];

        if (!p.key)
            continue;

        bool duplicate = false;

        for (size_t j = 0; j < i; ++j) {
            if (profiles[j].key == p.key &&
                profiles[j].modifiers == p.modifiers) {
                duplicate = true;
                break;
            }
        }

        if (duplicate) {
            allRegistered = false;
            continue;
        }

        p.registered = RegisterHotKey(
            hMain,
            HOTKEY_ID_BASE + (int)i,
            p.modifiers | MOD_NOREPEAT,
            p.key
        ) != FALSE;

        if (!p.registered)
            allRegistered = false;
    }

    return allRegistered;
}

// --------------------------------------------------
// APPLY RESOLUTION
// --------------------------------------------------

void ApplyResolution(int index) {
    if (index < 0 || index >= (int)profiles.size())
        return;

    DEVMODEW dm{};
    dm.dmSize = sizeof(dm);

    if (!EnumDisplaySettingsW(
        nullptr, ENUM_CURRENT_SETTINGS, &dm
    )) {
        SetStatus(L"Could not read current display settings.");
        return;
    }

    dm.dmPelsWidth = (DWORD)profiles[index].width;
    dm.dmPelsHeight = (DWORD)profiles[index].height;

    dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;

    LONG test = ChangeDisplaySettingsW(&dm, CDS_TEST);

    if (test != DISP_CHANGE_SUCCESSFUL) {
        SetStatus(L"Windows does not support this resolution.");
        return;
    }

    LONG result = ChangeDisplaySettingsW(&dm, 0);

    if (result == DISP_CHANGE_SUCCESSFUL) {
        SetStatus(
            L"Applied " +
            std::to_wstring(profiles[index].width) +
            L" x " +
            std::to_wstring(profiles[index].height)
        );
    }
    else {
        SetStatus(L"Could not apply this resolution.");
    }
}

// --------------------------------------------------
// HOTKEY CAPTURE
// --------------------------------------------------

void CaptureKey(UINT key) {
    if (key == VK_ESCAPE) {
        capturingHotkey = false;
        SetStatus(L"Hotkey assignment cancelled.");
        return;
    }

    // Modifier keys cannot be assigned by themselves.
    if (key == VK_CONTROL || key == VK_LCONTROL ||
        key == VK_RCONTROL ||
        key == VK_MENU || key == VK_LMENU ||
        key == VK_RMENU ||
        key == VK_SHIFT || key == VK_LSHIFT ||
        key == VK_RSHIFT ||
        key == VK_LWIN || key == VK_RWIN) {
        return;
    }

    UINT modifiers = 0;

    if (GetAsyncKeyState(VK_CONTROL) & 0x8000)
        modifiers |= MOD_CONTROL;

    if (GetAsyncKeyState(VK_MENU) & 0x8000)
        modifiers |= MOD_ALT;

    if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
        modifiers |= MOD_SHIFT;

    if ((GetAsyncKeyState(VK_LWIN) & 0x8000) ||
        (GetAsyncKeyState(VK_RWIN) & 0x8000)) {
        modifiers |= MOD_WIN;
    }

    int index = (int)SendMessageW(
        hList, LB_GETCURSEL, 0, 0
    );

    if (index < 0 || index >= (int)profiles.size()) {
        capturingHotkey = false;
        SetStatus(L"Select a profile first.");
        return;
    }

    for (size_t i = 0; i < profiles.size(); ++i) {
        if ((int)i != index &&
            profiles[i].key == key &&
            profiles[i].modifiers == modifiers) {
            SetStatus(L"That shortcut is already assigned.");
            return;
        }
    }

    profiles[index].key = key;
    profiles[index].modifiers = modifiers;

    capturingHotkey = false;

    RegisterProfileHotkeys();

    SaveSettings();
    RefreshList(index);

    if (profiles[index].registered) {
        SetStatus(
            L"Hotkey saved: " + HotkeyName(profiles[index])
        );
    }
    else {
        SetStatus(
            L"Saved, but Windows could not register that key. Try another key."
        );
    }
}

void StartHotkeyCapture() {
    int index = (int)SendMessageW(
        hList, LB_GETCURSEL, 0, 0
    );

    if (index < 0 || index >= (int)profiles.size()) {
        SetStatus(L"Select a profile first.");
        return;
    }

    capturingHotkey = true;

    SetStatus(L"Press any key (Esc cancels)...");

    SetFocus(hMain);
}

// --------------------------------------------------
// ADD AND REMOVE PROFILES
// --------------------------------------------------

void AddProfile() {
    if (profiles.size() >= MAX_PROFILES) {
        SetStatus(L"You can add up to 100 profiles.");
        return;
    }

    wchar_t widthText[32]{};
    wchar_t heightText[32]{};

    GetWindowTextW(hWidth, widthText, 32);
    GetWindowTextW(hHeight, heightText, 32);

    wchar_t* widthEnd = nullptr;
    wchar_t* heightEnd = nullptr;

    long width = std::wcstol(widthText, &widthEnd, 10);
    long height = std::wcstol(heightText, &heightEnd, 10);

    if (widthEnd == widthText ||
        heightEnd == heightText ||
        *widthEnd != L'\0' ||
        *heightEnd != L'\0' ||
        width < 320 || width > 7680 ||
        height < 200 || height > 4320) {
        SetStatus(L"Enter a valid width and height.");
        return;
    }

    Profile p;

    p.width = (int)width;
    p.height = (int)height;
    p.key = 0;
    p.modifiers = 0;
    p.registered = false;

    profiles.push_back(p);

    SaveSettings();

    RefreshList((int)profiles.size() - 1);

    SetStatus(L"Resolution profile added.");
}

void RemoveProfile() {
    int index = (int)SendMessageW(
        hList, LB_GETCURSEL, 0, 0
    );

    if (index < 0 || index >= (int)profiles.size()) {
        SetStatus(L"Select a profile first.");
        return;
    }

    profiles.erase(profiles.begin() + index);

    RegisterProfileHotkeys();

    SaveSettings();

    int newIndex = profiles.empty()
        ? -1
        : (index >= (int)profiles.size()
            ? (int)profiles.size() - 1
            : index);

    RefreshList(newIndex);

    SetStatus(L"Profile removed.");
}

// --------------------------------------------------
// SYSTEM TRAY
// --------------------------------------------------

void AddTrayIcon(HWND hwnd) {
    trayIcon = {};

    trayIcon.cbSize = sizeof(NOTIFYICONDATAW);
    trayIcon.hWnd = hwnd;
    trayIcon.uID = 1;

    trayIcon.uFlags =
        NIF_ICON | NIF_MESSAGE | NIF_TIP;

    trayIcon.uCallbackMessage = WM_TRAYICON;

    trayIcon.hIcon = (HICON)LoadImageW(
        GetModuleHandleW(nullptr),
        MAKEINTRESOURCEW(IDI_ICON1),
        IMAGE_ICON,
        32,
        32,
        LR_DEFAULTCOLOR
    );

    if (!trayIcon.hIcon) {
        trayIcon.hIcon = LoadIconW(
            nullptr,
            MAKEINTRESOURCEW(32512)
        );
    }

    lstrcpynW(
        trayIcon.szTip,
        L"SwiftRes",
        ARRAYSIZE(trayIcon.szTip)
    );

    if (!Shell_NotifyIconW(NIM_ADD, &trayIcon)) {
        SetStatus(L"Could not create system tray icon.");
    }
}


void RemoveTrayIcon() {
    Shell_NotifyIconW(NIM_DELETE, &trayIcon);
}

void OpenMainWindow(HWND hwnd) {
    ShowWindow(hwnd, SW_SHOW);
    ShowWindow(hwnd, SW_RESTORE);

    SetForegroundWindow(hwnd);
}

void ShowTrayMenu(HWND hwnd) {
    POINT pt{};

    GetCursorPos(&pt);

    HMENU menu = CreatePopupMenu();

    if (!menu)
        return;

    AppendMenuW(
        menu, MF_STRING, ID_TRAY_OPEN, L"Open"
    );

    AppendMenuW(
        menu, MF_SEPARATOR, 0, nullptr
    );

    AppendMenuW(
        menu, MF_STRING, ID_TRAY_EXIT, L"Exit"
    );

    SetForegroundWindow(hwnd);

    // Return the selected menu command directly.
    UINT command = TrackPopupMenu(
        menu,
        TPM_RIGHTBUTTON | TPM_RETURNCMD,
        pt.x,
        pt.y,
        0,
        hwnd,
        nullptr
    );

    DestroyMenu(menu);

    if (command == ID_TRAY_OPEN) {
        OpenMainWindow(hwnd);
    }
    else if (command == ID_TRAY_EXIT) {
        DestroyWindow(hwnd);
    }
}

// --------------------------------------------------
// CREATE GUI CONTROLS
// --------------------------------------------------

void CreateControls(HWND hwnd) {
    HFONT font = (HFONT)GetStockObject(
        DEFAULT_GUI_FONT
    );

    auto make = [&](DWORD exStyle,
                    const wchar_t* cls,
                    const wchar_t* text,
                    DWORD style,
                    int x, int y,
                    int w, int h,
                    int id) -> HWND {

        HWND control = CreateWindowExW(
            exStyle,
            cls,
            text,
            style,
            x, y, w, h,
            hwnd,
            id ? (HMENU)(INT_PTR)id : nullptr,
            GetModuleHandleW(nullptr),
            nullptr
        );

        if (control) {
            SendMessageW(
                control,
                WM_SETFONT,
                (WPARAM)font,
                TRUE
            );
        }

        return control;
    };

    make(
        0, L"STATIC", L"Resolution profiles",
        WS_CHILD | WS_VISIBLE,
        16, 14, 250, 20, 0
    );

    hList = make(
        WS_EX_CLIENTEDGE,
        L"LISTBOX",
        L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL |
        LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        16, 38, 382, 150, ID_LIST
    );

    make(
        0, L"STATIC", L"Width",
        WS_CHILD | WS_VISIBLE,
        16, 202, 55, 20, 0
    );

    hWidth = make(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"1920",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        72, 198, 90, 24, ID_WIDTH
    );

    make(
        0, L"STATIC", L"Height",
        WS_CHILD | WS_VISIBLE,
        184, 202, 55, 20, 0
    );

    hHeight = make(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"1080",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        240, 198, 90, 24, ID_HEIGHT
    );

    make(
        0, L"BUTTON", L"Add Profile",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        16, 238, 112, 30, ID_ADD
    );

    make(
        0, L"BUTTON", L"Remove",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        138, 238, 112, 30, ID_REMOVE
    );

    make(
        0, L"BUTTON", L"Apply Selected",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        260, 238, 138, 30, ID_APPLY
    );

    make(
        0, L"BUTTON", L"Set Hotkey",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        16, 280, 112, 30, ID_HOTKEY
    );

    hStatus = make(
        0, L"STATIC", L"Ready.",
        WS_CHILD | WS_VISIBLE,
        16, 326, 382, 36, 0
    );
}

// --------------------------------------------------
// MAIN WINDOW PROCEDURE
// --------------------------------------------------

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
) {
    switch (message) {

    case WM_CREATE:
        hMain = hwnd;

        CreateControls(hwnd);

        RefreshList();

        RegisterProfileHotkeys();

        AddTrayIcon(hwnd);

        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {

        case ID_ADD:
            AddProfile();
            return 0;

        case ID_REMOVE:
            RemoveProfile();
            return 0;

        case ID_APPLY: {
            int index = (int)SendMessageW(
                hList, LB_GETCURSEL, 0, 0
            );

            ApplyResolution(index);
            return 0;
        }

        case ID_HOTKEY:
            StartHotkeyCapture();
            return 0;

        case ID_LIST:
            if (HIWORD(wParam) == LBN_SELCHANGE)
                capturingHotkey = false;

            return 0;
        }

        break;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (capturingHotkey) {
            CaptureKey((UINT)wParam);
            return 0;
        }
        break;

    case WM_HOTKEY: {
        int index = (int)wParam - HOTKEY_ID_BASE;

        if (index >= 0 &&
            index < (int)profiles.size()) {
            ApplyResolution(index);
        }

        return 0;
    }

    case WM_TRAYICON:
        if (lParam == WM_LBUTTONDBLCLK) {
            OpenMainWindow(hwnd);
        }
        else if (lParam == WM_RBUTTONUP ||
                 lParam == WM_CONTEXTMENU) {
            ShowTrayMenu(hwnd);
        }

        return 0;

    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        SetStatus(L"Running in the system tray.");
        return 0;

    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            ShowWindow(hwnd, SW_HIDE);

        return 0;

    case WM_DESTROY:
        capturingHotkey = false;

        RemoveTrayIcon();

        for (int i = 0; i < MAX_PROFILES; ++i) {
            UnregisterHotKey(
                hwnd,
                HOTKEY_ID_BASE + i
            );
        }

        SaveSettings();

        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(
        hwnd, message, wParam, lParam
    );
}

// --------------------------------------------------
// APPLICATION ENTRY POINT
// --------------------------------------------------

int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    PWSTR,
    int nCmdShow
) {
    INITCOMMONCONTROLSEX icc{};

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES;

    InitCommonControlsEx(&icc);

    InitializeIniPath();

    LoadSettings();

    WNDCLASSW wc{};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    wc.hCursor = LoadCursorW(
        nullptr,
        MAKEINTRESOURCEW(32512)
    );

    wc.hIcon = LoadIconW(
        nullptr,
        MAKEINTRESOURCEW(32512)
    );

    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    if (!RegisterClassW(&wc))
        return 1;

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        APP_TITLE,
        WS_OVERLAPPED | WS_CAPTION |
        WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        430,
        410,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!hwnd)
        return 1;

    ShowWindow(hwnd, nCmdShow);

    UpdateWindow(hwnd);

    MSG msg{};

    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (int)msg.wParam;
}
