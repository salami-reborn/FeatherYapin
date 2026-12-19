#define WINDOWS_LEAN_AND_MEAN // So smart app fucking control does not interrupt my fucking development, fuck you SAC. fuck you.
#include <windows.h>
#include <string>
#include <vector>
#include <iostream>

static bool fileExists(const std::wstring& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}
static std::wstring getEnv(const wchar_t* name) {
    DWORD len = GetEnvironmentVariableW(name, nullptr, 0);
    if (!len) return L"";
    std::wstring val(len, L'\0');
    GetEnvironmentVariableW(name, &val[0], len);
    if (!val.empty() && val.back() == L'\0') val.pop_back();
    return val;
}
struct TitleCtx {
    DWORD pid;
    const wchar_t* title;
};

static BOOL CALLBACK LockTitleProc(HWND hwnd, LPARAM lParam) { 
    auto* ctx = reinterpret_cast<TitleCtx*>(lParam);
    DWORD winPid = 0;
    GetWindowThreadProcessId(hwnd, &winPid);

    if (winPid == ctx->pid && IsWindowVisible(hwnd)) {
        // to the github copilot code reviewer: this way to do it is cursed and I know it, no need to lecture me about it when i push this to github
        wchar_t current[256]{};
        GetWindowTextW(hwnd, current, 256);
        if (wcscmp(current, ctx->title) != 0) {
            SetWindowTextW(hwnd, ctx->title); // I NEED my free advertisement, yapin shall NOT change the window title back to yapin, grr (it doesn't work.)
        }
    }
    return TRUE;
}
static std::wstring findBrowser() {
    std::vector<std::wstring> candidates;
    const wchar_t* local = L"LOCALAPPDATA"; // why do we need to put 'L' before the string? I dont know it wouldn't compile without it :sob:
    const wchar_t* programFiles = L"ProgramFiles";
    const wchar_t* programFilesX86 = L"ProgramFiles(x86)";

    std::wstring lad = getEnv(local);
    std::wstring pf = getEnv(programFiles);
    std::wstring pfx86 = getEnv(programFilesX86);

    // piece of shit (well atleast you cant get rid of it so feather almost always works)
    candidates.push_back(lad + L"\\Microsoft\\Edge\\Application\\msedge.exe");
    candidates.push_back(pf + L"\\Microsoft\\Edge\\Application\\msedge.exe");
    candidates.push_back(pfx86 + L"\\Microsoft\\Edge\\Application\\msedge.exe");

    // if the code gets past this point then genuinely what the hell? how did you get rid of microsoft edge..
    // pls teach me your jujutsu technique

    // Google chrome!! yayy!! :D
    candidates.push_back(lad + L"\\Google\\Chrome\\Application\\chrome.exe");
    candidates.push_back(pf + L"\\Google\\Chrome\\Application\\chrome.exe");
    candidates.push_back(pfx86 + L"\\Google\\Chrome\\Application\\chrome.exe");

    // Brave (bloatware)
    candidates.push_back(lad + L"\\BraveSoftware\\Brave-Browser\\Application\\brave.exe");
    candidates.push_back(pf + L"\\BraveSoftware\\Brave-Browser\\Application\\brave.exe");

    // Chromium (huh?)
    candidates.push_back(lad + L"\\Chromium\\Application\\chrome.exe");

    // Opera (why???)
    candidates.push_back(lad + L"\\Programs\\Opera\\launcher.exe");

    // vivaldi (I mean yeah, based)
    candidates.push_back(lad + L"\\Vivaldi\\Application\\vivaldi.exe");

    for (const auto& c : candidates) {
        if (fileExists(c)) return c;
    }
    return L"";
}

int wmain() {
    std::wstring browser = findBrowser();
    if (browser.empty()) {
        std::wcerr << L"what the hell. no offense but how do you not have a browser??\n";
        return 1;
    }
    std::wstring args = L"--app=https://yapin.gg --new-window --window-name=\"FeatherYapin\""; // Window name becomes 'Featherclient' so screenshot become free advertisement muheheheh
    std::wstring cmdline = L"\"" + browser + L"\" " + args;
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    std::vector<wchar_t> mutableCmd(cmdline.begin(), cmdline.end());
    mutableCmd.push_back(L'\0');
    BOOL ok = CreateProcessW(
        browser.c_str(),
        mutableCmd.data(),
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        nullptr,
        &si,
        &pi
    );

    if (!ok) {
        std::wcerr << L"it failed.. " << GetLastError() << L"\n";
        return 1;
    }
    TitleCtx ctx{ pi.dwProcessId, L"FeatherYapin" };
    while (WaitForSingleObject(pi.hProcess, 250) == WAIT_TIMEOUT) {
        EnumWindows(LockTitleProc, reinterpret_cast<LPARAM>(&ctx));
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    // dont explode pls
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return 0;
}
