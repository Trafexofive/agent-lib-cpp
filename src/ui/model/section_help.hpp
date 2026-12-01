#pragma once
// section_help.hpp — contextual key help, ported from the calendar's '?' card.
//
// The calendar does not show one generic key dump: its help rows are chosen per
// active view (Month / Week / Daily / Tasks ...). That is the point — help is
// only useful if it describes where the operator actually is.
//
// Cortex covered chat with its own registry, but the hub had no help at all and
// the chat card listed unrelated commands. This builds a registry per surface
// from the keys the handlers really implement, so the card cannot drift into
// documentation of features that do not exist.

#include <string>
#include <vector>

#include "inkcell/input/command.hpp"
#include "src/ui/model/dashboard_model.hpp"

namespace cortex::mk3::ui::model {

inline void addHelp(inkcell::CommandRegistry& reg, const char* category, const char* key,
                    const char* title, const char* description = "") {
    inkcell::Command c;
    c.id = std::string("help.") + category + "." + key + "." + title;
    c.category = category;
    c.default_key = key;
    c.title = title;
    c.description = description;
    c.visible = true;
    c.enabled = true;
    reg.add(std::move(c));
}

// Keys that work on the hub regardless of section.
inline void addHubGlobalHelp(inkcell::CommandRegistry& reg) {
    addHelp(reg, "NAV", "g", "Home", "hub landing");
    addHelp(reg, "NAV", "s", "Sessions", "resume, fork, delete");
    addHelp(reg, "NAV", "a", "Manifests", "agents, tools, relics, workflows");
    addHelp(reg, "NAV", "w", "Workflows", "list plus canvas stage");
    addHelp(reg, "NAV", "l", "Relics", "service registry");
    addHelp(reg, "NAV", "?", "Settings", "workspace settings");
    addHelp(reg, "NAV", "Tab", "Next section", "ctrl-j / ctrl-k move the pill");
    addHelp(reg, "SYSTEM", "z", "Zen", "retract header and footer");
    addHelp(reg, "SYSTEM", "T", "Theme", "graphite / neon");
    addHelp(reg, "SYSTEM", "b", "Field", "toggle animated backdrop");
    addHelp(reg, "SYSTEM", "R", "Refresh", "re-read manifests and sessions");
    addHelp(reg, "SYSTEM", "q", "Quit", "");
}

// Per-section keys, mirroring what each draw/handler actually implements.
inline inkcell::CommandRegistry sectionHelpRegistry(DashboardSection section) {
    inkcell::CommandRegistry reg;
    switch (section) {
        case DashboardSection::Home:
            addHelp(reg, "HOME", "j/k", "Move", "over actions and recents");
            addHelp(reg, "HOME", "Enter", "Act", "open the focused action");
            addHelp(reg, "HOME", "n", "New session", "arm a session and open chat");
            addHelp(reg, "HOME", "/", "Sessions", "jump to the session list with a filter");
            break;
        case DashboardSection::Sessions:
            addHelp(reg, "SESSIONS", "j/k", "Move", "session rows");
            addHelp(reg, "SESSIONS", "Enter", "Resume", "load the selected session");
            addHelp(reg, "SESSIONS", "n", "New", "arm a new session");
            addHelp(reg, "SESSIONS", "f", "Fork", "copy the session and continue");
            addHelp(reg, "SESSIONS", "d", "Delete", "remove the session record");
            addHelp(reg, "SESSIONS", "e", "Export", "write the session out");
            addHelp(reg, "SESSIONS", "k", "Kill live", "stop the running turn");
            addHelp(reg, "SESSIONS", "/", "Filter", "type to narrow the list");
            break;
        case DashboardSection::Manifests:
            addHelp(reg, "MANIFESTS", "j/k", "Move", "manifest rows");
            addHelp(reg, "MANIFESTS", "Enter", "Open", "launch agent / page");
            addHelp(reg, "MANIFESTS", "Tab", "Canvas", "toggle workflow canvas focus");
            addHelp(reg, "MANIFESTS", "r", "Resume", "resume last workflow");
            addHelp(reg, "MANIFESTS", ".", "Frame", "fit canvas to selection");
            addHelp(reg, "MANIFESTS", "[ ]", "Node", "step canvas node");
            addHelp(reg, "MANIFESTS", "0-9", "Facet", "filter by kind");
            addHelp(reg, "MANIFESTS", "/", "Filter", "search manifests");
            break;
        case DashboardSection::Workflows:
            addHelp(reg, "WORKFLOWS", "j/k", "Move", "workflow rows");
            addHelp(reg, "WORKFLOWS", "Enter", "Open", "workflow page");
            addHelp(reg, "WORKFLOWS", "x", "Cancel", "stop the running workflow");
            break;
        case DashboardSection::Tools:
        case DashboardSection::Relics:
            addHelp(reg, "REGISTRY", "j/k", "Move", "entry rows");
            addHelp(reg, "REGISTRY", "Enter", "Open", "entry page");
            addHelp(reg, "REGISTRY", "/", "Filter", "search entries");
            break;
        case DashboardSection::Settings:
            addHelp(reg, "SETTINGS", "j/k", "Sections", "walk LOOK/CHAT/CHROME/...");
            addHelp(reg, "SETTINGS", "l/Enter", "Enter rows", "move into the value list");
            addHelp(reg, "SETTINGS", "h", "Back", "return to the section list");
            addHelp(reg, "SETTINGS", "/", "Search", "filter settings");
            addHelp(reg, "SETTINGS", "Enter", "Toggle", "flip a boolean or open an enum");
            break;
        default:
            break;
    }
    addHubGlobalHelp(reg);
    return reg;
}

}  // namespace cortex::mk3::ui::model
