#include <windows.h>
#include <shellapi.h>
#include <atomic>
#include <cwchar>
#include <new>
#include <cstdio>
#include <cstring>

#include "apiPlugin.h"
#include "apiMenu.h"
#include "apiCore.h"
#include "apiObjects.h"

namespace {
constexpr wchar_t kHubUrl[] = L"http://127.0.0.1:8765";
constexpr wchar_t kMenuId[] = L"AIMP_MUSIC_HUB_OPEN";
constexpr wchar_t kMenuCaption[] = L"AIMP Music Hub — открыть";

void LogStage(const char* stage, HRESULT hr) {
    char tempPath[MAX_PATH] = {};
    const DWORD length = GetTempPathA(MAX_PATH, tempPath);
    if (length == 0 || length >= MAX_PATH) return;
    strcat_s(tempPath, "AIMP-Music-Hub-plugin.log");

    HANDLE file = CreateFileA(tempPath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;

    char line[320] = {};
    const int count = sprintf_s(line, "%s: HRESULT=0x%08lX\\r\\n",
                                stage, static_cast<unsigned long>(hr));
    if (count > 0) {
        DWORD written = 0;
        WriteFile(file, line, static_cast<DWORD>(count), &written, nullptr);
    }
    CloseHandle(file);
}

void ResetLog() {
    char tempPath[MAX_PATH] = {};
    const DWORD length = GetTempPathA(MAX_PATH, tempPath);
    if (length == 0 || length >= MAX_PATH) return;
    strcat_s(tempPath, "AIMP-Music-Hub-plugin.log");
    HANDLE file = CreateFileA(tempPath, GENERIC_WRITE, FILE_SHARE_READ,
                              nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
}

class MusicHubPlugin final : public IAIMPPlugin, public IAIMPActionEvent {
public:
    HRESULT WINAPI QueryInterface(REFIID iid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;

        if (IsEqualIID(iid, IID_IUnknown)) {
            *object = static_cast<IAIMPPlugin*>(this);
        } else if (IsEqualIID(iid, IID_IAIMPActionEvent)) {
            *object = static_cast<IAIMPActionEvent*>(this);
        } else {
            return E_NOINTERFACE;
        }

        AddRef();
        return S_OK;
    }

    ULONG WINAPI AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&refCount_));
    }

    ULONG WINAPI Release() override {
        const ULONG count = static_cast<ULONG>(InterlockedDecrement(&refCount_));
        if (count == 0) delete this;
        return count;
    }

    TChar* WINAPI InfoGet(int index) override {
        static TChar name[] = L"AIMP Music Hub";
        static TChar author[] = L"AIMP Music Hub project";
        static TChar shortDescription[] = L"Yandex Music companion";
        static TChar fullDescription[] = L"Adds a native AIMP menu entry to open the local AIMP Music Hub.";
        switch (index) {
            case AIMP_PLUGIN_INFO_NAME: return name;
            case AIMP_PLUGIN_INFO_AUTHOR: return author;
            case AIMP_PLUGIN_INFO_SHORT_DESCRIPTION: return shortDescription;
            case AIMP_PLUGIN_INFO_FULL_DESCRIPTION: return fullDescription;
            default: return nullptr;
        }
    }

    LongWord WINAPI InfoGetCategories() override {
        return AIMP_PLUGIN_CATEGORY_ADDONS;
    }

