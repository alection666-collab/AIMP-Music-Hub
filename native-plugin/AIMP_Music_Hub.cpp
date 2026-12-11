#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <winhttp.h>
#include <wrl.h>
#include <wrl/event.h>
#include <WebView2.h>
#include <cwchar>
#include <new>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "apiPlugin.h"
#include "apiMenu.h"
#include "apiCore.h"
#include "apiObjects.h"
#include "apiOptions.h"
#include "apiGUI.h"

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace {
constexpr wchar_t kHubUrl[] = L"http://127.0.0.1:8765";
constexpr wchar_t kMenuId[] = L"AIMP_MUSIC_HUB_OPEN";
constexpr wchar_t kMenuCaption[] = L"AIMP Music Hub — открыть";
constexpr wchar_t kOptionsName[] = L"AIMP Music Hub";
constexpr wchar_t kServerProbePath[] = L"/";

std::wstring GetServerConfigPath() {
    wchar_t localAppData[MAX_PATH] = {};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, MAX_PATH);
    if (!n || n >= MAX_PATH) return {};
    return std::wstring(localAppData) + L"\\AIMP-Music-Hub\\server.ini";
}

bool IsHubServerAvailable() {
    HINTERNET session = WinHttpOpen(L"AIMP Music Hub", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return false;
    WinHttpSetTimeouts(session, 350, 350, 500, 500);
    HINTERNET connection = WinHttpConnect(session, L"127.0.0.1", 8765, 0);
    HINTERNET request = connection
        ? WinHttpOpenRequest(connection, L"GET", kServerProbePath, nullptr,
                             WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0)
        : nullptr;
    bool available = false;
    if (request && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                     WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(request, nullptr)) {
        DWORD status = 0;
        DWORD statusSize = sizeof(status);
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize,
                                WINHTTP_NO_HEADER_INDEX) && status >= 200 && status < 500)
            available = true;
    }
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    return available;
}

bool ReadServerConfig(std::wstring& projectPath, std::wstring& pythonExe) {
    const std::wstring configPath = GetServerConfigPath();
    if (configPath.empty()) return false;
    wchar_t project[MAX_PATH] = {};
    wchar_t python[MAX_PATH] = {};
    GetPrivateProfileStringW(L"Server", L"ProjectPath", L"", project, MAX_PATH, configPath.c_str());
    GetPrivateProfileStringW(L"Server", L"PythonExe", L"", python, MAX_PATH, configPath.c_str());
    projectPath = project;
    pythonExe = python;
    return !projectPath.empty() && !pythonExe.empty();
}


void LogStage(const char* stage, HRESULT hr) {
    char path[MAX_PATH] = {};
    DWORD n = GetTempPathA(MAX_PATH, path);
    if (!n || n >= MAX_PATH) return;
    strcat_s(path, "AIMP-Music-Hub-plugin.log");
    HANDLE f = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    char line[320] = {};
    int count = sprintf_s(line, "%s: HRESULT=0x%08lX\r\n", stage,
                          static_cast<unsigned long>(hr));
    if (count > 0) { DWORD written = 0; WriteFile(f, line, count, &written, nullptr); }
    CloseHandle(f);
}

void ResetLog() {
    char path[MAX_PATH] = {};
    DWORD n = GetTempPathA(MAX_PATH, path);
    if (!n || n >= MAX_PATH) return;
    strcat_s(path, "AIMP-Music-Hub-plugin.log");
    HANDLE f = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
}

class HubOptionsFrame final : public IAIMPOptionsDialogFrame {
public:
    explicit HubOptionsFrame(IAIMPCore* core) : core_(core) { if (core_) core_->AddRef(); }

