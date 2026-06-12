#define WLR_USE_UNSTABLE

#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/Window.hpp>
#include <hyprland/src/layout/LayoutManager.hpp>
#include <hyprland/src/layout/target/Target.hpp>
#include <hyprland/src/layout/space/Space.hpp>
#include <hyprland/src/config/values/types/BoolValue.hpp>
#include <hyprland/src/config/values/types/FloatValue.hpp>

#include <stdexcept>
#include <string>

inline HANDLE PHANDLE = nullptr;

inline CFunctionHook* g_pNewTargetHook = nullptr;

typedef void (*origNewTarget)(Layout::CLayoutManager*, SP<Layout::ITarget>, SP<Layout::CSpace>);

enum class SplitAxis {
    Horizontal, // left/right split: windows are side-by-side
    Vertical,   // up/down split: windows are stacked
};

static struct {
    SP<Config::Values::CBoolValue>  enabled;
    SP<Config::Values::CFloatValue> wideRatio;
    SP<Config::Values::CFloatValue> tallRatio;
    SP<Config::Values::CFloatValue> minWidth;
    SP<Config::Values::CFloatValue> minHeight;
} configValues;

static SplitAxis g_lastAxis = SplitAxis::Vertical;

static SplitAxis alternateAxis() {
    return g_lastAxis == SplitAxis::Horizontal ? SplitAxis::Vertical : SplitAxis::Horizontal;
}

static SplitAxis chooseAxisFromFocusedWindow() {
    const auto FOCUSED = Desktop::focusState()->window();

    // No usable focused tile yet: start with horizontal, then alternate.
    if (!FOCUSED || FOCUSED->m_isFloating || !FOCUSED->m_isMapped)
        return alternateAxis();

    const auto BOX = FOCUSED->getWindowMainSurfaceBox();

    if (BOX.w <= 0 || BOX.h <= 0)
        return alternateAxis();

    const float ASPECT = BOX.w / BOX.h;

    SplitAxis   axis;

    // Shape checks: avoid making already-wide windows shorter or already-tall windows thinner.
    if (ASPECT >= configValues.wideRatio->value())
        axis = SplitAxis::Horizontal;
    else if ((1.F / ASPECT) >= configValues.tallRatio->value())
        axis = SplitAxis::Vertical;
    else
        axis = alternateAxis();

    // Optional minimum-size checks. Defaults are 0, so this is disabled unless configured.
    if (axis == SplitAxis::Horizontal && configValues.minWidth->value() > 0.F && BOX.w / 2.F < configValues.minWidth->value())
        axis = SplitAxis::Vertical;
    else if (axis == SplitAxis::Vertical && configValues.minHeight->value() > 0.F && BOX.h / 2.F < configValues.minHeight->value())
        axis = SplitAxis::Horizontal;

    return axis;
}

static void preselectForNextTarget(SP<Layout::ITarget> target) {
    if (!configValues.enabled->value() || !target || target->floating())
        return;

    const auto AXIS = chooseAxisFromFocusedWindow();

    // Hyprland dwindle layoutmsg preselect controls the next split.
    // right => left/right split; down => up/down split.
    g_layoutManager->layoutMsg(AXIS == SplitAxis::Horizontal ? "preselect right" : "preselect down");

    g_lastAxis = AXIS;
}

void hkNewTarget(Layout::CLayoutManager* thisptr, SP<Layout::ITarget> target, SP<Layout::CSpace> space) {
    preselectForNextTarget(target);
    (*(origNewTarget)g_pNewTargetHook->m_original)(thisptr, target, space);
}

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

    configValues.enabled   = makeShared<Config::Values::CBoolValue>("plugin:togglesplit:enabled", "Enable smart alternating split preselection.", true);
    configValues.wideRatio = makeShared<Config::Values::CFloatValue>("plugin:togglesplit:wide_ratio", "Force left/right splits when focused tile is wider than this ratio.", 1.35F,
                                                                      Config::Values::SFloatValueOptions{.min = 1.0F, .max = 10.0F});
    configValues.tallRatio = makeShared<Config::Values::CFloatValue>("plugin:togglesplit:tall_ratio", "Force up/down splits when focused tile is taller than this ratio.", 1.35F,
                                                                      Config::Values::SFloatValueOptions{.min = 1.0F, .max = 10.0F});
    configValues.minWidth  = makeShared<Config::Values::CFloatValue>("plugin:togglesplit:min_width", "Avoid left/right splits that would make a tile narrower than this. 0 disables.", 0.F,
                                                                     Config::Values::SFloatValueOptions{.min = 0.F, .max = 10000.F});
    configValues.minHeight = makeShared<Config::Values::CFloatValue>("plugin:togglesplit:min_height", "Avoid up/down splits that would make a tile shorter than this. 0 disables.", 0.F,
                                                                     Config::Values::SFloatValueOptions{.min = 0.F, .max = 10000.F});

    HyprlandAPI::addConfigValueV2(PHANDLE, configValues.enabled);
    HyprlandAPI::addConfigValueV2(PHANDLE, configValues.wideRatio);
    HyprlandAPI::addConfigValueV2(PHANDLE, configValues.tallRatio);
    HyprlandAPI::addConfigValueV2(PHANDLE, configValues.minWidth);
    HyprlandAPI::addConfigValueV2(PHANDLE, configValues.minHeight);

    auto FNS = HyprlandAPI::findFunctionsByName(PHANDLE, "newTarget");
    for (auto& fn : FNS) {
        if (!fn.demangled.contains("CLayoutManager"))
            continue;

        g_pNewTargetHook = HyprlandAPI::createFunctionHook(PHANDLE, fn.address, (void*)::hkNewTarget);
        break;
    }

    if (!g_pNewTargetHook) {
        HyprlandAPI::addNotification(PHANDLE, "[togglesplit] Failed to find CLayoutManager::newTarget", CHyprColor{1.0, 0.2, 0.2, 1.0}, 5000);
        throw std::runtime_error("[togglesplit] Failed to find hook target");
    }

    if (!g_pNewTargetHook->hook()) {
        HyprlandAPI::addNotification(PHANDLE, "[togglesplit] Failed to hook CLayoutManager::newTarget", CHyprColor{1.0, 0.2, 0.2, 1.0}, 5000);
        throw std::runtime_error("[togglesplit] Failed to hook newTarget");
    }

    HyprlandAPI::addNotification(PHANDLE, "[togglesplit] loaded", CHyprColor{0.2, 1.0, 0.2, 1.0}, 3000);

    return {"togglesplit", "Smart alternating split direction for Hyprland", "pmfleming", "0.3.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    configValues = {};
    HyprlandAPI::addNotification(PHANDLE, "[togglesplit] unloaded", CHyprColor{1.0, 0.8, 0.2, 1.0}, 3000);
}
