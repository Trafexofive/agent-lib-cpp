#pragma once
// Floating nav pill — ported from inkcell examples/calendar (calendar_shell
// drawPillDock). Behaviour matches the calendar daily-driver:
//
//   · 3-row capsule, shell fill, optional focused corner ticks
//   · width density Comfort -> Tight -> Keys, chosen by measured width
//   · sliding thumb between previous/current with easeInOut
//   · ▀ track under the thumb
//   · per-segment key + label, label dropped in Keys density unless current
//
// Cortex keeps its own palette mapping so the pill tracks the product theme,
// but the geometry, density ladder and animation are the calendar's.

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "inkcell/surface.hpp"
#include "inkcell/text.hpp"
#include "src/ui/theme/cortex_theme.hpp"

namespace cortex::mk3::ui::components {

struct PillItem {
    std::string key;
    std::string label;
};

inline float easeInOut(float t) {
    if (t <= 0.f) return 0.f;
    if (t >= 1.f) return 1.f;
    return t < 0.5f ? 4.f * t * t * t : 1.f - std::pow(-2.f * t + 2.f, 3.f) / 2.f;
}

inline inkcell::Color lerpColor(inkcell::Color a, inkcell::Color b, float t) {
    t = std::max(0.f, std::min(1.f, t));
    auto L = [&](uint8_t x, uint8_t y) -> uint8_t {
        return static_cast<uint8_t>(x + static_cast<int>((y - x) * t));
    };
    return inkcell::Color::rgb(L(a.r, b.r), L(a.g, b.g), L(a.b, b.b));
}

struct PillTheme {
    inkcell::Color shellBg;
    inkcell::Color border;
    inkcell::Color borderFocus;
    inkcell::Color idleFg;
    inkcell::Color keyFg;
    inkcell::Color activeFg;
    inkcell::Color activeBg;
    inkcell::Color thumb;
    inkcell::Color track;
    inkcell::Color shadow;
};

inline PillTheme pillTheme(bool dockFocused) {
    if (theme::activeVariant == theme::Variant::Neon) {
        return PillTheme{
            inkcell::Color::rgb(12, 16, 26),
            dockFocused ? inkcell::Color::rgb(90, 220, 255) : inkcell::Color::rgb(40, 56, 84),
            inkcell::Color::rgb(90, 220, 255),
            inkcell::Color::rgb(110, 124, 150),
            inkcell::Color::rgb(70, 180, 210),
            inkcell::Color::rgb(8, 14, 20),
            inkcell::Color::rgb(90, 220, 255),
            inkcell::Color::rgb(90, 220, 255),
            inkcell::Color::rgb(22, 30, 46),
            inkcell::Color::rgb(2, 4, 8),
        };
    }
    return PillTheme{
        inkcell::Color::rgb(30, 30, 34),
        dockFocused ? inkcell::Color::rgb(120, 175, 190) : inkcell::Color::rgb(62, 62, 70),
        inkcell::Color::rgb(120, 175, 190),
        inkcell::Color::rgb(125, 125, 135),
        inkcell::Color::rgb(100, 145, 158),
        inkcell::Color::rgb(18, 18, 20),
        inkcell::Color::rgb(210, 215, 220),
        inkcell::Color::rgb(160, 180, 188),
        inkcell::Color::rgb(40, 40, 46),
        inkcell::Color::rgb(8, 8, 10),
    };
}

inline int drawPillDock(inkcell::Surface& s, int pageX, int pageW, int bottomY,
                        const std::vector<PillItem>& items, int current, int previous,
                        float animT, bool dockFocused) {
    if (items.empty() || pageW < 12) return 0;

    const PillTheme Tp = pillTheme(dockFocused);
    const int dockH = 3;
    const int budget = std::max(8, pageW - 4);

    // Density ladder: one space per side in every mode (calendar geometry).
    auto seg = [&](const PillItem& it, int mode, bool cur) {
        if (mode == 2 && !cur) return std::string(" ") + it.key + " ";
        return std::string(" ") + it.key + " " + it.label + " ";
    };
    auto innerOf = [&](int mode) {
        int n = 0;
        for (int i = 0; i < static_cast<int>(items.size()); ++i)
            n += inkcell::text::display_width(
                seg(items[static_cast<size_t>(i)], mode, i == current));
        return n;
    };
    int mode = 0;
    if (innerOf(0) > budget) mode = 1;
    if (innerOf(1) > budget) mode = 2;

    std::vector<int> widths;
    int inner = 0;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const int w = inkcell::text::display_width(
            seg(items[static_cast<size_t>(i)], mode, i == current));
        widths.push_back(w);
        inner += w;
    }