    HRESULT WINAPI QueryInterface(REFIID iid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (IsEqualIID(iid, IID_IUnknown) || IsEqualIID(iid, IID_IAIMPOptionsDialogFrame)) {
            *object = static_cast<IAIMPOptionsDialogFrame*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG WINAPI AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&refs_)); }
    ULONG WINAPI Release() override {
        ULONG n = static_cast<ULONG>(InterlockedDecrement(&refs_));
        if (!n) delete this;
        return n;
    }

    HRESULT WINAPI GetName(IAIMPString** value) override {
        if (!value) return E_POINTER;
        *value = nullptr;
        if (!core_) return E_UNEXPECTED;
        HRESULT hr = core_->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(value));
        if (SUCCEEDED(hr) && *value) {
            hr = (*value)->SetData(const_cast<TChar*>(kOptionsName),
                                   static_cast<int>(std::wcslen(kOptionsName)));
            if (FAILED(hr)) { (*value)->Release(); *value = nullptr; }
        }
        return hr;
    }

    HWND WINAPI CreateFrame(HWND parent) override {
        if (!core_ || !IsWindow(parent)) return nullptr;
        DestroyFrame();

        IAIMPServiceUI* ui = nullptr;
        HRESULT hr = core_->QueryInterface(IID_IAIMPServiceUI, reinterpret_cast<void**>(&ui));
        LogStage("OptionsFrame get UI service", hr);
        if (FAILED(hr) || !ui) return nullptr;

        IAIMPString* name = nullptr;
        hr = core_->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(&name));
        if (SUCCEEDED(hr) && name)
            hr = name->SetData(const_cast<TChar*>(kOptionsName), static_cast<int>(std::wcslen(kOptionsName)));
        if (SUCCEEDED(hr))
            hr = ui->CreateForm(parent, AIMPUI_SERVICE_CREATEFORM_FLAGS_CHILD, name, nullptr, &form_);
        LogStage("OptionsFrame CreateForm", hr);
        if (name) name->Release();
        ui->Release();

        if (FAILED(hr) || !form_) {
            if (form_) { form_->Release(FALSE); form_ = nullptr; }
            return nullptr;
        }

        hr = form_->SetValueAsInt32(AIMPUI_FORM_PROPID_BORDERSTYLE, AIMPUI_FLAGS_BORDERSTYLE_NONE);
        LogStage("OptionsFrame border style", hr);
        frameHwnd_ = form_->GetHandle();
        if (!IsWindow(frameHwnd_)) { form_->Release(FALSE); form_ = nullptr; frameHwnd_ = nullptr; return nullptr; }

        AddRef();
        if (!SetWindowSubclass(frameHwnd_, SubclassProc, reinterpret_cast<UINT_PTR>(this),
                               reinterpret_cast<DWORD_PTR>(this))) {
            Release();
            LogStage("OptionsFrame subclass", HRESULT_FROM_WIN32(GetLastError()));
        }
        StartWebView();
        return frameHwnd_;
    }

    void WINAPI DestroyFrame() override {
        if (frameHwnd_ && IsWindow(frameHwnd_)) {
            if (RemoveWindowSubclass(frameHwnd_, SubclassProc, reinterpret_cast<UINT_PTR>(this)))
                Release();
        }
        frameHwnd_ = nullptr;
        if (controller_) { controller_->Close(); controller_.Reset(); }
        webView_.Reset();
        if (form_) { form_->Release(FALSE); form_ = nullptr; }
    }

    void WINAPI Notification(int) override {}

