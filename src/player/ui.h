// What Play3r draws. Included once by player.cpp, inside its anonymous namespace.
#pragma once

bool hot(const Rect& r, int id, int arg = 0) {
    g.hits.push_back({r, id, arg});
    return g.hoverId == id && g.hoverArg == arg;
}

// A hit area that only counts where it is visible: the rows of a list that scrolled under the search field must not catch the clicks aimed at the field.
bool hotIn(const Rect& r, const Rect& visible, int id, int arg = 0) {
    const double x0 = std::max(r.x, visible.x), y0 = std::max(r.y, visible.y);
    const double x1 = std::min(r.x + r.w, visible.x + visible.w), y1 = std::min(r.y + r.h, visible.y + visible.h);
    if (x1 <= x0 || y1 <= y0) return false;
    return hot({x0, y0, x1 - x0, y1 - y0}, id, arg);
}

// An empty tab: a Material shape with an icon in it and what it says under it (every empty state of the programs looks like this).
void placeholder(cairo_t* cr, const Rect& area, const char* ic, const std::string& msg) {
    constexpr double shape = 120, gap = 20, textH = 24;
    const double top = area.y + std::max(0.0, (area.h - (shape + gap + textH)) / 2), cx = area.x + area.w / 2;
    shapePath(cr, "Cookie9Sided", cx - shape / 2, top, shape);
    src(cr, color("primary_container"));
    cairo_fill(cr);
    icon(cr, ic, cx - 30, top + shape / 2 - 30, 60, color("on_primary_container"));
    text(cr, msg, area.x + 16, top + shape + gap, 17, false, color("on_surface_variant"), 0.9, area.w - 32, 1);
}

// A round button of the controls: a tonal disc (or a filled one) with an icon, or just an icon.
void roundButton(cairo_t* cr, const Rect& r, int id, const char* name, bool filled, bool active, double iconSize) {
    const bool hov = hot(r, id);
    // On (shuffle, repeat): a tonal disc behind the icon, so it is clear that it is on.
    const Color bg = filled ? color("primary") : active ? color("secondary_container") : color("surface_container_highest");
    const Color fg = filled ? color("on_primary") : active ? color("on_secondary_container") : color("on_surface");
    if (filled || active || hov) {
        src(cr, hov ? mix(fg, bg, 0.12) : bg, filled || active ? 1.0 : 0.9);
        cairo_arc(cr, r.x + r.w / 2, r.y + r.h / 2, r.w / 2, 0, 2 * M_PI);
        cairo_fill(cr);
    }
    icon(cr, name, r.x + (r.w - iconSize) / 2, r.y + (r.h - iconSize) / 2, static_cast<int>(iconSize), fg);
}

// The progress bar: the part already played is a wave that moves while the music plays, the rest a plain line, and a handle in between.
void waveBar(cairo_t* cr, const Rect& r, double frac, bool playing, bool hover) {
    frac = std::clamp(frac, 0.0, 1.0);
    const double cy = r.y + r.h / 2, fx = r.x + frac * r.w, amp = playing ? 3.2 : 1.2, len = 20;
    const double phase = std::chrono::duration<double>(Clock::now() - g.start).count() * 4.0;
    const Color primary = color("primary");
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, 4);
    src(cr, primary);
    cairo_move_to(cr, r.x, cy + std::sin(phase) * amp * std::min(1.0, 0.0 + 0.0));
    for (double x = r.x; x <= fx - 6; x += 2) {
        const double fade = std::min(1.0, (x - r.x) / 24.0);  // starts flat so the left end is tidy
        cairo_line_to(cr, x, cy + std::sin((x - r.x) / len * 2 * M_PI - phase) * amp * fade);
    }
    cairo_stroke(cr);
    src(cr, color("outline_variant"), 0.9);
    cairo_move_to(cr, std::min(r.x + r.w, fx + 8), cy);
    cairo_line_to(cr, r.x + r.w, cy);
    cairo_stroke(cr);
    src(cr, primary);
    rrect(cr, fx - 2.5, cy - (hover || g.drag == Drag::Seek ? 13 : 11), 5, hover || g.drag == Drag::Seek ? 26 : 22, 2.5);
    cairo_fill(cr);
}

void slider(cairo_t* cr, const Rect& r, double frac, bool hover) {
    frac = std::clamp(frac, 0.0, 1.0);
    const double cy = r.y + r.h / 2, fx = r.x + 4 + frac * (r.w - 8), hw = hover || g.drag == Drag::Volume ? 3 : 4;
    src(cr, color("primary"));
    rrect(cr, r.x, cy - 3, std::max(0.0, fx - hw - 4 - r.x), 6, 3);
    cairo_fill(cr);
    src(cr, color("secondary_container"));
    rrect(cr, fx + hw + 4, cy - 3, std::max(0.0, r.x + r.w - fx - hw - 4), 6, 3);
    cairo_fill(cr);
    src(cr, color("primary"));
    rrect(cr, fx - hw / 2, cy - (hover || g.drag == Drag::Volume ? 14 : 12), hw, hover || g.drag == Drag::Volume ? 28 : 24, hw / 2);
    cairo_fill(cr);
}

