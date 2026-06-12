#define WLR_USE_UNSTABLE

#include <hyprland/src/plugins/PluginAPI.hpp>

#include <stdexcept>
#include <string>

inline HANDLE PHANDLE = nullptr;

// Do not change this function. Hyprland uses it to check plugin ABI compatibility.
APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    PHANDLE = handle;

    const std::string HASH        = __hyprland_api_get_hash();
    const std::string CLIENT_HASH = __hyprland_api_get_client_hash();

    if (HASH != CLIENT_HASH) {
        HyprlandAPI::addNotification(PHANDLE, "[togglesplit] Version mismatch between Hyprland and plugin headers", CHyprColor{1.0, 0.2, 0.2, 1.0}, 5000);
        throw std::runtime_error("[togglesplit] Version mismatch");
    }

    HyprlandAPI::addNotification(PHANDLE, "[togglesplit] loaded", CHyprColor{0.2, 1.0, 0.2, 1.0}, 3000);

    return {"togglesplit", "Smart alternating split direction for Hyprland", "pmfleming", "0.1.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    HyprlandAPI::addNotification(PHANDLE, "[togglesplit] unloaded", CHyprColor{1.0, 0.8, 0.2, 1.0}, 3000);
}