private:
    ~HubOptionsFrame() { DestroyFrame(); if (core_) core_->Release(); }

    static LRESULT CALLBACK SubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                         UINT_PTR, DWORD_PTR data) {
        auto* self = reinterpret_cast<HubOptionsFrame*>(data);
        if (self && msg == WM_SIZE) self->Resize();
        if (self && msg == WM_NCDESTROY) {
            RemoveWindowSubclass(hwnd, SubclassProc, reinterpret_cast<UINT_PTR>(self));
            if (self->frameHwnd_ == hwnd) self->frameHwnd_ = nullptr;
            self->Release();
        }
        return DefSubclassProc(hwnd, msg, wp, lp);
    }

    void StartWebView() {
        if (!frameHwnd_) return;
        wchar_t local[MAX_PATH] = {};
        std::wstring userData;
        DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
        if (n && n < MAX_PATH) {
            userData = local;
            userData += L"\\AIMP-Music-Hub\\WebView2";
            std::wstring parent = userData.substr(0, userData.find_last_of(L'\\'));
            CreateDirectoryW(parent.c_str(), nullptr);
            CreateDirectoryW(userData.c_str(), nullptr);
        }

        AddRef();
        HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
            nullptr, userData.empty() ? nullptr : userData.c_str(), nullptr,
            Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
                [this](HRESULT envHr, ICoreWebView2Environment* env) -> HRESULT {
                    LogStage("Environment callback entered", envHr);
                    if (FAILED(envHr) || !env || !frameHwnd_ || !IsWindow(frameHwnd_)) {
                        LogStage("WebView2 environment", FAILED(envHr) ? envHr : E_FAIL);
                        Release();
                        return S_OK;
                    }
                    AddRef();
                    HRESULT ctrlHr = env->CreateCoreWebView2Controller(
                        frameHwnd_,
                        Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                            [this](HRESULT result, ICoreWebView2Controller* ctrl) -> HRESULT {
                                LogStage("Controller callback entered", result);
                                if (SUCCEEDED(result) && ctrl && frameHwnd_ && IsWindow(frameHwnd_)) {
                                    controller_ = ctrl;
                                    HRESULT coreHr = controller_->get_CoreWebView2(&webView_);
                                    LogStage("Get CoreWebView2", coreHr);
                                    HRESULT visibleHr = controller_->put_IsVisible(TRUE);
                                    LogStage("Controller visible", visibleHr);
                                    Resize();
                                    if (webView_) LogStage("WebView2 Navigate", webView_->Navigate(kHubUrl));
                                    else LogStage("WebView2 object missing", E_POINTER);
                                } else {
                                    LogStage("WebView2 controller", FAILED(result) ? result : E_FAIL);
                                }
                                Release();
                                return S_OK;
                            }).Get());
                    if (FAILED(ctrlHr)) { LogStage("CreateCoreWebView2Controller", ctrlHr); Release(); }
                    Release();
                    return S_OK;
                }).Get());
        LogStage("CreateCoreWebView2EnvironmentWithOptions", hr);
        if (FAILED(hr)) Release();
    }

    void Resize() {
        if (!controller_ || !frameHwnd_) return;
        RECT rc{};
        if (!GetClientRect(frameHwnd_, &rc)) {
            LogStage("GetClientRect", HRESULT_FROM_WIN32(GetLastError()));
            return;
        }
        LogStage("WebView put_Bounds", controller_->put_Bounds(rc));
    }

    volatile LONG refs_ = 1;
    IAIMPCore* core_ = nullptr;
    IAIMPUIForm* form_ = nullptr;
    HWND frameHwnd_ = nullptr;
    ComPtr<ICoreWebView2Controller> controller_;
    ComPtr<ICoreWebView2> webView_;
};

