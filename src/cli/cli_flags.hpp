#pragma once
// CLI flag registry — single source of truth (CLI overhaul P3).
//
// From cliFlags() we derive: the getopt_long table, the generated help
// text, and (later, P7) config-file mapping + shell completions.
// applyFlag() is a tagged switch: one arm per flag id, greppable, no
// std::function erasure. Adding a flag = one table row + one switch arm.
//
// P3 migrates the LIST scope end-to-end (getopt table, help, apply).
// Global/Run/Serve/Config scopes join the table phase by phase; until
// then they keep their existing getopt entries in options.hpp.

#include <getopt.h>

#include <cstdint>
#include <string>
#include <vector>

#include "src/cli/cli_types.hpp"

namespace cortex::mk3::cli {

enum class CliFlagId : int {
    // List scope (migrated in P3)
    ListProviders = 2001,
    ListModels = 2002,
    ListTools = 2003,
    ListAgents = 2004,
    ListSessions = 2005,
    Provider = 2006,  // shared: list --provider[=X] means models-for-X
};

enum CliScope : uint8_t {
    ScopeGlobal = 1 << 0,
    ScopeRun = 1 << 1,
    ScopeServe = 1 << 2,
    ScopeList = 1 << 3,
    ScopeConfig = 1 << 4,
};

enum class CliArgKind { None, Required, Optional };

struct CliFlag {
    CliFlagId id;
    const char* longName;   // "providers"
    char shortOpt;          // 'L' (0 = long-only)
    CliArgKind arg;
    const char* metavar;    // "[name]" or ""
    const char* description;
    uint8_t scope;
};

inline const std::vector<CliFlag>& cliFlags() {
    static const std::vector<CliFlag> flags = {
        {CliFlagId::ListProviders, "providers", 'L', CliArgKind::None, "",
         "List available providers", ScopeList},
        {CliFlagId::ListModels, "models", 'l', CliArgKind::Optional, "[name]",
         "List models for a provider (or all)", ScopeList},
        {CliFlagId::ListTools, "tools", 't', CliArgKind::None, "",
         "List available tools", ScopeList},
        {CliFlagId::ListAgents, "agents", 0, CliArgKind::None, "",
         "List agents under manifests/ with ownership trees", ScopeList},
        {CliFlagId::ListSessions, "sessions", 0, CliArgKind::None, "",
         "List sessions", ScopeList},
        {CliFlagId::Provider, "provider", 'P', CliArgKind::Optional, "[name]",
         "LLM provider (bare, in list context: list providers)",
         ScopeGlobal},  // appended to the list table explicitly
    };
    return flags;
}

// One switch arm per flag: the ONLY place flag->field mapping lives.
inline void applyFlag(CliConfig& cli, CliFlagId id, const char* optarg) {
    switch (id) {
        case CliFlagId::ListProviders:
            cli.listProviders = true;
            break;
        case CliFlagId::ListModels:
            cli.listModels = true;
            if (optarg) cli.listModelsProvider = optarg;
            break;
        case CliFlagId::ListTools:
            cli.listTools = true;
            break;
        case CliFlagId::ListAgents:
            cli.listAgents = true;
            break;
        case CliFlagId::ListSessions:
            cli.listSessionsFlag = true;
            break;
        case CliFlagId::Provider:
            if (optarg) {
                cli.provider = optarg;
                cli.providerSet = true;
                cli.listModels = true;
                cli.listModelsProvider = cli.provider;
            } else {
                cli.listProviders = true;
            }
            break;
    }
}

inline const CliFlag* findFlag(CliFlagId id) {
    for (const auto& f : cliFlags())
        if (f.id == id) return &f;
    return nullptr;
}

// Build getopt_long table + short-opt string for one scope bit.
inline void buildScopeOpts(uint8_t scope, std::vector<option>& table,
                           std::string& shorts) {
    table.clear();
    shorts.clear();
    for (const auto& f : cliFlags()) {
        if (!(f.scope & scope)) continue;
        option o{f.longName,
                 f.arg == CliArgKind::Required ? required_argument
                 : f.arg == CliArgKind::Optional ? optional_argument
                                                 : no_argument,
                 nullptr, static_cast<int>(f.id)};
        table.push_back(o);
        if (f.shortOpt) {
            shorts += f.shortOpt;
            if (f.arg == CliArgKind::Required) shorts += ':';
            else if (f.arg == CliArgKind::Optional) shorts += "::";
        }
    }
    table.push_back(option{nullptr, 0, nullptr, 0});
}

// Generated help body for one scope: "  --name <meta>   desc" lines,
// name column padded to the widest entry in the scope.
inline std::string scopeHelpText(uint8_t scope) {
    int widest = 0;
    for (const auto& f : cliFlags()) {
        if (!(f.scope & scope)) continue;
        int w = 2 + static_cast<int>(std::string(f.longName).size()) +
                (f.metavar[0] ? 1 + static_cast<int>(std::string(f.metavar).size()) : 0);
        widest = std::max(widest, w);
    }
    std::string out;
    for (const auto& f : cliFlags()) {
        if (!(f.scope & scope)) continue;
        std::string lhs = std::string("  --") + f.longName +
                          (f.metavar[0] ? std::string(" ") + f.metavar : "");
        out += lhs;
        out.append(static_cast<size_t>(widest) + 4 - static_cast<int>(lhs.size()), ' ');
        out += f.description;
        out += '\n';
    }
    return out;
}

}  // namespace cortex::mk3::cli