    HRESULT WINAPI Initialize(IAIMPCore* core) override {
        ResetLog();
        LogStage("Initialize entered", S_OK);
        if (!core) {
            LogStage("Initialize: core is null", E_INVALIDARG);
            return E_INVALIDARG;
        }
        core_ = core;
        core_->AddRef();
        LogStage("Core AddRef", S_OK);

        HRESULT hr = core_->QueryInterface(IID_IAIMPServiceMenuManager, reinterpret_cast<void**>(&menuManager_));
        LogStage("QueryInterface IID_IAIMPServiceMenuManager", hr);
        if (FAILED(hr) || !menuManager_) {
            LogStage(menuManager_ ? "Menu manager acquired" : "Menu manager pointer is null", hr);
            return FAILED(hr) ? hr : E_NOINTERFACE;
        }

        IAIMPMenuItem* parentMenu = nullptr;
        hr = menuManager_->GetBuiltIn(AIMP_MENUID_COMMON_UTILITIES, &parentMenu);
        LogStage("GetBuiltIn COMMON_UTILITIES", hr);
        if (FAILED(hr) || !parentMenu) {
            LogStage(parentMenu ? "Parent menu acquired" : "Parent menu pointer is null", hr);
            return FAILED(hr) ? hr : E_NOINTERFACE;
        }

        IAIMPString* menuId = nullptr;
        IAIMPString* caption = nullptr;
        hr = core_->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(&menuId));
        LogStage("CreateObject IAIMPString menuId", hr);
        if (SUCCEEDED(hr) && !menuId) { hr = E_NOINTERFACE; LogStage("menuId pointer is null", hr); }
        if (SUCCEEDED(hr)) {
            hr = core_->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(&caption));
            LogStage("CreateObject IAIMPString caption", hr);
            if (SUCCEEDED(hr) && !caption) { hr = E_NOINTERFACE; LogStage("caption pointer is null", hr); }
        }
        if (SUCCEEDED(hr)) {
            hr = menuId->SetData(const_cast<TChar*>(kMenuId), static_cast<int>(std::wcslen(kMenuId)));
            LogStage("menuId SetData", hr);
        }
        if (SUCCEEDED(hr)) {
            hr = caption->SetData(const_cast<TChar*>(kMenuCaption), static_cast<int>(std::wcslen(kMenuCaption)));
            LogStage("caption SetData", hr);
        }
        if (SUCCEEDED(hr)) {
            hr = core_->CreateObject(IID_IAIMPMenuItem, reinterpret_cast<void**>(&menuItem_));
            LogStage("CreateObject IAIMPMenuItem", hr);
            if (SUCCEEDED(hr) && !menuItem_) { hr = E_NOINTERFACE; LogStage("menuItem pointer is null", hr); }
        }

        if (SUCCEEDED(hr) && menuItem_) {
            hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_ID, menuId);
            LogStage("Set menu item ID", hr);
            if (SUCCEEDED(hr)) {
                hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_CAPTION, caption);
                LogStage("Set menu item CAPTION", hr);
            }
            if (SUCCEEDED(hr)) {
                hr = menuItem_->SetValueAsObject(
                    AIMP_MENUITEM_PROPID_EVENT,
                    static_cast<IUnknown*>(static_cast<IAIMPActionEvent*>(this)));
                LogStage("Set menu item EVENT", hr);
            }
            if (SUCCEEDED(hr)) {
                hr = menuItem_->SetValueAsInt32(AIMP_MENUITEM_PROPID_CUSTOM, 1);
                LogStage("Set menu item CUSTOM", hr);
            }
            if (SUCCEEDED(hr)) {
                hr = menuItem_->SetValueAsInt32(AIMP_MENUITEM_PROPID_ENABLED, 1);
                LogStage("Set menu item ENABLED", hr);
            }
            if (SUCCEEDED(hr)) {
                hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_PARENT, parentMenu);
                LogStage("Set menu item PARENT", hr);
            }
            if (SUCCEEDED(hr)) {
                hr = core_->RegisterExtension(IID_IAIMPServiceMenuManager, menuItem_);
                LogStage("RegisterExtension menu item", hr);
            }
        } else if (SUCCEEDED(hr)) {
            hr = E_NOINTERFACE;
            LogStage("Menu item unavailable before registration", hr);
        }

        if (caption) caption->Release();
        if (menuId) menuId->Release();
        parentMenu->Release();
        LogStage("Initialize finished", hr);
        return hr;
    }

    HRESULT WINAPI Finalize() override {
        LogStage("Finalize entered", S_OK);
        if (menuItem_) {
            if (core_) core_->UnregisterExtension(menuItem_);
            menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_PARENT, nullptr);
            menuItem_->Release();
            menuItem_ = nullptr;
        }
        if (menuManager_) {
            menuManager_->Release();
            menuManager_ = nullptr;
        }
        if (core_) {
            core_->Release();
            core_ = nullptr;
        }
        return S_OK;
    }

    void WINAPI SystemNotification(int, IUnknown*) override {}

    void WINAPI OnExecute(IUnknown*) override {
        ShellExecuteW(nullptr, L"open", kHubUrl, nullptr, nullptr, SW_SHOWNORMAL);
    }

private:
    ~MusicHubPlugin() = default;
    volatile LONG refCount_ = 1;
    IAIMPCore* core_ = nullptr;
    IAIMPServiceMenuManager* menuManager_ = nullptr;
    IAIMPMenuItem* menuItem_ = nullptr;
};
} // namespace

extern "C" __declspec(dllexport) HRESULT WINAPI AIMPPluginGetHeader(IAIMPPlugin** header) {
    if (!header) return E_POINTER;
    *header = new (std::nothrow) MusicHubPlugin();
    return *header ? S_OK : E_OUTOFMEMORY;
}