// The wave, and the two times under it: what changes while the music plays.
void drawProgress(cairo_t* cr) {
    const double dur = g.engine->duration(), pos = g.drag == Drag::Seek ? g.dragFrac * dur : g.shownPosition;
    waveBar(cr, g.bar, dur > 0 ? pos / dur : 0, g.engine->state() == player::State::Playing, g.barHot);
}

void drawNowPlaying(cairo_t* cr, const Rect& card) {
    src(cr, color("surface_container"));
    rrect(cr, card.x, card.y, card.w, card.h, 28);
    cairo_fill(cr);
    const bool hasTrack = g.current >= 0;
    const player::TrackInfo now = hasTrack ? trackInfo(g.current) : player::TrackInfo{};
    const player::TrackInfo* info = hasTrack ? &now : nullptr;
    const double inner = card.w - 2 * kPad;

    // The extras at the very bottom (what the file is made of, and the song that comes next); above them the volume, the controls and the progress;
    // what is left is for the cover and the names. When the window is short the extras give way first.
    const player::StreamInfo& si = g.engine->streamInfo();
    const bool chips = info && g.engine->state() != player::State::Stopped && !si.codec.empty();
    const bool next = info && g.nextIndex >= 0 && g.nextIndex < static_cast<int>(g.queue.size());
    constexpr double chipH = 32, cardH = 76, extrasGap = 14;
    double extrasH = (chips ? chipH : 0) + (chips && next ? extrasGap : 0) + (next ? cardH : 0);
    auto layoutFor = [&](double extras, double& volY, double& ctrlY, double& barY, double& coverSize) {
        const double bottom = card.y + card.h - kPad - (extras > 0 ? extras + 20 : 0);
        volY = bottom - 28;
        ctrlY = volY - 22 - 72;
        barY = ctrlY - 22 - 22;
        coverSize = std::clamp(std::min(inner, barY - 36 - 56 - (card.y + kPad) - 22), 120.0, 320.0);
    };
    double volY, ctrlY, barY, coverSize;
    layoutFor(extrasH, volY, ctrlY, barY, coverSize);
    if (extrasH > 0 && barY - 36 - 56 - (card.y + kPad) - 22 < 190) { extrasH = 0; layoutFor(0, volY, ctrlY, barY, coverSize); }
    const double cx = card.x + card.w / 2, coverX = cx - coverSize / 2, coverY = card.y + kPad;

    // The cover on a Material shape (the one the user picked with a right click). The picture is cut to a square at the size it is drawn once; the shape is
    // the clip, so it can morph into another one when it changes.
    {
        const int px = hidpi::bufferExtent(static_cast<int>(coverSize), g_scale);
        if (!g.coverShaped || g.coverShapedPx != px || g.coverShapedFor != g.cover) {
            if (g.coverShaped) { cairo_surface_destroy(g.coverShaped); g.coverShaped = nullptr; }
            g.coverShaped = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, px, px);
            cairo_t* c2 = mkcr(g.coverShaped);
            if (g.cover) {
                const double iw = cairo_image_surface_get_width(g.cover), ih = cairo_image_surface_get_height(g.cover), sc = std::max(px / iw, px / ih);
                cairo_translate(c2, (px - iw * sc) / 2, (px - ih * sc) / 2);
                cairo_scale(c2, sc, sc);
                cairo_set_source_surface(c2, g.cover, 0, 0);
                cairo_pattern_set_filter(cairo_get_source(c2), CAIRO_FILTER_BEST);
                cairo_paint(c2);
            } else {
                src(c2, color("primary_container"));
                cairo_paint(c2);
            }
            cairo_destroy(c2);
            g.coverShapedPx = px;
            g.coverShapedFor = g.cover;
        }
        const std::string& now = g.saved.coverShape;
        const double t = g.morphing ? std::chrono::duration<double>(Clock::now() - g.morphStart).count() / kMorphSeconds : 1.0;
        if (g.morphing && t >= 1) g.morphing = false;
        cairo_save(cr);
        if (g.morphing) morphPath(cr, g.morphFrom, now, morphEase(t), coverX, coverY, coverSize);
        else shapePath(cr, now, coverX, coverY, coverSize);
        cairo_clip(cr);
        cairo_translate(cr, coverX, coverY);
        cairo_scale(cr, coverSize / px, coverSize / px);
        cairo_set_source_surface(cr, g.coverShaped, 0, 0);
        cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
        cairo_paint(cr);
        cairo_restore(cr);
        g.coverRect = {coverX, coverY, coverSize, coverSize};
    }
    if (!g.cover) icon(cr, "music-notes", coverX + coverSize / 2 - coverSize * 0.18, coverY + coverSize / 2 - coverSize * 0.18, static_cast<int>(coverSize * 0.36), color("on_primary_container"), 0.8);

    // The names.
    // The names, centred and wrapped onto more lines when they are long (nothing is cut while there is room; in a small window the lines are limited).
    const double ty = coverY + coverSize + 18;
    const std::string title = info ? info->title : i18n::tr("Nothing playing");
    const std::string artist = info ? info->artist : "", album = info ? info->album : "";
    const double avail = std::max(40.0, barY - 14 - ty);
    auto block = [&](const std::string& s, double px, bool bold, int maxLines) {
        if (s.empty()) return 0.0;
        const double one = textHeight(s, px, bold), all = textHeight(s, px, bold, inner);
        return std::min(all, one * maxLines);
    };
    int tl = 3, al = 2, bl = 2;
    constexpr double gap = 6;
    for (const int level : {0, 1, 2}) {
        tl = level == 0 ? 3 : level == 1 ? 2 : 1;
        al = level == 0 ? 2 : 1;
        bl = level == 0 ? 2 : 1;
        const double total = block(title, 22, true, tl) + (artist.empty() ? 0 : gap + block(artist, 15, false, al)) + (album.empty() ? 0 : gap + block(album, 13, false, bl));
        if (total <= avail) break;
    }
    double ny = ty;
    ny += text(cr, title, card.x + kPad, ny, 22, true, color("on_surface"), 1, inner, 1, true, tl) + gap;
    if (!artist.empty()) ny += text(cr, artist, card.x + kPad, ny, 15, false, color("on_surface_variant"), 1, inner, 1, true, al) + gap;
    if (!album.empty()) text(cr, album, card.x + kPad, ny, 13, false, color("on_surface_variant"), 0.7, inner, 1, true, bl);

    // The extras, at the bottom of the card.
    if (extrasH > 0) {
        double y = card.y + card.h - kPad - extrasH;
        if (chips) {
            std::string codec = si.codec;
            for (char& c : codec) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            if (codec.rfind("PCM", 0) == 0) codec = "WAV";
            std::vector<std::string> labels{codec};
            if (si.bitrateKbps > 0) labels.push_back(std::to_string(si.bitrateKbps) + " kbps");
            if (si.sampleRate > 0) { char b[24]; std::snprintf(b, sizeof b, "%g kHz", si.sampleRate / 1000.0); labels.push_back(b); }
            if (si.channels > 0) labels.push_back(si.channels == 1 ? "Mono" : si.channels == 2 ? "Stereo" : std::to_string(si.channels) + " ch");
            double total = -8;
            for (const std::string& l : labels) total += textWidth(l, 13, true) + 28 + 8;
            double x = cx - total / 2;
            for (const std::string& l : labels) {
                const double w = textWidth(l, 13, true) + 28;
                src(cr, color("surface_container_highest"));
                rrect(cr, x, y, w, chipH, chipH / 2);
                cairo_fill(cr);
                text(cr, l, x + 14, y + (chipH - 17) / 2, 13, true, color("on_surface_variant"));
                x += w + 8;
            }
            y += chipH + extrasGap;
        }
        if (next) {
            const Rect c{card.x + kPad, y, inner, cardH};
            const bool hov = hot(c, UpNext);
            src(cr, hov ? mix(color("on_surface"), color("surface_container_high"), 0.08) : color("surface_container_high"));
            rrect(cr, c.x, c.y, c.w, c.h, 24);
            cairo_fill(cr);
            src(cr, color("secondary_container"));
            shapePath(cr, "Cookie9Sided", c.x + 14, c.y + 14, 48);
            cairo_fill(cr);
            icon(cr, "skip-next", c.x + 14 + 12, c.y + 14 + 12, 24, color("on_secondary_container"));
            const player::TrackInfo nt = trackInfo(g.nextIndex);
            text(cr, i18n::tr("Up next"), c.x + 78, c.y + 12, 12, false, color("on_surface_variant"), 0.8, c.w - 78 - 16);
            text(cr, nt.title, c.x + 78, c.y + 29, 16, true, color("on_surface"), 1, c.w - 78 - 16);
            text(cr, nt.artist, c.x + 78, c.y + 51, 13, false, color("on_surface_variant"), 0.8, c.w - 78 - 16);
        }
    }

    // The progress is drawn apart (drawProgress): it moves every frame, the rest of the window does not.
    g.bar = {card.x + kPad, barY - 12, inner, 24};
    g.barHot = hot({g.bar.x, g.bar.y - 8, g.bar.w, g.bar.h + 16}, Progress);
    {   // the two times change once a second: they are part of the full draw
        const double d = g.engine->duration(), p = g.drag == Drag::Seek ? g.dragFrac * d : g.shownPosition;
        g.timeDrawn = static_cast<int>(p);
        text(cr, fmtTime(p), g.bar.x, g.bar.y + 26, 12, false, color("on_surface_variant"));
        text(cr, fmtTime(d), g.bar.x, g.bar.y + 26, 12, false, color("on_surface_variant"), 1, g.bar.w, 2);
    }

    // The controls.
    const double mid = card.x + card.w / 2, cyc = ctrlY + 36;
    roundButton(cr, {mid - 36 - 12 - 52 - 12 - 44, cyc - 22, 44, 44}, BtnShuffle, "shuffle", false, g.saved.shuffle, 22);
    roundButton(cr, {mid - 36 - 12 - 52, cyc - 26, 52, 52}, BtnPrev, "skip-previous", false, false, 26);
    {
        const Rect r{mid - 36, ctrlY, 72, 72};
        const bool playing = g.engine->state() == player::State::Playing;
        const bool hov = hot(r, BtnPlay);
        src(cr, hov ? mix(color("on_primary"), color("primary"), 0.12) : color("primary"));
        shapePath(cr, playing ? "Cookie9Sided" : "Circle", r.x, r.y, r.w);
        cairo_fill(cr);
        icon(cr, playing ? "pause" : "play", r.x + 20, r.y + 20, 32, color("on_primary"));
    }
    roundButton(cr, {mid + 36 + 12, cyc - 26, 52, 52}, BtnNext, "skip-next", false, false, 26);
    roundButton(cr, {mid + 36 + 12 + 52 + 12, cyc - 22, 44, 44}, BtnRepeat, g.saved.repeat == 2 ? "repeat-one" : "repeat", false, g.saved.repeat != 0, 22);

    // The volume.
    icon(cr, g.engine->volume() <= 0.001f ? "volume-cross" : g.engine->volume() < 0.5f ? "volume-small" : "volume-loud", card.x + kPad, volY + 2, 24, color("on_surface_variant"));
    const Rect vr{card.x + kPad + 36, volY, inner - 36 - 44, 28};
    slider(cr, vr, g.engine->volume(), hot({vr.x - 6, vr.y - 6, vr.w + 12, vr.h + 12}, VolumeBar));
    char pct[8];
    std::snprintf(pct, sizeof pct, "%d%%", static_cast<int>(std::lround(g.engine->volume() * 100)));
    text(cr, pct, card.x + card.w - kPad - 40, volY + 5, 13, false, color("on_surface_variant"), 1, 40, 2);
}

