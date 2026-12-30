#pragma once
#include <windows.h>
#include <cfgmgr32.h>
#ifdef _MSC_VER
#pragma comment(lib, "Cfgmgr32.lib")
#endif

// Only the input thread owns the driver context. The PnP callback just wakes it.
class DeviceWatch {
    HANDLE changed = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HCMNOTIFICATION keyboard = nullptr, mouse = nullptr;

    static DWORD CALLBACK notify(HCMNOTIFICATION, PVOID event, CM_NOTIFY_ACTION action,
                                 PCM_NOTIFY_EVENT_DATA, DWORD) {
        if (action == CM_NOTIFY_ACTION_DEVICEINTERFACEARRIVAL ||
            action == CM_NOTIFY_ACTION_DEVICEINTERFACEREMOVAL)
            SetEvent(static_cast<HANDLE>(event));
        return ERROR_SUCCESS;
    }

    void subscribe(GUID deviceClass, HCMNOTIFICATION& token) {
        CM_NOTIFY_FILTER filter{};
        filter.cbSize = sizeof(filter);
        filter.FilterType = CM_NOTIFY_FILTER_TYPE_DEVICEINTERFACE;
        filter.u.DeviceInterface.ClassGuid = deviceClass;
        if (CM_Register_Notification(&filter, changed, notify, &token) != CR_SUCCESS)
            token = nullptr;
    }

public:
    DeviceWatch() {
        if (!changed) return;
        // GUID_DEVINTERFACE_KEYBOARD and GUID_DEVINTERFACE_MOUSE.
        // Interception opens both sets of device nodes when creating a context.
        subscribe({0x884b96c3,0x56ef,0x11d1,{0xbc,0x8c,0,0xa0,0xc9,0x14,0x05,0xdd}}, keyboard);
        subscribe({0x378de44c,0x56ef,0x11d1,{0xbc,0x8c,0,0xa0,0xc9,0x14,0x05,0xdd}}, mouse);
    }
    DeviceWatch(const DeviceWatch&) = delete;
    DeviceWatch& operator=(const DeviceWatch&) = delete;
    ~DeviceWatch() {
        bool ok = true;
        if (keyboard && CM_Unregister_Notification(keyboard) != CR_SUCCESS) ok = false;
        if (mouse && CM_Unregister_Notification(mouse) != CR_SUCCESS) ok = false;
        if (ok && changed) CloseHandle(changed);
    }
    bool subscribed() const { return keyboard && mouse; }
    bool wait(DWORD ms) const {
        DWORD result = changed ? WaitForSingleObject(changed, ms) : WAIT_FAILED;
        if (result == WAIT_FAILED && ms) Sleep(ms);
        return result == WAIT_OBJECT_0;
    }
};
