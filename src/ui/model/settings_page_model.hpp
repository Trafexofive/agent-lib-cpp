#pragma once
// Settings page — ported from inkcell examples/calendar (the daily-driver TUI).
//
// The calendar does not hand-roll its settings screen: it owns an
// inkcell::widgets::SettingsPage, declares bindings into its own state, and
// lets the widget handle layout variants, sections, search, inline edit,
// confirmation modals and YAML round-trip.
//
// Cortex does the same here. The widget owns presentation and interaction;
// this file only declares which ShellModel field each row writes to, so the
// settings surface stays model-driven instead of a draw function that
// re-switches on an enum forever.
//
// Rows still pending a binding are listed in kSettingsPendingRows so the
// port is honest about its own coverage instead of silently dropping them.

#include <cstdlib>
#include <string>
#include <vector>

#include "inkcell/widgets/composite/settings_page.hpp"
#include "src/ui/gfx/field_raster.hpp"
#include "src/ui/model/inkcell_app_model.hpp"
#include "src/ui/model/settings_table.hpp"
#include "src/ui/model/timeline_codec.hpp"
#include "src/ui/model/ui_prefs.hpp"

namespace cortex::mk3::ui::model {

// Rows that the old hand-rolled renderer showed but that are not yet wired to
// the widget: they need a proper value list (theme ids, shader names) and a
// setter rather than a raw int cast.
inline const std::vector<std::string>& kSettingsPendingRows() {
    static const std::vector<std::string> rows = {
        "THEME", "FIELD SHADER", "FOOTER PANE", "CWD", "SESSION SCOPE",
    };
    return rows;
}

// Separate store for the widget (its own YAML schema). Never ui.json.
inline std::string settingsWidgetPath() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && xdg[0])
        return std::string(xdg) + "/cortex-mk3/settings.yml";
    if (const char* home = std::getenv("HOME"); home && home[0])
        return std::string(home) + "/.config/cortex-mk3/settings.yml";
    return "/tmp/cortex-mk3-settings.yml";
}

inline std::vector<std::string> bodyModeNames() {
    return {"Json", "Yaml", "Raw"};
}

// initSettingsPage — one place that describes the whole settings surface.
inline void initSettingsPage(inkcell::widgets::SettingsPage& p, ShellModel& m) {
    using inkcell::widgets::SettingsPage;
    (void)sizeof(SettingsPage);

    // Deliberately NOT uiPrefsPath(). Cortex persists UI state itself in
    // ui.json (ui_prefs.hpp); letting a second writer own the same file is how
    // zen_mode got flipped on and the app bar vanished. The widget gets its own
    // store and no autosave: ui_prefs stays the single source of truth, and
    // settings write through the ShellModel bindings.
    p.title("WORKSPACE SETTINGS").config_path(settingsWidgetPath()).auto_save(false);
    p.focus_sidebar(true);

    // ── LOOK ───────────────────────────────────────────────────────────────
    p.add_bool("LOOK", "look.hub_field", "Hub Field",
               gfx::fieldEnabled())
        .desc("Animated procedural backdrop on the hub")
        .on_change([](const inkcell::YamlValue& v) {
            gfx::setFieldEnabled(v.as_bool());
        });

    // ── CHAT ───────────────────────────────────────────────────────────────
    p.add_bool("CHAT", "chat.thoughts", "Thoughts", m.showThoughts)
        .bind(&m.showThoughts)
        .desc("Show model reasoning blocks in the transcript");
    p.add_bool("CHAT", "chat.short_cards", "Short Cards", m.truncateBodies)
        .bind(&m.truncateBodies)
        .desc("Clamp tool bodies to a preview height");
    p.add_enum("CHAT", "chat.action_body", "Action Body", bodyModeNames(),
               bodyModeNames()[static_cast<size_t>(static_cast<int>(m.actionBodyMode))])
        .desc("Rendering mode for outgoing action bodies")
        .on_change([&m](const inkcell::YamlValue& v) {
            const std::string s = v.as_string();
            if (s == "Yaml") m.actionBodyMode = BodyRenderMode::PrettyYaml;
            else if (s == "Raw") m.actionBodyMode = BodyRenderMode::Raw;
            else m.actionBodyMode = BodyRenderMode::PrettyJson;
        });
    p.add_enum("CHAT", "chat.result_body", "Result Body", bodyModeNames(),
               bodyModeNames()[static_cast<size_t>(static_cast<int>(m.resultBodyMode))])
        .desc("Rendering mode for tool result bodies")
        .on_change([&m](const inkcell::YamlValue& v) {
            const std::string s = v.as_string();
            if (s == "Yaml") m.resultBodyMode = BodyRenderMode::PrettyYaml;
            else if (s == "Raw") m.resultBodyMode = BodyRenderMode::Raw;
            else m.resultBodyMode = BodyRenderMode::PrettyJson;
        });
    p.add_bool("CHAT", "chat.raw_stream", "Raw Stream", m.showRaw)
        .bind(&m.showRaw)
        .desc("Show the undecorated model stream");
    p.add_bool("CHAT", "chat.field_bg", "Chat Field Bg", m.chatFieldEnabled)
        .bind(&m.chatFieldEnabled)
        .desc("Animated backdrop inside the chat view");
    p.add_bool("CHAT", "chat.live_follow", "Live Follow", m.autoFollowLive)
        .bind(&m.autoFollowLive)
        .desc("Stick to the streaming tail while a turn is live");

    // ── CHROME ─────────────────────────────────────────────────────────────
    p.add_bool("CHROME", "chrome.zen", "Zen Mode", m.zenMode)
        .bind(&m.zenMode)
        .desc("Hide the app bar and auto-hide the nav pill");
    p.add_bool("CHROME", "chrome.nav_pill", "Nav Pill", m.navPillEnabled)
        .bind(&m.navPillEnabled)
        .desc("Floating section dock at the bottom of the hub");
    p.add_enum("CHROME", "chrome.pill_hide", "Pill Auto-Hide",
               {"Never", "1s", "2s", "3s", "5s"},
               m.navPillHideMs <= 0    ? std::string("Never")
               : m.navPillHideMs <= 1500 ? std::string("1s")
               : m.navPillHideMs <= 2500 ? std::string("2s")
               : m.navPillHideMs <= 4000 ? std::string("3s")
                                         : std::string("5s"))
        .desc("Idle delay before the pill retracts in zen mode")
        .on_change([&m](const inkcell::YamlValue& v) {
            const std::string s = v.as_string();
            m.navPillHideMs = s == "Never" ? 0
                              : s == "1s"  ? 1000
                              : s == "2s"  ? 2000
                              : s == "3s"  ? 3000
                                           : 5000;
        });

    // ── SESSION ────────────────────────────────────────────────────────────
    p.add_bool("SESSION", "session.remember_cwd", "Remember Cwd", m.rememberLastCwd)
        .bind(&m.rememberLastCwd)
        .desc("Reuse the previous working directory on launch");
    p.add_bool("SESSION", "session.keep_live", "Keep Live", m.keepLiveOnCwdChange)
        .bind(&m.keepLiveOnCwdChange)
        .desc("Keep the live turn attached when the cwd changes");

    // ── DEV ────────────────────────────────────────────────────────────────
    p.add_bool("DEV", "dev.mode", "Dev Mode", m.uiDevMode)
        .bind(&m.uiDevMode)
        .desc("Frame stats in the app bar and debug commands in the palette");
}

}  // namespace cortex::mk3::ui::model