// ---- the lyrics ------------------------------------------------------------------------------------------------------------------------
int currentLyric(double pos) {
    int cur = -1;
    for (size_t i = 0; i < g.lyrics.size(); i++) { if (g.lyrics[i].time <= pos + 0.15) cur = static_cast<int>(i); else break; }
    return cur;
}
#include "lyrics.h"

// ---- a text field (the search, the name of a playlist) -----------------------------------------------------------------------------------------
void drawField(cairo_t* cr, const Rect& r, int id, const Field& f, int which, const std::string& placeholder, bool clearButton) {
    const bool focused = g.focus == which, hov = hot(r, id);
    const Color bg = color(focused ? "surface_container_highest" : "surface_container_high");
    src(cr, hov && !focused ? mix(color("on_surface"), bg, 0.06) : bg);
    rrect(cr, r.x, r.y, r.w, r.h, r.h / 2);
    cairo_fill(cr);
    if (focused) {
        src(cr, color("primary"));
        cairo_set_line_width(cr, 2);
        rrect(cr, r.x + 1, r.y + 1, r.w - 2, r.h - 2, r.h / 2 - 1);
        cairo_stroke(cr);
    }
    icon(cr, "magnifer", r.x + 16, r.y + (r.h - 22) / 2, 22, color("on_surface_variant"));
    const double tx = r.x + 46, tw = r.w - 46 - (clearButton && !f.s.empty() ? 46 : 18);
    if (f.s.empty()) text(cr, placeholder, tx, r.y + (r.h - 18) / 2, 15, false, color("on_surface_variant"), 0.7, tw);
    else text(cr, f.s, tx, r.y + (r.h - 18) / 2, 15, false, color("on_surface"), 1, tw);
    if (focused && g.caretOn) {
        const double cw = textWidth(f.s.substr(0, std::min(f.cur, f.s.size())), 15, false);
        src(cr, color("on_surface"));
        cairo_rectangle(cr, tx + std::min(cw, tw), r.y + (r.h - 22) / 2, 2, 22);
        cairo_fill(cr);
    }
    if (clearButton && !f.s.empty()) {
        const Rect x{r.x + r.w - 38, r.y + (r.h - 28) / 2, 28, 28};
        const bool xh = hot(x, SearchClear);
        if (xh) { src(cr, color("on_surface"), 0.1); cairo_arc(cr, x.x + 14, x.y + 14, 14, 0, 2 * M_PI); cairo_fill(cr); }
        icon(cr, "close-circle", x.x + 4, x.y + 4, 20, color("on_surface_variant"));
    }
}