    int boxW = std::min(pageW - 2, inner + 4);
    if (boxW < 24) boxW = std::min(pageW - 2, 24);
    const int boxX = pageX + std::max(0, (pageW - boxW) / 2);
    const int boxY = bottomY - (dockH - 1);
    const inkcell::Rect box{boxX, boxY, boxW, dockH};

    auto shell = inkcell::Style::normal().with_bg(Tp.shellBg).with_fg(Tp.border);
    s.fill(box, " ", shell);
    if (dockFocused) {
        auto edge = shell.with_fg(Tp.borderFocus);
        edge.bold = true;
        s.text({box.x, box.y}, "\xe2\x96\x8c", edge);              // ▌
        s.text({box.right() - 1, box.y}, "\xe2\x96\x90", edge);    // ▐
    }

    const int cx0 = box.x + 1;
    const int cyLabel = box.y + 1;
    const int contentW = box.w - 2;

    struct SegGeom {
        int x0, w;
    };
    std::vector<SegGeom> geom;
    int used = 0;
    for (int w : widths) used += w;
    int cursor = cx0;
    if (used < contentW) cursor = cx0 + (contentW - used) / 2;
    for (size_t i = 0; i < items.size(); ++i) {
        geom.push_back({cursor, widths[i]});
        cursor += widths[i];
    }

    const float e = easeInOut(animT);
    const int ti = std::max(0, std::min(current, static_cast<int>(geom.size()) - 1));
    int thumbX = geom[static_cast<size_t>(ti)].x0;
    int thumbW = geom[static_cast<size_t>(ti)].w;
    if (previous >= 0 && previous < static_cast<int>(geom.size()) && animT < 1.f) {
        const int px = geom[static_cast<size_t>(previous)].x0;
        const int pw = geom[static_cast<size_t>(previous)].w;
        thumbX = static_cast<int>(std::lround(px + (thumbX - px) * e));
        thumbW = static_cast<int>(std::lround(pw + (thumbW - pw) * e));
    }
    if (thumbX < cx0) thumbX = cx0;
    if (thumbX + thumbW > cx0 + contentW) thumbW = std::max(1, cx0 + contentW - thumbX);

    auto thumbSt = inkcell::Style::normal().with_bg(Tp.activeBg).with_fg(Tp.activeFg);
    thumbSt.bold = true;
    const int drawThumbX = std::min(cx0 + contentW - 1, thumbX + 1);
    const int drawThumbW = std::min(thumbW, cx0 + contentW - drawThumbX);
    s.fill({drawThumbX, cyLabel, drawThumbW, 1}, " ", thumbSt);

    std::string bar;
    for (int i = 0; i < drawThumbW; ++i) bar += "\xe2\x96\x80";  // ▀
    auto trackSt = inkcell::Style::normal().with_bg(Tp.shellBg).with_fg(Tp.thumb);
    s.text({drawThumbX, box.y + 2}, bar, trackSt);

    for (size_t i = 0; i < items.size(); ++i) {
        const auto& g = geom[i];
        const bool on =
            (g.x0 + g.w / 2) >= thumbX && (g.x0 + g.w / 2) < thumbX + thumbW;

        int x = g.x0;
        auto bg = on ? Tp.activeBg : Tp.shellBg;
        auto pad = inkcell::Style::normal().with_bg(bg).with_fg(on ? Tp.activeFg : Tp.idleFg);
        const bool tight = (mode != 0);
        s.text({x, cyLabel}, tight ? " " : "  ", pad);
        x += tight ? 1 : 2;

        auto keySt = inkcell::Style::normal().with_bg(bg);
        if (on) {
            keySt.fg = Tp.activeFg;
            keySt.bold = true;
        } else {
            keySt.fg = Tp.keyFg;
            keySt.italic = true;
        }
        s.text({x, cyLabel}, items[i].key, keySt);
        x += inkcell::text::display_width(items[i].key);

        const bool showLab = (mode != 2) || (static_cast<int>(i) == current);
        if (showLab) {
            s.text({x, cyLabel}, " ", pad);
            x += 1;
            auto labSt = inkcell::Style::normal().with_bg(bg);
            if (on) {
                labSt.fg = Tp.activeFg;
                labSt.bold = true;
            } else if (static_cast<int>(i) == current) {
                labSt.fg = lerpColor(Tp.idleFg, Tp.activeBg, 0.55f);
                labSt.bold = true;
            } else {
                labSt.fg = Tp.idleFg;
                labSt.dim = true;
            }
            s.text({x, cyLabel}, items[i].label, labSt);
        }
    }
    return dockH;
}

}  // namespace cortex::mk3::ui::components