class MusicHubPlugin final : public IAIMPPlugin, public IAIMPActionEvent {
public:
    HRESULT WINAPI QueryInterface(REFIID iid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (IsEqualIID(iid, IID_IUnknown))
            *object = static_cast<IAIMPPlugin*>(this);
        else if (IsEqualIID(iid, IID_IAIMPActionEvent))
            *object = static_cast<IAIMPActionEvent*>(this);
        else return E_NOINTERFACE;
        AddRef(); return S_OK;
    }
    ULONG WINAPI AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&refs_)); }
    ULONG WINAPI Release() override {
        ULONG n = static_cast<ULONG>(InterlockedDecrement(&refs_));
        if (!n) delete this;
        return n;
    }
    TChar* WINAPI InfoGet(int index) override {
        static TChar name[] = L"AIMP Music Hub";
        static TChar author[] = L"AIMP Music Hub project";
        static TChar shortDescription[] = L"Yandex Music companion";
        static TChar fullDescription[] = L"Embeds AIMP Music Hub in the AIMP options dialog.";
        switch (index) {
            case AIMP_PLUGIN_INFO_NAME: return name;
            case AIMP_PLUGIN_INFO_AUTHOR: return author;
            case AIMP_PLUGIN_INFO_SHORT_DESCRIPTION: return shortDescription;
            case AIMP_PLUGIN_INFO_FULL_DESCRIPTION: return fullDescription;
            default: return nullptr;
        }
    }
    LongWord WINAPI InfoGetCategories() override { return AIMP_PLUGIN_CATEGORY_ADDONS; }

    HRESULT WINAPI Initialize(IAIMPCore* core) override {
        ResetLog();
        LogStage("Initialize entered", S_OK);
        if (!core) return E_INVALIDARG;
        core_ = core; core_->AddRef();
        StartLocalServer();

        optionsFrame_ = new (std::nothrow) HubOptionsFrame(core_);
        if (optionsFrame_) {
            HRESULT frameHr = core_->RegisterExtension(IID_IAIMPServiceOptionsDialog,
                static_cast<IAIMPOptionsDialogFrame*>(optionsFrame_));
            LogStage("Register options frame", frameHr);
            if (FAILED(frameHr)) { optionsFrame_->Release(); optionsFrame_ = nullptr; }
        } else LogStage("Allocate options frame", E_OUTOFMEMORY);

        HRESULT hr = core_->QueryInterface(IID_IAIMPServiceMenuManager, reinterpret_cast<void**>(&menuManager_));
        LogStage("Query menu manager", hr);
        if (FAILED(hr) || !menuManager_) return FAILED(hr) ? hr : E_NOINTERFACE;

        IAIMPMenuItem* parent = nullptr;
        hr = menuManager_->GetBuiltIn(AIMP_MENUID_COMMON_UTILITIES, &parent);
        LogStage("Get common utilities menu", hr);
        if (FAILED(hr) || !parent) return FAILED(hr) ? hr : E_NOINTERFACE;

        IAIMPString *id = nullptr, *caption = nullptr;
        hr = core_->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(&id));
        if (SUCCEEDED(hr) && id) hr = core_->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(&caption));
        if (SUCCEEDED(hr) && id) hr = id->SetData(const_cast<TChar*>(kMenuId), static_cast<int>(std::wcslen(kMenuId)));
        if (SUCCEEDED(hr) && caption) hr = caption->SetData(const_cast<TChar*>(kMenuCaption), static_cast<int>(std::wcslen(kMenuCaption)));
        if (SUCCEEDED(hr)) hr = core_->CreateObject(IID_IAIMPMenuItem, reinterpret_cast<void**>(&menuItem_));
        if (SUCCEEDED(hr) && menuItem_) hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_ID, id);
        if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_CAPTION, caption);
        if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_EVENT,
            static_cast<IUnknown*>(static_cast<IAIMPActionEvent*>(this)));
        if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsInt32(AIMP_MENUITEM_PROPID_ENABLED, 1);
        if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_PARENT, parent);
        if (SUCCEEDED(hr)) hr = core_->RegisterExtension(IID_IAIMPServiceMenuManager, menuItem_);
        LogStage("Register menu item", hr);
        if (caption) caption->Release();
        if (id) id->Release();
        parent->Release();
        return hr;
    }

    HRESULT WINAPI Finalize() override {
        LogStage("Finalize entered", S_OK);
        StopLocalServer();
        if (menuItem_) {
            if (core_) core_->UnregisterExtension(menuItem_);
            menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_PARENT, nullptr);
            menuItem_->Release(); menuItem_ = nullptr;
        }
        if (optionsFrame_) {
            if (core_) core_->UnregisterExtension(static_cast<IAIMPOptionsDialogFrame*>(optionsFrame_));
            optionsFrame_->Release(); optionsFrame_ = nullptr;
        }
        if (menuManager_) { menuManager_->Release(); menuManager_ = nullptr; }
        if (core_) { core_->Release(); core_ = nullptr; }
        return S_OK;
    }
    void WINAPI SystemNotification(int, IUnknown*) override {}
    void WINAPI OnExecute(IUnknown*) override {
        if (core_ && optionsFrame_) {
            IAIMPServiceOptionsDialog* options = nullptr;
            HRESULT hr = core_->QueryInterface(IID_IAIMPServiceOptionsDialog, reinterpret_cast<void**>(&options));
            if (SUCCEEDED(hr) && options) {
                hr = options->FrameShow(static_cast<IAIMPOptionsDialogFrame*>(optionsFrame_), TRUE);
                LogStage("Options FrameShow", hr);
                options->Release();
                if (SUCCEEDED(hr)) return;
            }
        }
        ShellExecuteW(nullptr, L"open", kHubUrl, nullptr, nullptr, SW_SHOWNORMAL);
    }