// ---- the queue -------------------------------------------------------------------------------------------------------------------------------
void drawQueue(cairo_t* cr, const Rect& whole) {
    const Rect searchRect{whole.x + 4, whole.y, whole.w - 8, 44};
    drawField(cr, searchRect, SearchField, g.search, 1, i18n::tr("Search songs"), true);
    if (!g.search.s.empty() && !g.queue.empty()) {
        const std::string n = std::to_string(g.view.size()) + " / " + std::to_string(g.queue.size());
        text(cr, n, searchRect.x + searchRect.w - 46 - 90, searchRect.y + 14, 13, false, color("on_surface_variant"), 0.8, 90, 2);
    }
    const Rect area{whole.x, whole.y + 56, whole.w, whole.h - 56};
    if (g.queue.empty() || g.view.empty()) {
        const std::string msg = g.queue.empty() ? i18n::tr("The queue is empty. Open a folder with the button above.") : i18n::tr("No song matches your search");
        placeholder(cr, area, g.queue.empty() ? "folder-open" : "magnifer", msg);
        return;
    }
    constexpr double rowH = 56, gap = 4;
    const int rows = static_cast<int>(g.view.size());
    const double content = rows * (rowH + gap) - gap;
    g.queueMax = std::max(0.0, content - area.h);
    if (g.queueToCurrent && g.current >= 0) {
        const auto it = std::find(g.view.begin(), g.view.end(), g.current);
        if (it != g.view.end()) {
            const double top = (it - g.view.begin()) * (rowH + gap), bottom = top + rowH;
            if (top < g.queuePos) g.queuePos = std::max(0.0, top - 8);
            else if (bottom > g.queuePos + area.h) g.queuePos = std::min(g.queueMax, bottom - area.h + 8);
        }
        g.queueToCurrent = false;
    }
    g.queuePos = std::clamp(g.queuePos, 0.0, g.queueMax);
    cairo_save(cr);
    cairo_rectangle(cr, area.x, area.y, area.w, area.h);
    cairo_clip(cr);
    const double w = area.w - (g.queueMax > 0 ? 10 : 0);
    const double off = g.queuePos + g.queueBand.over;
    const int first = std::max(0, static_cast<int>(off / (rowH + gap)));
    g_scanner.focus = g.view[static_cast<size_t>(std::min(first, rows - 1))];  // the scanner reads the tags from the rows on screen onwards
    const int last = std::min(rows - 1, static_cast<int>((off + area.h) / (rowH + gap)));
    for (int k = first; k <= last; k++) {
        const int i = g.view[static_cast<size_t>(k)];
        const double y = area.y + k * (rowH + gap) - off;
        const Rect row{area.x, y, w, rowH};
        const bool now = i == g.current, hov = hotIn(row, area, QueueRow, i), marked = g.focus == 1 && k == g.selPos && !g.search.s.empty();
        const player::TrackInfo ti = trackInfo(i);
        const Color bg = now ? color("secondary_container") : color("surface_container_high"), fg = now ? color("on_secondary_container") : color("on_surface");
        src(cr, hov && !now ? mix(fg, bg, 0.08) : bg);
        rrect(cr, row.x, row.y, row.w, row.h, 18);
        cairo_fill(cr);
        if (marked) {  // the result that Enter plays
            src(cr, color("primary"));
            cairo_set_line_width(cr, 2);
            rrect(cr, row.x + 1, row.y + 1, row.w - 2, row.h - 2, 17);
            cairo_stroke(cr);
        }
        if (now) icon(cr, g.engine->state() == player::State::Playing ? "play" : "pause", row.x + 16, row.y + (rowH - 22) / 2, 22, fg);
        else text(cr, std::to_string(i + 1), row.x + 8, row.y + (rowH - 15) / 2, 13, false, color("on_surface_variant"), 0.8, 36, 1);
        text(cr, ti.title, row.x + 52, row.y + 9, 15, true, fg, 1, row.w - 52 - 70);
        text(cr, ti.artist, row.x + 52, row.y + 31, 12, false, fg, 0.7, row.w - 52 - 70);
        if (ti.duration > 0) text(cr, fmtTime(ti.duration), row.x + row.w - 16 - 50, row.y + (rowH - 14) / 2, 13, false, fg, 0.7, 50, 2);
    }
    cairo_restore(cr);
    if (g.queueMax > 0 && g.queueBand.thumbAlpha() > 0) {  // the scroll mark: shown while the wheel moves, then it fades
        const double th = std::max(36.0, area.h * area.h / content), ty = area.y + (area.h - th) * (g.queuePos / g.queueMax);
        src(cr, color("on_surface_variant"), 0.35 * g.queueBand.thumbAlpha());
        rrect(cr, area.x + area.w - 4, ty, 4, th, 2);
        cairo_fill(cr);
    }
}

