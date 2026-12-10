#include <windows.h>
#include <shellapi.h>
#include <atomic>
#include <cwchar>
#include <new>

#include "apiPlugin.h"
#include "apiMenu.h"
#include "apiCore.h"
#include "apiObjects.h"

namespace {
constexpr wchar_t kHubUrl[] = L"http://127.0.0.1:8765";
constexpr wchar_t kMenuId[] = L"AIMP_MUSIC_HUB_OPEN";
constexpr wchar_t kMenuCaption[] = L"AIMP Music Hub — открыть";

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
        if (!core) return E_INVALIDARG;
        core_ = core;
        core_->AddRef();

        HRESULT hr = core_->QueryInterface(IID_IAIMPServiceMenuManager, reinterpret_cast<void**>(&menuManager_));
        if (FAILED(hr) || !menuManager_) return hr;

        IAIMPMenuItem* parentMenu = nullptr;
        hr = menuManager_->GetBuiltIn(AIMP_MENUID_COMMON_UTILITIES, &parentMenu);
        if (FAILED(hr) || !parentMenu) return hr;

        IAIMPString* menuId = nullptr;
        IAIMPString* caption = nullptr;
        hr = core_->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(&menuId));
        if (SUCCEEDED(hr)) hr = core_->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(&caption));
        if (SUCCEEDED(hr)) hr = menuId->SetData(const_cast<TChar*>(kMenuId), static_cast<int>(std::wcslen(kMenuId)));
        if (SUCCEEDED(hr)) hr = caption->SetData(const_cast<TChar*>(kMenuCaption), static_cast<int>(std::wcslen(kMenuCaption)));
        if (SUCCEEDED(hr)) hr = core_->CreateObject(IID_IAIMPMenuItem, reinterpret_cast<void**>(&menuItem_));

        if (SUCCEEDED(hr) && menuItem_) {
            hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_ID, menuId);
            if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_CAPTION, caption);
            if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsObject(
                AIMP_MENUITEM_PROPID_EVENT,
                static_cast<IUnknown*>(static_cast<IAIMPActionEvent*>(this)));
            if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsInt32(AIMP_MENUITEM_PROPID_CUSTOM, 1);
            if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsInt32(AIMP_MENUITEM_PROPID_ENABLED, 1);
            if (SUCCEEDED(hr)) hr = menuItem_->SetValueAsObject(AIMP_MENUITEM_PROPID_PARENT, parentMenu);
            if (SUCCEEDED(hr)) hr = core_->RegisterExtension(IID_IAIMPServiceMenuManager, menuItem_);
        }

        if (caption) caption->Release();
        if (menuId) menuId->Release();
        parentMenu->Release();
        return hr;
    }

    HRESULT WINAPI Finalize() override {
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