private:
    void StartLocalServer() {
        if (IsHubServerAvailable()) {
            LogStage("Local server already available on root endpoint", S_OK);
            return;
        }

        std::wstring projectPath, pythonExe;
        if (!ReadServerConfig(projectPath, pythonExe)) {
            LogStage("Local server config missing", HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND));
            return;
        }

        const std::wstring appFile = projectPath + L"\\app\\main.py";
        if (GetFileAttributesW(pythonExe.c_str()) == INVALID_FILE_ATTRIBUTES ||
            GetFileAttributesW(appFile.c_str()) == INVALID_FILE_ATTRIBUTES) {
            LogStage("Local server files not found", HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND));
            return;
        }

        wchar_t tempPath[MAX_PATH] = {};
        DWORD tempLength = GetTempPathW(MAX_PATH, tempPath);
        if (!tempLength || tempLength >= MAX_PATH) {
            LogStage("GetTempPath for server log", HRESULT_FROM_WIN32(GetLastError()));
            return;
        }
        std::wstring serverLogPath = tempPath;
        serverLogPath += L"AIMP-Music-Hub-server.log";

        SECURITY_ATTRIBUTES security{};
        security.nLength = sizeof(security);
        security.bInheritHandle = TRUE;
        HANDLE serverLog = CreateFileW(serverLogPath.c_str(), FILE_APPEND_DATA,
            FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        if (serverLog == INVALID_HANDLE_VALUE) {
            LogStage("Open server output log", HRESULT_FROM_WIN32(GetLastError()));
            return;
        }

        HANDLE nullInput = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
            &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

        std::wstring command = L"\"" + pythonExe +
            L"\" -u -m uvicorn app.main:app --host 127.0.0.1 --port 8765";
        std::vector<wchar_t> mutableCommand(command.begin(), command.end());
        mutableCommand.push_back(L'\0');

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdOutput = serverLog;
        startup.hStdError = serverLog;
        startup.hStdInput = nullInput != INVALID_HANDLE_VALUE ? nullInput : GetStdHandle(STD_INPUT_HANDLE);

        PROCESS_INFORMATION process{};
        BOOL created = CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr, TRUE,
            CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, nullptr, projectPath.c_str(),
            &startup, &process);
        DWORD createError = created ? ERROR_SUCCESS : GetLastError();
        CloseHandle(serverLog);
        if (nullInput != INVALID_HANDLE_VALUE) CloseHandle(nullInput);

        if (!created) {
            LogStage("CreateProcess for local server", HRESULT_FROM_WIN32(createError));
            return;
        }

        CloseHandle(process.hThread);
        serverProcess_ = process.hProcess;
        serverStartedByPlugin_ = true;
        LogStage("Local server process created; waiting for HTTP readiness", S_OK);

        for (int attempt = 0; attempt < 60; ++attempt) {
            if (IsHubServerAvailable()) {
                LogStage("Local server ready on http://127.0.0.1:8765/", S_OK);
                return;
            }

            DWORD waitResult = WaitForSingleObject(serverProcess_, 250);
            if (waitResult == WAIT_OBJECT_0) {
                DWORD exitCode = 0;
                GetExitCodeProcess(serverProcess_, &exitCode);
                LogStage("Local server process exited before readiness",
                         HRESULT_FROM_WIN32(exitCode ? exitCode : ERROR_PROCESS_ABORTED));
                CloseHandle(serverProcess_);
                serverProcess_ = nullptr;
                serverStartedByPlugin_ = false;
                return;
            }
        }

        LogStage("Local server readiness timeout; see %TEMP%\\AIMP-Music-Hub-server.log",
                 HRESULT_FROM_WIN32(ERROR_TIMEOUT));
        DWORD exitCode = 0;
        if (GetExitCodeProcess(serverProcess_, &exitCode) && exitCode == STILL_ACTIVE) {
            TerminateProcess(serverProcess_, ERROR_TIMEOUT);
            WaitForSingleObject(serverProcess_, 2000);
        }
        CloseHandle(serverProcess_);
        serverProcess_ = nullptr;
        serverStartedByPlugin_ = false;
    }
    void StopLocalServer() {
        if (!serverStartedByPlugin_ || !serverProcess_) return;
        DWORD exitCode = 0;
        if (GetExitCodeProcess(serverProcess_, &exitCode) && exitCode == STILL_ACTIVE) {
            TerminateProcess(serverProcess_, 0);
            WaitForSingleObject(serverProcess_, 3000);
            LogStage("Stop local server", S_OK);
        }
        CloseHandle(serverProcess_);
        serverProcess_ = nullptr;
        serverStartedByPlugin_ = false;
    }

    ~MusicHubPlugin() { StopLocalServer(); }
    volatile LONG refs_ = 1;
    IAIMPCore* core_ = nullptr;
    IAIMPServiceMenuManager* menuManager_ = nullptr;
    IAIMPMenuItem* menuItem_ = nullptr;
    HubOptionsFrame* optionsFrame_ = nullptr;
    HANDLE serverProcess_ = nullptr;
    bool serverStartedByPlugin_ = false;
};
} // namespace

extern "C" __declspec(dllexport) HRESULT WINAPI AIMPPluginGetHeader(IAIMPPlugin** header) {
    if (!header) return E_POINTER;
    *header = new (std::nothrow) MusicHubPlugin();
    return *header ? S_OK : E_OUTOFMEMORY;
}