// ---- the playlists ----------------------------------------------------------------------------------------------------------------------------
void drawPlaylists(cairo_t* cr, const Rect& whole) {
    if (g.playlistsDirty) refreshPlaylists();
    const bool canSave = !g.queue.empty() && !cleanPlaylistName(g.plName.s).empty();
    const std::string saveLabel = i18n::tr("Save queue");
    const double saveW = textWidth(saveLabel, 15, true) + 70;
    drawField(cr, {whole.x + 4, whole.y, whole.w - 8 - saveW - 8, 44}, NameField, g.plName, 2, i18n::tr("Name of a new playlist"), false);
    {
        const Rect b{whole.x + whole.w - 4 - saveW, whole.y, saveW, 44};
        const bool hov = canSave && hot(b, SaveList);
        const Color bg = color("primary"), fg = color("on_primary");
        src(cr, hov ? mix(fg, bg, 0.12) : bg, canSave ? 1.0 : 0.35);
        rrect(cr, b.x, b.y, b.w, b.h, 22);
        cairo_fill(cr);
        icon(cr, "playlist", b.x + 18, b.y + 11, 22, fg, canSave ? 1.0 : 0.6);
        text(cr, saveLabel, b.x + 48, b.y + 13, 15, true, fg, canSave ? 1.0 : 0.6);
    }
    if (!g.plNote.empty()) text(cr, g.plNote, whole.x + 8, whole.y + 52, 12, false, color("primary"), 0.9, whole.w - 16);
    const Rect area{whole.x, whole.y + 72, whole.w, whole.h - 72};
    if (g.playlists.empty()) {
        const std::string msg = i18n::tr("No playlists yet. Type a name above to save the queue.");
        placeholder(cr, area, "playlist", msg);
        return;
    }
    constexpr double rowH = 64, gap = 4;
    const double content = g.playlists.size() * (rowH + gap) - gap;
    g.plMax = std::max(0.0, content - area.h);
    g.plPos = std::clamp(g.plPos, 0.0, g.plMax);
    cairo_save(cr);
    cairo_rectangle(cr, area.x, area.y, area.w, area.h);
    cairo_clip(cr);
    const double w = area.w - (g.plMax > 0 ? 10 : 0), off = g.plPos + g.plBand.over;
    for (size_t i = 0; i < g.playlists.size(); i++) {
        const double y = area.y + i * (rowH + gap) - off;
        if (y + rowH < area.y || y > area.y + area.h) continue;
        const PlaylistInfo& pl = g.playlists[i];
        const Rect row{area.x, y, w, rowH}, del{row.x + row.w - 16 - 40, row.y + (rowH - 40) / 2, 40, 40};
        const bool hov = hotIn(row, area, PlaylistRow, static_cast<int>(i)), delHot = hotIn(del, area, PlaylistDelete, static_cast<int>(i));
        const Color bg = color("surface_container_high"), fg = color("on_surface");
        src(cr, hov ? mix(fg, bg, 0.08) : bg);
        rrect(cr, row.x, row.y, row.w, row.h, 20);
        cairo_fill(cr);
        src(cr, color("secondary_container"));
        shapePath(cr, "Cookie9Sided", row.x + 12, row.y + 10, 44);
        cairo_fill(cr);
        icon(cr, "playlist", row.x + 12 + 11, row.y + 10 + 11, 22, color("on_secondary_container"));
        text(cr, pl.name, row.x + 70, row.y + 12, 16, true, fg, 1, row.w - 70 - 72);
        text(cr, std::to_string(pl.count) + " " + i18n::tr("songs"), row.x + 70, row.y + 36, 13, false, fg, 0.7, row.w - 70 - 72);
        src(cr, delHot ? color("error_container") : color("surface_container_highest"), hov || delHot ? 1.0 : 0.0);
        cairo_arc(cr, del.x + 20, del.y + 20, 20, 0, 2 * M_PI);
        cairo_fill(cr);
        if (hov || delHot) icon(cr, "close-circle", del.x + 9, del.y + 9, 22, color(delHot ? "on_error_container" : "on_surface_variant"));
    }
    cairo_restore(cr);
    if (g.plMax > 0 && g.plBand.thumbAlpha() > 0) {
        const double th = std::max(36.0, area.h * area.h / content), ty = area.y + (area.h - th) * (g.plPos / g.plMax);
        src(cr, color("on_surface_variant"), 0.35 * g.plBand.thumbAlpha());
        rrect(cr, area.x + area.w - 4, ty, 4, th, 2);
        cairo_fill(cr);
    }
}

