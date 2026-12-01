// Compaction invariant gate — the tests that keep context loss truthful.
//
// Each case asserts one of the plan's invariants
// (docs/COMPACTION_PLAN.md, Phase E1). If any of these regress, the harness can
// silently withhold a source of truth again, so they run as a gate:
//   make test-compaction
#include <cstdio>
#include <string>
#include <vector>

#include "src/economy/compaction.hpp"

using namespace cortex::mk3;

static int failures = 0;

static void check(bool ok, const char* what, const std::string& detail = {}) {
    std::printf("%s  %-52s %s\n", ok ? "ok  " : "FAIL", what, detail.c_str());
    if (!ok) ++failures;
}

static bool contains(const std::string& hay, const char* needle) {
    return hay.find(needle) != std::string::npos;
}

static bool inOrder(const std::vector<std::string>& before,
                    const std::vector<std::string>& after) {
    size_t j = 0;
    for (const auto& b : before) {
        if (j >= after.size()) return false;
        if (after[j] == b) ++j;
    }
    return true;
}

static CompactionConfig aggressiveConfig() {
    CompactionConfig c;
    c.configured = true;
    c.enabled = true;
    c.profile = "aggressive";
    c.defaultPolicy.keep = "tail";
    c.defaultPolicy.keepLast = 1;
    c.defaultPolicy.truncateChars = 120;
    c.outputMode = "summarize_rules";
    return c;
}

int main() {
    // ── E1.1 / E1.4: instructions survive an aggressive profile ────────────
    {
        std::vector<std::string> hist;
        const std::string longUser = "User: " + std::string(600, 'u');
        const std::string longParent = "Parent(boss): " + std::string(600, 'p');
        hist.push_back(longUser);
        hist.push_back(longParent);
        for (int i = 0; i < 12; ++i)
            hist.push_back("Agent: filler line " + std::to_string(i));

        auto cfg = aggressiveConfig();
        cfg.tags["user"].keep = "none";
        cfg.tags["parent"].keep = "none";
        cfg.tags["user"].truncateChars = 40;
        cfg.tags["parent"].truncateChars = 40;

        auto r = compaction::compactHistory(hist, cfg);
        bool userIntact = false, parentIntact = false;
        for (const auto& l : r.lines) {
            if (l == longUser) userIntact = true;
            if (l == longParent) parentIntact = true;
        }
        check(userIntact, "user instruction survives keep:none + truncate:40");
        check(parentIntact, "parent instruction survives keep:none + truncate:40");
        check(inOrder(hist, r.lines), "ordering preserved");
    }

    // ── E1.2: error results are never dropped ─────────────────────────────
    {
        std::vector<std::string> hist;
        hist.push_back("User: run the build");
        const std::string err =
            "System: result tool=make id=#1 {\"success\": false, \"error\": \"missing target\"}";
        hist.push_back(err);
        for (int i = 0; i < 20; ++i)
            hist.push_back("Agent: noise " + std::to_string(i));

        auto cfg = aggressiveConfig();
        cfg.tags["system"].keep = "none";
        auto r = compaction::compactHistory(hist, cfg);
        bool kept = false;
        for (const auto& l : r.lines)
            if (l.rfind(err.substr(0, 60), 0) == 0) kept = true;
        check(kept, "error result survives keep:none");
    }

    // ── A1: result:{keep: all} actually keeps tool results ────────────────
    {
        std::vector<std::string> hist;
        hist.push_back("User: go");
        const std::string res = "System: result tool=cat id=#7 hello world body";
        hist.push_back(res);
        for (int i = 0; i < 20; ++i)
            hist.push_back("Agent: noise " + std::to_string(i));

        auto cfg = aggressiveConfig();
        cfg.tags["system"].keep = "none";
        cfg.tags["result"].keep = "all";
        auto r = compaction::compactHistory(hist, cfg);
        bool kept = false;
        for (const auto& l : r.lines)
            if (l.rfind("System: result tool=cat", 0) == 0) kept = true;
        check(kept, "result:{keep:all} keeps results despite system:keep:none");
    }

    // ── A2: elision is visible and quantified ─────────────────────────────
    {
        const std::string body = std::string(4000, 'x');
        const std::string cut = compaction::truncateBody(body, 200);
        check(cut.size() <= 260, "elided body is near the budget",
              "size=" + std::to_string(cut.size()));
        check(contains(cut, "[elided"), "elision marker present");
        // humanBytes renders 4000 bytes as 3.9KB; the invariant is that a
        // total is stated at all, not the rounding.
        check(contains(cut, "]") && contains(cut, " of "),
              "marker states the total size");
    }

    // ── E1.5: idempotent-ish — short bodies are untouched ─────────────────
    {
        const std::string small = "System: short";
        check(compaction::truncateBody(small, 200) == small,
              "short body untouched by elision");
    }

    // ── E1.7: measured, not guessed ───────────────────────────────────────
    {
        std::vector<std::string> hist;
        for (int i = 0; i < 10; ++i)
            hist.push_back("Agent: " + std::string(500, 'a'));
        auto cfg = aggressiveConfig();
        auto r = compaction::compactHistory(hist, cfg);
        check(r.lines.size() < hist.size(), "compaction removed lines",
              std::to_string(r.dropped) + " dropped");
    }

    std::printf("\n%s\n", failures == 0 ? "compaction invariants: PASS"
                                         : "compaction invariants: FAIL");
    return failures == 0 ? 0 : 1;
}