// The look of the lyrics as a drop-down like the ones of Settings: a pill with the name and a segment with an arrow; the list opens under it.
void drawLyricStyleDropdown(cairo_t* cr, const Rect& area) {
    const std::string name = lyricStyleName(g.saved.lyricStyle);
    constexpr double h = 36, seg = 40, gap = 2;
    const double w = textWidth(name, 14, true) + 40;
    const Rect label{area.x + area.w - 10 - w - gap - seg, area.y + 10, w, h}, arrow{label.x + w + gap, label.y, seg, h};
    const bool hl = hot(label, BtnLyricStyle), ha = hot(arrow, BtnLyricStyle);
    const Color bg = color("secondary_container"), fg = color("on_secondary_container");
    auto segment = [&](const Rect& r, bool hov, double left, double right) {
        src(cr, hov ? mix(fg, bg, 0.1) : bg);
        cairo_new_sub_path(cr);
        cairo_arc(cr, r.x + r.w - right, r.y + right, right, -M_PI / 2, 0);
        cairo_arc(cr, r.x + r.w - right, r.y + r.h - right, right, 0, M_PI / 2);
        cairo_arc(cr, r.x + left, r.y + r.h - left, left, M_PI / 2, M_PI);
        cairo_arc(cr, r.x + left, r.y + left, left, M_PI, 1.5 * M_PI);
        cairo_close_path(cr);
        cairo_fill(cr);
    };
    segment(label, hl, h / 2, 6);
    segment(arrow, ha, 6, h / 2);
    text(cr, name, label.x + 20, label.y + (h - textHeight(name, 14, true)) / 2, 14, true, fg);
    icon(cr, "alt-arrow-down", arrow.x + (seg - 20) / 2, arrow.y + (h - 20) / 2, 20, fg);
    if (!g.styleMenu) return;
    constexpr double rowH = 40, pad = 8;
    double mw = 0;
    for (int i = 0; i < LyStyleCount; i++) mw = std::max(mw, textWidth(lyricStyleName(i), 14, true));
    mw += 2 * 16 + 28 + 8;  // padding, the check, a gap
    const double mh = static_cast<int>(LyStyleCount) * rowH + 2 * pad;
    const Rect menu{arrow.x + seg - mw, label.y + h + 6, mw, mh};
    hot(menu, LyStyleMenuBg);
    src(cr, color("surface_container_high"));
    rrect(cr, menu.x, menu.y, menu.w, menu.h, 16);
    cairo_fill(cr);
    for (int i = 0; i < LyStyleCount; i++) {
        const Rect r{menu.x + pad, menu.y + pad + i * rowH, menu.w - 2 * pad, rowH};
        const bool on = i == g.saved.lyricStyle, hov = hot(r, LyStyleItem, i);
        if (on || hov) { src(cr, on ? color("secondary_container") : color("surface_container_highest")); rrect(cr, r.x, r.y, r.w, r.h, 12); cairo_fill(cr); }
        if (on) icon(cr, "check-circle", r.x + 10, r.y + (rowH - 20) / 2, 20, color("on_secondary_container"));
        text(cr, lyricStyleName(i), r.x + 10 + 28, r.y + (rowH - textHeight(lyricStyleName(i), 14, true)) / 2, 14, true, color(on ? "on_secondary_container" : "on_surface"));
    }
}

// What a tab shows inside the right card.
void drawTabContent(cairo_t* cr, const Rect& area, int tab) {
    if (tab == 0) {
        drawLyrics(cr, area);
        if (!g.lyrics.empty()) drawLyricStyleDropdown(cr, area);
    } else if (tab == 1) drawQueue(cr, area);
    else drawPlaylists(cr, area);
}

void drawRight(cairo_t* cr, const Rect& card) {
    src(cr, color("surface_container"));
    rrect(cr, card.x, card.y, card.w, card.h, 28);
    cairo_fill(cr);
    const Rect area{card.x + 12, card.y + 12, card.w - 24, card.h - 24};
    if (g.slide.running()) drawSlide(cr, area, g.slide, g.hits, [&] { drawTabContent(cr, area, g.tab); });
    else drawTabContent(cr, area, g.tab);
}

// Goes to another tab with the slide of the Tools window: the tab that leaves is drawn once into a picture first.
void setTab(int to) {
    if (to == g.tab) return;
    const double cx = kEdge + kLeftW + kGap, cw = g.width - 2 * kEdge - kLeftW - kGap, ch = g.height - kEdge - kTop;
    const Rect area{cx + 12, kTop + 12, cw - 24, ch - 24};
    const size_t keep = g.hits.size();
    const int from = g.tab;
    g.slide.begin(snapshotRegion(area, g.scale.factor(), [&](cairo_t* c) { drawTabContent(c, area, from); }), to > from ? 1 : -1);
    g.hits.resize(keep);
    g.tab = to;
}

// The three tabs sit in the header like the ones of the Tools window: one capsule, the open tab is a filled pill with its name that glides to the tab that is
// clicked, the others are just their icon. It is centred in the window, between the name and the buttons.
void drawTabs(cairo_t* cr, double W, double minX, double maxX, double y, double h) {
    const std::string names[3] = {i18n::tr("Lyrics"), i18n::tr("Queue"), i18n::tr("Playlists")};
    const char* icons[3] = {"music-notes", "playlist", "checklist-minimalistic"};
    const int ids[3] = {TabLyrics, TabQueue, TabPlaylists};
    const int order[3] = {1, 0, 2};
    constexpr double pad = 4, padX = 18, gap = 8, ic = 20, btnH = 36;
    double widths[3], total = 2 * pad, full = 2 * pad;
    for (int k = 0; k < 3; k++) full += 2 * padX + ic + gap + textWidth(names[order[k]], 15, true);
    const bool allNames = full <= maxX - minX;  // every tab shows its name when there is room, otherwise only the open one
    for (int k = 0; k < 3; k++) {
        const int i = order[k];
        widths[k] = 2 * padX + ic + (allNames || g.tab == i ? gap + textWidth(names[i], 15, true) : 0);
        total += widths[k];
    }
    const double x0 = std::clamp((W - total) / 2, minX, std::max(minX, maxX - total));
    const double by = y + (h - btnH) / 2;
    rrect(cr, x0, y, total, h, h / 2);
    src(cr, color("surface_container_high"));
    cairo_fill(cr);
    double xs[3], x = x0 + pad;
    for (int k = 0; k < 3; k++) { xs[k] = x; x += widths[k]; }
    int on = 0;
    for (int k = 0; k < 3; k++) if (order[k] == g.tab) on = k;
    if (g.tabHw <= 0) { g.tabHx = xs[on]; g.tabHw = widths[on]; }
    g.tabBusy = std::abs(g.tabHx - xs[on]) > 0.4 || std::abs(g.tabHw - widths[on]) > 0.4;
    g.tabHx += (xs[on] - g.tabHx) * 0.3;
    g.tabHw += (widths[on] - g.tabHw) * 0.3;
    if (!g.tabBusy) { g.tabHx = xs[on]; g.tabHw = widths[on]; }
    rrect(cr, g.tabHx, by, g.tabHw, btnH, btnH / 2);
    src(cr, color("primary"));
    cairo_fill(cr);
    for (int k = 0; k < 3; k++) {
        const int i = order[k];
        const Rect r{xs[k], by, widths[k], btnH};
        const bool open = g.tab == i, hov = hot(r, ids[i]);
        if (hov && !open) { rrect(cr, r.x, r.y, r.w, r.h, btnH / 2); src(cr, color("surface_container_highest")); cairo_fill(cr); }
        const double over = std::clamp(1 - std::abs(r.x + r.w / 2 - (g.tabHx + g.tabHw / 2)) / (r.w / 2), 0.0, 1.0);
        const Color c = mix(color("on_primary"), color(hov ? "on_surface" : "on_surface_variant"), over);
        icon(cr, icons[i], r.x + padX, r.y + (btnH - ic) / 2, static_cast<int>(ic), c);
        if (allNames || open) text(cr, names[i], r.x + padX + ic + gap, r.y + (btnH - textHeight(names[i], 15, true)) / 2, 15, true, c);
    }
}

// The menu of the cover: a grid of the shapes, the one in use marked. It opens where the right click was.
void drawShapeMenu(cairo_t* cr, int W, int H) {
    constexpr int cols = 5;
    constexpr double tile = 52, gap = 8, pad = 12;
    const int rows = (kCoverShapeCount + cols - 1) / cols;
    const double w = cols * tile + (cols - 1) * gap + 2 * pad, h = rows * tile + (rows - 1) * gap + 2 * pad;
    const double x = std::clamp(g.shapeMenuX, 8.0, W - w - 8.0), y = std::clamp(g.shapeMenuY, 8.0, H - h - 8.0);
    const double t = std::clamp(std::chrono::duration<double>(Clock::now() - g.shapeMenuOpened).count() / 0.12, 0.0, 1.0);
    g.shapeMenuBusy = t < 1;
    cairo_save(cr);
    cairo_translate(cr, x, y);
    const double sc = 0.9 + 0.1 * morphEase(t);  // the menu pops with a little bounce
    cairo_scale(cr, sc, sc);
    cairo_translate(cr, -x, -y);
    cairo_push_group(cr);
    hot({x, y, w, h}, ShapeMenuBg);
    src(cr, color("surface_container_high"));
    rrect(cr, x, y, w, h, 24);
    cairo_fill(cr);
    for (int i = 0; i < kCoverShapeCount; i++) {
        const Rect r{x + pad + (i % cols) * (tile + gap), y + pad + (i / cols) * (tile + gap), tile, tile};
        const bool on = g.saved.coverShape == kCoverShapes[i], hov = hot(r, ShapeTile, i);
        if (on || hov) { src(cr, on ? color("secondary_container") : color("surface_container_highest")); rrect(cr, r.x, r.y, r.w, r.h, 16); cairo_fill(cr); }
        shapePath(cr, kCoverShapes[i], r.x + 8, r.y + 8, tile - 16);
        src(cr, on ? color("primary") : color("on_surface_variant"), on ? 1.0 : 0.85);
        cairo_fill(cr);
    }
    cairo_pop_group_to_source(cr);
    cairo_paint_with_alpha(cr, t);
    cairo_restore(cr);
}

void drawWindow(cairo_t* cr, int W, int H) {
    g.hits.clear();
    cairo_rectangle(cr, 0, 0, W, H);  // (square: the compositor rounds the corners of its windows, Hyprland does it with its own radius)
    src(cr, color("background"));
    cairo_fill(cr);
    // The logo: a Material shape with a music icon, and the name. (The header is laid out like the one of Fil3s: buttons of 44 at 16 from the top and the
    // right edge, 6 apart, so the two programs look like one family.)
    constexpr double headY = 16, headBtn = 44, headMargin = 16, headGap = 6, logo = 48;
    const double headMid = headY + headBtn / 2;
    shapePath(cr, "Cookie12Sided", kEdge, headMid - logo / 2, logo);
    src(cr, color("primary_container"));
    cairo_fill(cr);
    icon(cr, "music-notes", kEdge + 12, headMid - 12, 24, color("on_primary_container"));
    text(cr, "Play3r", kEdge + logo + 14, headMid - textHeight("Play3r", 26, true) / 2, 26, true, color("on_surface"));
    // The buttons of the corner.
    const Rect close{W - headMargin - headBtn, headY, headBtn, headBtn}, open{close.x - headGap - headBtn, headY, headBtn, headBtn};
    for (auto [r, id, ic] : {std::tuple<Rect, int, const char*>{open, BtnOpen, "folder-open"}, {close, BtnClose, "close-circle"}}) {
        const bool hov = hot(r, id);
        src(cr, id == BtnClose && hov ? color("error_container") : hov ? color("surface_container_highest") : color("surface_container_high"));
        cairo_arc(cr, r.x + 22, r.y + 22, 22, 0, 2 * M_PI);
        cairo_fill(cr);
        icon(cr, ic, r.x + 11, r.y + 11, 22, color(id == BtnClose && hov ? "on_error_container" : "on_surface"));
    }
    drawTabs(cr, W, kEdge + logo + 14 + 110, open.x - 16, headY, headBtn);
    const double bottom = H - kEdge;
    drawNowPlaying(cr, {kEdge, kTop, kLeftW, bottom - kTop});
    drawRight(cr, {kEdge + kLeftW + kGap, kTop, W - 2 * kEdge - kLeftW - kGap, bottom - kTop});
    if (g.shapeMenu) drawShapeMenu(cr, W, H);
}
