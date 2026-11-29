#include "ui_widgets.hpp"

#include <pango/pangocairo.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>

namespace lg {

namespace {

constexpr double kPi = 3.14159265358979323846;

void pathRoundedRect(cairo_t* cr, float x, float y, float w, float h, float r) {
    float rad = std::min(r, std::min(w, h) * 0.5f);
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - rad, y + rad, rad, -kPi * 0.5, 0.0);
    cairo_arc(cr, x + w - rad, y + h - rad, rad, 0.0, kPi * 0.5);
    cairo_arc(cr, x + rad, y + h - rad, rad, kPi * 0.5, kPi);
    cairo_arc(cr, x + rad, y + rad, rad, kPi, kPi * 1.5);
    cairo_close_path(cr);
}

void drawText(cairo_t* cr,
              const std::string& text,
              float x,
              float y,
              float maxWidth,
              const char* fontDescStr,
              double r,
              double g,
              double b,
              double a,
              PangoAlignment align = PANGO_ALIGN_LEFT,
              bool centerVert = false,
              float boxHeight = 0.0f) {
    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_from_string(fontDescStr);
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);

    pango_layout_set_text(layout, text.c_str(), -1);
    if (maxWidth > 0.0f) {
        pango_layout_set_width(layout, static_cast<int>(maxWidth * PANGO_SCALE));
        pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
    }
    pango_layout_set_alignment(layout, align);

    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    double drawY = y;
    if (centerVert && boxHeight > 0.0f) {
        drawY = y + (boxHeight - static_cast<double>(th)) * 0.5;
    }

    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, x, drawY);
    pango_cairo_show_layout(cr, layout);
    cairo_new_path(cr);
    cairo_restore(cr);

    g_object_unref(layout);
}

Rgba inkPrimary(bool darkInk) {
    return darkInk ? Rgba{0.08, 0.10, 0.14, 0.94} : Rgba{0.98, 0.99, 1.00, 0.96};
}

Rgba inkSecondary(bool darkInk) {
    return darkInk ? Rgba{0.20, 0.24, 0.30, 0.72} : Rgba{0.84, 0.89, 0.96, 0.72};
}

void drawWifiGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, size * 0.13);
    for (int i = 0; i < 3; ++i) {
        float rad = size * (0.25f + i * 0.21f);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy + size * 0.28f, rad, -kPi * 0.78, -kPi * 0.22);
        cairo_stroke(cr);
    }
    cairo_new_sub_path(cr);
    cairo_arc(cr, cx, cy + size * 0.30f, size * 0.085f, 0.0, 2.0 * kPi);
    cairo_fill(cr);
    cairo_restore(cr);
}

void drawBluetoothGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_set_line_width(cr, size * 0.12);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    float s = size * 0.40f;
    cairo_move_to(cr, cx - s * 0.52f, cy - s * 0.42f);
    cairo_line_to(cr, cx + s * 0.52f, cy + s * 0.42f);
    cairo_line_to(cr, cx, cy + s * 0.92f);
    cairo_line_to(cr, cx, cy - s * 0.92f);
    cairo_line_to(cr, cx + s * 0.52f, cy - s * 0.42f);
    cairo_line_to(cr, cx - s * 0.52f, cy + s * 0.42f);
    cairo_stroke(cr);
    cairo_restore(cr);
}

void drawAirDropGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_set_line_width(cr, size * 0.11);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (int i = 0; i < 3; ++i) {
        float r = size * (0.16f + i * 0.15f);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy + size * 0.06f, r, -kPi * 1.18, kPi * 0.18);
        cairo_stroke(cr);
    }
    cairo_new_sub_path(cr);
    cairo_arc(cr, cx, cy + size * 0.10f, size * 0.065f, 0.0, 2.0 * kPi);
    cairo_fill(cr);
    cairo_restore(cr);
}

void drawSearchGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_set_line_width(cr, size * 0.13);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    float r = size * 0.30f;
    cairo_new_sub_path(cr);
    cairo_arc(cr, cx - size * 0.08f, cy - size * 0.08f, r, 0.0, 2.0 * kPi);
    cairo_stroke(cr);
    cairo_move_to(cr, cx + r * 0.52f, cy + r * 0.52f);
    cairo_line_to(cr, cx + size * 0.40f, cy + size * 0.40f);
    cairo_stroke(cr);
    cairo_restore(cr);
}

void drawSunGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_arc(cr, cx, cy, size * 0.22f, 0.0, 2.0 * kPi);
    cairo_fill(cr);
    cairo_set_line_width(cr, size * 0.11);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (int i = 0; i < 8; ++i) {
        double ang = i * (kPi / 4.0);
        cairo_move_to(cr, cx + std::cos(ang) * size * 0.33, cy + std::sin(ang) * size * 0.33);
        cairo_line_to(cr, cx + std::cos(ang) * size * 0.46, cy + std::sin(ang) * size * 0.46);
    }
    cairo_stroke(cr);
    cairo_restore(cr);
}

void drawSpeakerGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col, bool waves) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    float s = size * 0.42f;
    cairo_move_to(cr, cx - s * 0.85f, cy - s * 0.34f);
    cairo_line_to(cr, cx - s * 0.36f, cy - s * 0.34f);
    cairo_line_to(cr, cx + s * 0.14f, cy - s * 0.78f);
    cairo_line_to(cr, cx + s * 0.14f, cy + s * 0.78f);
    cairo_line_to(cr, cx - s * 0.36f, cy + s * 0.34f);
    cairo_line_to(cr, cx - s * 0.85f, cy + s * 0.34f);
    cairo_close_path(cr);
    cairo_fill(cr);
    if (waves) {
        cairo_set_line_width(cr, size * 0.10);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx + s * 0.22f, cy, s * 0.44f, -0.7, 0.7);
        cairo_stroke(cr);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx + s * 0.22f, cy, s * 0.78f, -0.75, 0.75);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
}

void drawMoonGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_arc(cr, cx, cy, size * 0.36f, 0.35, 2.0 * kPi - 0.75);
    cairo_arc_negative(cr, cx + size * 0.18f, cy - size * 0.12f, size * 0.26f, 2.0 * kPi - 0.45, 0.75);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_restore(cr);
}

[[maybe_unused]] void drawControlCenterGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_set_line_width(cr, 1.15);
    float w = size * 0.82f;
    float h = size * 0.36f;
    pathRoundedRect(cr, cx - w * 0.5f, cy - h - 1.5f, w, h, h * 0.5f);
    cairo_stroke(cr);
    cairo_arc(cr, cx + w * 0.22f, cy - h * 0.5f - 1.5f, h * 0.34f, 0.0, 2.0 * kPi);
    cairo_fill(cr);

    pathRoundedRect(cr, cx - w * 0.5f, cy + 1.5f, w, h, h * 0.5f);
    cairo_stroke(cr);
    cairo_arc(cr, cx - w * 0.22f, cy + h * 0.5f + 1.5f, h * 0.34f, 0.0, 2.0 * kPi);
    cairo_fill(cr);
    cairo_restore(cr);
}

// Translucent glass clock face matching liquid-glass-macos.jpg World Clocks
void drawTranslucentClock(cairo_t* cr, float cx, float cy, float radius, int hour, int minute) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, radius, 0.0, 2.0 * kPi);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.12);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.32);
    cairo_set_line_width(cr, 0.9);
    cairo_stroke(cr);

    for (int i = 0; i < 12; ++i) {
        double a = (i * 30.0 - 90.0) * kPi / 180.0;
        char buf[4];
        std::snprintf(buf, sizeof(buf), "%d", i == 0 ? 12 : i);
        float tx = cx + static_cast<float>(std::cos(a)) * radius * 0.72f - 6.0f;
        float ty = cy + static_cast<float>(std::sin(a)) * radius * 0.72f - 4.0f;
        drawText(cr, buf, tx, ty, 12.0f, "Sans 4.5", 0.96, 0.98, 1.0, 0.80, PANGO_ALIGN_CENTER);
    }

    double hAng = (((hour % 12) + minute / 60.0) * 30.0 - 90.0) * kPi / 180.0;
    double mAng = (minute * 6.0 - 90.0) * kPi / 180.0;

    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_source_rgba(cr, 0.98, 0.99, 1.0, 0.95);
    cairo_set_line_width(cr, 1.6);
    cairo_move_to(cr, cx, cy);
    cairo_line_to(cr, cx + std::cos(hAng) * radius * 0.44, cy + std::sin(hAng) * radius * 0.44);
    cairo_stroke(cr);

    cairo_set_line_width(cr, 1.15);
    cairo_move_to(cr, cx, cy);
    cairo_line_to(cr, cx + std::cos(mAng) * radius * 0.68, cy + std::sin(mAng) * radius * 0.68);
    cairo_stroke(cr);

    cairo_arc(cr, cx, cy, 1.8, 0.0, 2.0 * kPi);
    cairo_set_source_rgba(cr, 1.0, 0.62, 0.18, 0.98);
    cairo_fill(cr);
    cairo_restore(cr);
}

void drawGearIcon(cairo_t* cr, float cx, float cy, float rad, Rgba col, int teeth = 12) {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_set_line_width(cr, rad * 0.20);
    cairo_arc(cr, cx, cy, rad * 0.72, 0.0, 2.0 * kPi);
    cairo_stroke(cr);
    cairo_set_line_width(cr, rad * 0.11);
    cairo_arc(cr, cx, cy, rad * 0.42, 0.0, 2.0 * kPi);
    cairo_stroke(cr);
    cairo_arc(cr, cx, cy, rad * 0.15, 0.0, 2.0 * kPi);
    cairo_fill(cr);
    for (int i = 0; i < teeth; ++i) {
        double a = i * (2.0 * kPi / teeth);
        cairo_set_line_width(cr, rad * 0.16);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
        cairo_move_to(cr, cx + std::cos(a) * rad * 0.74, cy + std::sin(a) * rad * 0.74);
        cairo_line_to(cr, cx + std::cos(a) * rad * 0.98, cy + std::sin(a) * rad * 0.98);
        cairo_stroke(cr);
    }
    cairo_set_line_width(cr, rad * 0.10);
    for (int i = 0; i < 3; ++i) {
        double a = i * (2.0 * kPi / 3.0) - kPi * 0.5;
        cairo_move_to(cr, cx + std::cos(a) * rad * 0.14, cy + std::sin(a) * rad * 0.14);
        cairo_line_to(cr, cx + std::cos(a) * rad * 0.44, cy + std::sin(a) * rad * 0.44);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
}

void drawVectorAppIcon(cairo_t* cr, int idx, float x, float y, float size, DockIconStyle style) {
    const bool monochromeGlass = (style == DockIconStyle::ClearGlass || style == DockIconStyle::TintedGlass);
    const bool darkTile = (style == DockIconStyle::Dark);

    cairo_save(cr);
    cairo_new_path(cr);
    pathRoundedRect(cr, x, y, size, size, size * 0.23f);

    if (monochromeGlass) {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.18);
        cairo_set_line_width(cr, 0.85);
        cairo_stroke(cr);
    } else {
        cairo_pattern_t* pat = cairo_pattern_create_linear(x, y, x, y + size);
        if (darkTile) {
            cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.18, 0.20, 0.25, 0.96);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.09, 0.10, 0.14, 0.96);
        } else {
            switch (idx) {
                case 0: // Finder
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.36, 0.78, 1.00, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.08, 0.44, 0.96, 0.98);
                    break;
                case 1: // Launchpad
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.97, 0.98, 1.00, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.85, 0.88, 0.93, 0.98);
                    break;
                case 2: // Browser
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.32, 0.76, 0.99, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.12, 0.42, 0.92, 0.98);
                    break;
                case 3: // Messages
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.42, 0.92, 0.48, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.12, 0.72, 0.26, 0.98);
                    break;
                case 4: // Mail
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.34, 0.72, 0.99, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.14, 0.46, 0.94, 0.98);
                    break;
                case 5: // Photos
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 1.00, 1.00, 1.00, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.91, 0.93, 0.96, 0.98);
                    break;
                case 6: // Calendar
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.99, 0.99, 1.00, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.90, 0.92, 0.95, 0.98);
                    break;
                case 7: // Notes
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.99, 0.99, 0.98, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.92, 0.93, 0.95, 0.98);
                    break;
                case 8: // Music
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.99, 0.36, 0.46, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.88, 0.10, 0.26, 0.98);
                    break;
                case 9: // Terminal
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.18, 0.20, 0.26, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.07, 0.08, 0.11, 0.98);
                    break;
                case 10: // Settings
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.64, 0.68, 0.74, 0.98);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.38, 0.42, 0.48, 0.98);
                    break;
                default: // Trash
                    cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.76, 0.80, 0.86, 0.88);
                    cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.44, 0.48, 0.55, 0.88);
                    break;
            }
        }
        cairo_set_source(cr, pat);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(pat);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.26);
        cairo_set_line_width(cr, 0.85);
        cairo_stroke(cr);
    }

    float cx = x + size * 0.5f;
    float cy = y + size * 0.5f;
    Rgba white{0.97, 0.98, 1.0, 0.95};
    Rgba glassInk{0.94, 0.96, 1.0, 0.88};

    if (idx == 0) {
        pathRoundedRect(cr, x + size * 0.08f, y + size * 0.08f, size * 0.84f, size * 0.84f, size * 0.16f);
        cairo_clip(cr);
        cairo_set_source_rgba(cr, monochromeGlass ? 0.95 : 0.90, monochromeGlass ? 0.97 : 0.95, 1.0, monochromeGlass ? 0.42 : 0.88);
        cairo_move_to(cr, cx + size * 0.03f, y);
        cairo_line_to(cr, x + size, y);
        cairo_line_to(cr, x + size, y + size);
        cairo_line_to(cr, cx - size * 0.03f, y + size);
        cairo_line_to(cr, cx - size * 0.06f, cy + size * 0.08f);
        cairo_line_to(cr, cx + size * 0.05f, cy + size * 0.08f);
        cairo_close_path(cr);
        cairo_fill(cr);
        cairo_reset_clip(cr);

        Rgba feat = monochromeGlass ? glassInk : Rgba{0.08, 0.24, 0.52, 0.88};
        cairo_set_source_rgba(cr, feat.r, feat.g, feat.b, feat.a);
        cairo_set_line_width(cr, size * 0.055);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_move_to(cr, cx - size * 0.17f, cy - size * 0.16f);
        cairo_line_to(cr, cx - size * 0.17f, cy - size * 0.04f);
        cairo_move_to(cr, cx + size * 0.17f, cy - size * 0.16f);
        cairo_line_to(cr, cx + size * 0.17f, cy - size * 0.04f);
        cairo_stroke(cr);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy + size * 0.02f, size * 0.25f, 0.35, kPi - 0.35);
        cairo_stroke(cr);
    } else if (idx == 1) {
        const double cols[9][3] = {
            {0.96, 0.32, 0.42}, {0.98, 0.62, 0.18}, {0.96, 0.82, 0.20},
            {0.28, 0.80, 0.46}, {0.22, 0.68, 0.98}, {0.42, 0.46, 0.98},
            {0.72, 0.36, 0.96}, {0.96, 0.42, 0.72}, {0.46, 0.56, 0.68},
        };
        float cell = size * 0.16f;
        float gap = size * 0.06f;
        float start = -1.5f * cell - gap;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int k = r * 3 + c;
                pathRoundedRect(cr, cx + start + c * (cell + gap), cy + start + r * (cell + gap), cell, cell, cell * 0.32f);
                if (monochromeGlass) cairo_set_source_rgba(cr, 0.95, 0.97, 1.0, 0.68);
                else cairo_set_source_rgba(cr, cols[k][0], cols[k][1], cols[k][2], 0.96);
                cairo_fill(cr);
            }
        }
    } else if (idx == 2) {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, monochromeGlass ? 0.24 : 0.92);
        cairo_arc(cr, cx, cy, size * 0.34f, 0.0, 2.0 * kPi);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, monochromeGlass ? 0.98 : 0.94, monochromeGlass ? 0.99 : 0.24, monochromeGlass ? 1.0 : 0.28, 0.95);
        cairo_move_to(cr, cx + size * 0.20f, cy - size * 0.20f);
        cairo_line_to(cr, cx + size * 0.05f, cy + size * 0.05f);
        cairo_line_to(cr, cx - size * 0.05f, cy - size * 0.05f);
        cairo_close_path(cr);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, monochromeGlass ? 0.82 : 0.20, monochromeGlass ? 0.86 : 0.54, monochromeGlass ? 0.95 : 0.96, 0.90);
        cairo_move_to(cr, cx - size * 0.20f, cy + size * 0.20f);
        cairo_line_to(cr, cx + size * 0.05f, cy + size * 0.05f);
        cairo_line_to(cr, cx - size * 0.05f, cy - size * 0.05f);
        cairo_close_path(cr);
        cairo_fill(cr);
    } else if (idx == 3) {
        // Speech bubble
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
        cairo_save(cr);
        cairo_translate(cr, cx, cy - size * 0.03f);
        cairo_scale(cr, 1.2, 0.95);
        cairo_arc(cr, 0.0, 0.0, size * 0.26f, 0.0, 2.0 * kPi);
        cairo_fill(cr);
        cairo_restore(cr);
        cairo_move_to(cr, cx - size * 0.08f, cy + size * 0.16f);
        cairo_line_to(cr, cx - size * 0.24f, cy + size * 0.30f);
        cairo_line_to(cr, cx - size * 0.01f, cy + size * 0.22f);
        cairo_close_path(cr);
        cairo_fill(cr);
    } else if (idx == 4) {
        // Mail envelope
        pathRoundedRect(cr, x + size * 0.20f, y + size * 0.29f, size * 0.60f, size * 0.42f, size * 0.07f);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.20, 0.56, 0.96, 0.88);
        cairo_set_line_width(cr, 1.3);
        cairo_move_to(cr, x + size * 0.22f, y + size * 0.33f);
        cairo_line_to(cr, cx, cy + size * 0.04f);
        cairo_line_to(cr, x + size * 0.78f, y + size * 0.33f);
        cairo_stroke(cr);
    } else if (idx == 5) {
        const double petals[8][3] = {
            {0.98, 0.34, 0.24}, {0.98, 0.64, 0.18}, {0.96, 0.84, 0.18}, {0.36, 0.82, 0.36},
            {0.20, 0.74, 0.88}, {0.26, 0.48, 0.96}, {0.64, 0.34, 0.94}, {0.94, 0.32, 0.66},
        };
        for (int p = 0; p < 8; ++p) {
            double a = p * (kPi / 4.0);
            cairo_save(cr);
            cairo_translate(cr, cx + std::cos(a) * size * 0.17, cy + std::sin(a) * size * 0.17);
            cairo_rotate(cr, a);
            cairo_scale(cr, 1.5, 0.88);
            cairo_arc(cr, 0.0, 0.0, size * 0.105, 0.0, 2.0 * kPi);
            if (monochromeGlass) cairo_set_source_rgba(cr, 0.95, 0.97, 1.0, 0.56);
            else cairo_set_source_rgba(cr, petals[p][0], petals[p][1], petals[p][2], 0.84);
            cairo_fill(cr);
            cairo_restore(cr);
        }
    } else if (idx == 6) {
        pathRoundedRect(cr, x + 1.0f, y + 1.0f, size - 2.0f, size * 0.27f, size * 0.20f);
        if (monochromeGlass) cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.36);
        else cairo_set_source_rgba(cr, 0.92, 0.22, 0.24, 0.96);
        cairo_fill(cr);
        Rgba numCol = (darkTile || monochromeGlass) ? white : Rgba{0.10, 0.12, 0.16, 0.92};
        drawText(cr, "26", x, y + size * 0.26f, size, "Sans Bold 13", numCol.r, numCol.g, numCol.b, numCol.a, PANGO_ALIGN_CENTER);
    } else if (idx == 7) {
        pathRoundedRect(cr, x + 1.0f, y + 1.0f, size - 2.0f, size * 0.26f, size * 0.20f);
        if (monochromeGlass) cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.40);
        else cairo_set_source_rgba(cr, 0.98, 0.76, 0.14, 0.98);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, monochromeGlass ? 0.95 : 0.55, monochromeGlass ? 0.97 : 0.58, monochromeGlass ? 1.0 : 0.65, 0.45);
        cairo_set_line_width(cr, 1.0);
        for (int l = 0; l < 3; ++l) {
            float ly = y + size * (0.45f + l * 0.17f);
            cairo_move_to(cr, x + size * 0.16f, ly);
            cairo_line_to(cr, x + size * 0.84f, ly);
        }
        cairo_stroke(cr);
    } else if (idx == 8) {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
        cairo_set_line_width(cr, size * 0.08);
        cairo_arc(cr, cx - size * 0.13f, cy + size * 0.18f, size * 0.095f, 0.0, 2.0 * kPi);
        cairo_arc(cr, cx + size * 0.14f, cy + size * 0.13f, size * 0.095f, 0.0, 2.0 * kPi);
        cairo_fill(cr);
        cairo_move_to(cr, cx - size * 0.05f, cy + size * 0.18f);
        cairo_line_to(cr, cx - size * 0.05f, cy - size * 0.18f);
        cairo_line_to(cr, cx + size * 0.22f, cy - size * 0.24f);
        cairo_line_to(cr, cx + size * 0.22f, cy + size * 0.13f);
        cairo_stroke(cr);
    } else if (idx == 9) {
        drawText(cr, ">_", x + size * 0.14f, y + size * 0.14f, size * 0.76f, "Sans Bold 11", white.r, white.g, white.b, 0.96);
    } else if (idx == 10) {
        drawGearIcon(cr, cx, cy, size * 0.34f, white, 12);
    } else {
        cairo_set_source_rgba(cr, 0.92, 0.95, 1.0, monochromeGlass ? 0.55 : 0.86);
        cairo_set_line_width(cr, 1.2);
        float bw = size * 0.44f;
        float bh = size * 0.52f;
        cairo_move_to(cr, cx - bw * 0.55f, cy - bh * 0.42f);
        cairo_line_to(cr, cx + bw * 0.55f, cy - bh * 0.42f);
        cairo_line_to(cr, cx + bw * 0.42f, cy + bh * 0.50f);
        cairo_line_to(cr, cx - bw * 0.42f, cy + bh * 0.50f);
        cairo_close_path(cr);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.2, 0.25, 0.32, 0.45);
        cairo_stroke(cr);
        cairo_move_to(cr, cx - bw * 0.62f, cy - bh * 0.46f);
        cairo_line_to(cr, cx + bw * 0.62f, cy - bh * 0.46f);
        cairo_stroke(cr);
    }

    cairo_restore(cr);
}

struct SpotlightEntry {
    const char* name;
    const char* category;
    double r, g, b;
};

constexpr SpotlightEntry kSpotlightEntries[] = {
    {"Applications", "Finder Grid Window", 0.20, 0.56, 0.98},
    {"Terminal", "Developer Tool", 0.16, 0.20, 0.28},
    {"Shader Lab", "Liquid Glass Tuner", 0.52, 0.32, 0.94},
    {"Control Center", "System Controls", 0.26, 0.66, 0.96},
    {"Desktop Widgets", "Calendar & World Clocks", 0.96, 0.66, 0.20},
    {"System Alert", "Glass Dialog Demo", 0.24, 0.52, 0.92},
};

const char* kTracks[] = {
    "Not Playing",
    "Alpine Horizon",
    "Quartz Ripple",
};

std::string toLower(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

} // namespace

LiquidGlassUi::LiquidGlassUi() {
    quickCircleState_[0] = true;
    tracker_.init();
    readBatteryInfo();
    applyPreset(GlassPreset::Clear);
}

LiquidGlassUi::~LiquidGlassUi() {
    destroySurface();
}

void LiquidGlassUi::setViewport(int width, int height, int scaleFactor) {
    int w = std::max(width, 640);
    int h = std::max(height, 480);
    int sc = std::clamp(scaleFactor, 1, 4);
    if (w != width_ || h != height_ || sc != scale_ || !layoutInitialized_) {
        width_ = w;
        height_ = h;
        scale_ = sc;
        layoutInitialized_ = true;
        dirty_ = true;
    }
}

void LiquidGlassUi::applyPreset(GlassPreset preset) {
    preset_ = preset;
    switch (preset) {
        case GlassPreset::Clear:
            material_ = GlassMaterial{
                .refraction = 1.10f,
                .dispersion = 1.15f,
                .frost = 0.26f,
                .specular = 0.95f,
                .tintR = 0.92f,
                .tintG = 0.96f,
                .tintB = 1.00f,
                .tintAlpha = 0.08f,
                .shadowAlpha = 0.14f,
                .blurScale = 1.35f,
            };
            darkAppearance_ = false;
            break;
        case GlassPreset::Frosted:
            material_ = GlassMaterial{
                .refraction = 0.90f,
                .dispersion = 0.85f,
                .frost = 0.65f,
                .specular = 0.90f,
                .tintR = 0.95f,
                .tintG = 0.97f,
                .tintB = 1.00f,
                .tintAlpha = 0.20f,
                .shadowAlpha = 0.16f,
                .blurScale = 1.75f,
            };
            darkAppearance_ = true;
            break;
        case GlassPreset::Smoked:
            material_ = GlassMaterial{
                .refraction = 1.05f,
                .dispersion = 1.10f,
                .frost = 0.42f,
                .specular = 0.92f,
                .tintR = 0.09f,
                .tintG = 0.12f,
                .tintB = 0.18f,
                .tintAlpha = 0.30f,
                .shadowAlpha = 0.22f,
                .blurScale = 1.50f,
            };
            darkAppearance_ = false;
            break;
        case GlassPreset::Aqua:
            material_ = GlassMaterial{
                .refraction = 1.25f,
                .dispersion = 1.35f,
                .frost = 0.30f,
                .specular = 1.08f,
                .tintR = 0.20f,
                .tintG = 0.56f,
                .tintB = 0.96f,
                .tintAlpha = 0.14f,
                .shadowAlpha = 0.15f,
                .blurScale = 1.40f,
            };
            darkAppearance_ = false;
            break;
    }
    dirty_ = true;
}

void LiquidGlassUi::setBackdropModeLabel(int modeIndex, bool hasCapture) {
    if (backdropMode_ != modeIndex || hasDesktopCapture_ != hasCapture) {
        backdropMode_ = modeIndex;
        hasDesktopCapture_ = hasCapture;
        dirty_ = true;
    }
}

LiquidGlassUi::Rect LiquidGlassUi::menuBarRect() const {
    return {0.0f, 0.0f, static_cast<float>(width_), 26.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::appleLogoRect() const {
    return {8.0f, 0.0f, 24.0f, 26.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::clockRect() const {
    Rect mb = menuBarRect();
    return {mb.w - 146.0f, 0.0f, 136.0f, 26.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::ccGlyphRect() const {
    Rect mb = menuBarRect();
    return {mb.w - 180.0f, 0.0f, 26.0f, 26.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::spotGlyphRect() const {
    Rect mb = menuBarRect();
    return {mb.w - 208.0f, 0.0f, 24.0f, 26.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::batteryStatusRect() const {
    Rect mb = menuBarRect();
    return {mb.w - 246.0f, 0.0f, 32.0f, 26.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::wifiStatusRect() const {
    Rect mb = menuBarRect();
    return {mb.w - 276.0f, 0.0f, 24.0f, 26.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::micPillRect() const {
    Rect mb = menuBarRect();
    return {mb.w - 316.0f, 3.0f, 32.0f, 20.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::appleMenuRect() const {
    return {8.0f, 28.0f, 238.0f, 344.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::aboutDialogRect() const {
    float w = 400.0f;
    float h = 330.0f;
    float x = (static_cast<float>(width_) - w) * 0.5f + aboutDx_;
    float y = (static_cast<float>(height_) - h) * 0.42f + aboutDy_;
    return {x, y, w, h};
}

LiquidGlassUi::Rect LiquidGlassUi::dockMenuRect() const {
    int count = static_cast<int>(tracker_.items().size());
    if (dockMenuTargetIdx_ < 0 || dockMenuTargetIdx_ >= count) {
        return Rect{};
    }
    const auto& item = tracker_.items()[dockMenuTargetIdx_];
    float menuW = 186.0f;
    float menuH = item.isRunning ? 124.0f : 96.0f;
    Rect ir = dockIconRect(dockMenuTargetIdx_);
    float menuX = std::clamp(ir.x + ir.w * 0.5f - menuW * 0.5f, 10.0f, width_ - menuW - 10.0f);
    float menuY = dockRect().y - menuH - 8.0f;
    return Rect{menuX, menuY, menuW, menuH};
}

void LiquidGlassUi::readBatteryInfo() {
    std::ifstream capFile("/sys/class/power_supply/BAT0/capacity");
    if (capFile) {
        int cap = 100;
        if (capFile >> cap) batteryPercent_ = std::clamp(cap, 0, 100);
    } else {
        batteryPercent_ = 100;
    }

    std::ifstream statFile("/sys/class/power_supply/BAT0/status");
    if (statFile) {
        std::string st;
        if (statFile >> st) batteryCharging_ = (st == "Charging");
    }
}

int LiquidGlassUi::dockItemCount() const {
    int count = static_cast<int>(tracker_.items().size());
    return std::max(1, count);
}

LiquidGlassUi::Rect LiquidGlassUi::spotlightRect() const {
    float w = std::min(460.0f, static_cast<float>(width_) - 120.0f);
    float x = (static_cast<float>(width_) - w) * 0.5f + spotDx_;
    float y = 74.0f + spotDy_;
    return {x, y, w, 42.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::spotlightResultsRect() const {
    Rect s = spotlightRect();
    return {s.x, s.y + s.h + 8.0f, s.w, 218.0f};
}

// Slim, jewel-like Control Center matching liquid-glass-macos.jpg (248px wide)
LiquidGlassUi::Rect LiquidGlassUi::ccOrigin() const {
    return {static_cast<float>(width_) - 266.0f + ccDx_, 38.0f + ccDy_, 248.0f, 444.0f};
}
LiquidGlassUi::Rect LiquidGlassUi::ccWifiRect() const { Rect o = ccOrigin(); return {o.x, o.y, 120.0f, 44.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccBtCircleRect() const { Rect o = ccOrigin(); return {o.x, o.y + 52.0f, 56.0f, 44.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccAirCircleRect() const { Rect o = ccOrigin(); return {o.x + 64.0f, o.y + 52.0f, 56.0f, 44.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccMediaRect() const { Rect o = ccOrigin(); return {o.x + 128.0f, o.y, 120.0f, 96.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccFocusPillRect() const { Rect o = ccOrigin(); return {o.x, o.y + 104.0f, 120.0f, 44.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccStageCircleRect() const { Rect o = ccOrigin(); return {o.x + 128.0f, o.y + 104.0f, 56.0f, 44.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccMirrorCircleRect() const { Rect o = ccOrigin(); return {o.x + 192.0f, o.y + 104.0f, 56.0f, 44.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccSoundRect() const { Rect o = ccOrigin(); return {o.x, o.y + 156.0f, 248.0f, 50.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccDisplayRect() const { Rect o = ccOrigin(); return {o.x, o.y + 214.0f, 248.0f, 50.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccQuickCircleRect(int index) const {
    Rect o = ccOrigin();
    int col = index % 4;
    int row = index / 4;
    return {o.x + col * 64.0f, o.y + 272.0f + row * 52.0f, 56.0f, 44.0f};
}
LiquidGlassUi::Rect LiquidGlassUi::ccEditBtnRect() const { Rect o = ccOrigin(); return {o.x + 76.0f, o.y + 380.0f, 96.0f, 24.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::ccBoundsRect() const { Rect o = ccOrigin(); return {o.x, o.y, 248.0f, 408.0f}; }

// Slim Top-Left Widgets matching liquid-glass-macos.jpg
LiquidGlassUi::Rect LiquidGlassUi::widOrigin() const {
    return {18.0f + widDx_, 38.0f + widDy_, 196.0f, 190.0f};
}
LiquidGlassUi::Rect LiquidGlassUi::widCalendarRect() const { Rect o = widOrigin(); return {o.x, o.y, 94.0f, 94.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::widPhotoRect() const { Rect o = widOrigin(); return {o.x + 102.0f, o.y, 94.0f, 94.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::widWorldRect() const { Rect o = widOrigin(); return {o.x, o.y + 104.0f, 196.0f, 80.0f}; }
LiquidGlassUi::Rect LiquidGlassUi::widBoundsRect() const { Rect o = widOrigin(); return {o.x, o.y, 196.0f, 184.0f}; }

LiquidGlassUi::Rect LiquidGlassUi::finderRect() const {
    float w = std::min(620.0f, static_cast<float>(width_) - 120.0f);
    float h = 390.0f;
    float x = (static_cast<float>(width_) - w) * 0.44f + findDx_;
    float y = 140.0f + findDy_;
    return {x, y, w, h};
}

LiquidGlassUi::Rect LiquidGlassUi::alertRect() const {
    float w = 264.0f;
    float h = 216.0f;
    float x = (static_cast<float>(width_) - w) * 0.5f + alertDx_;
    float y = (static_cast<float>(height_) - h) * 0.52f + alertDy_;
    return {x, y, w, h};
}

LiquidGlassUi::Rect LiquidGlassUi::tunerRect() const {
    float w = 286.0f;
    float h = 310.0f;
    float x = 18.0f + tunerDx_;
    float y = static_cast<float>(height_) - h - 86.0f + tunerDy_;
    return {x, y, w, h};
}

LiquidGlassUi::Rect LiquidGlassUi::sliderRectInTuner(int index) const {
    Rect t = tunerRect();
    return {t.x + 16.0f, t.y + 50.0f + index * 36.0f, t.w - 32.0f, 24.0f};
}

LiquidGlassUi::Rect LiquidGlassUi::dockRect() const {
    int count = dockItemCount();
    float baseIcon = 38.0f;
    float gap = 9.0f;
    float padX = 12.0f;
    float totalW = padX * 2.0f + count * baseIcon + (count - 1) * gap + 12.0f;
    float h = 54.0f;
    float x = (static_cast<float>(width_) - totalW) * 0.5f;
    float y = static_cast<float>(height_) - h - 10.0f;
    return {x, y, totalW, h};
}

LiquidGlassUi::Rect LiquidGlassUi::dockIconRect(int index) const {
    Rect dk = dockRect();
    int count = dockItemCount();
    float scale = (pressedDockIdx_ == index) ? 0.90f : 1.0f;
    float size = 38.0f * scale;
    float cx = dk.x + 12.0f + 19.0f + index * 47.0f + (index == count - 1 ? 12.0f : 0.0f);
    float bounceLift = 0.0f;
    if (bouncingDockIdx_ == index && dockBounceAge_ < 0.55f) {
        float t = dockBounceAge_ / 0.55f;
        bounceLift = std::abs(std::sin(t * 2.0f * static_cast<float>(kPi))) * std::exp(-t * 3.0f) * 14.0f;
    }
    float cy = dk.y + dk.h * 0.5f - 1.5f - bounceLift;
    return {cx - size * 0.5f, cy - size * 0.5f, size, size};
}

bool LiquidGlassUi::tick(float dtSec, float timeSec) {
    bool changed = false;

    // Periodically poll app tracker for open windows and focus changes
    appTrackerPollTimer_ += dtSec;
    if (appTrackerPollTimer_ >= 0.40f) {
        appTrackerPollTimer_ = 0.0f;
        if (tracker_.refresh()) {
            changed = true;
            dirty_ = true;
        }
        readBatteryInfo();
    }

    std::time_t now = std::time(nullptr);
    std::tm tmNow{};
    localtime_r(&now, &tmNow);
    if (tmNow.tm_sec != lastClockSecond_) {
        lastClockSecond_ = tmNow.tm_sec;
        dirty_ = true;
        changed = true;
    }

    if (clickActive_) {
        clickAgeSec_ += dtSec;
        if (clickAgeSec_ >= 0.35f) {
            clickActive_ = false;
        }
        changed = true;
    }

    if (bouncingDockIdx_ >= 0) {
        dockBounceAge_ += dtSec;
        if (dockBounceAge_ >= 0.55f) {
            bouncingDockIdx_ = -1;
            dockBounceAge_ = 0.0f;
        }
        dirty_ = true;
        changed = true;
    }

    return changed;
}

void LiquidGlassUi::updateSliderFromPointer(DragTarget target, float px) {
    auto norm = [px](const Rect& r, float padLeft, float padRight) {
        return std::clamp((px - (r.x + padLeft)) / std::max(r.w - padLeft - padRight, 1.0f), 0.0f, 1.0f);
    };

    switch (target) {
        case DragTarget::VolumeSlider:
            volume_ = norm(ccSoundRect(), 26.0f, 52.0f);
            break;
        case DragTarget::BrightnessSlider:
            brightness_ = norm(ccDisplayRect(), 26.0f, 26.0f);
            break;
        case DragTarget::TunerRefraction:
            material_.refraction = norm(sliderRectInTuner(0), 6.0f, 6.0f) * 2.0f;
            break;
        case DragTarget::TunerDispersion:
            material_.dispersion = norm(sliderRectInTuner(1), 6.0f, 6.0f) * 2.5f;
            break;
        case DragTarget::TunerFrost:
            material_.frost = norm(sliderRectInTuner(2), 6.0f, 6.0f);
            break;
        case DragTarget::TunerSpecular:
            material_.specular = norm(sliderRectInTuner(3), 6.0f, 6.0f) * 2.0f;
            break;
        case DragTarget::TunerTint:
            material_.tintAlpha = norm(sliderRectInTuner(4), 6.0f, 6.0f) * 0.45f;
            break;
        default:
            return;
    }
    dirty_ = true;
}

void LiquidGlassUi::onPointerMove(float x, float y) {
    pointerX_ = x;
    pointerY_ = y;
    pointerInside_ = true;

    if (showAppleMenu_) {
        Rect ap = appleMenuRect();
        int newHover = -1;
        if (ap.contains(x, y)) {
            float curY = ap.y + 6.0f;
            for (int i = 0; i < 10; ++i) {
                if (y >= curY && y < curY + 25.0f) {
                    newHover = i;
                    break;
                }
                curY += 25.0f;
                if (i == 0 || i == 2 || i == 3 || i == 4 || i == 7) curY += 7.0f;
            }
        }
        if (newHover != hoveredAppleMenuItem_) {
            hoveredAppleMenuItem_ = newHover;
            dirty_ = true;
        }
    }

    if (showDockMenu_) {
        Rect dm = dockMenuRect();
        int newHover = -1;
        if (dm.contains(x, y)) {
            if (y >= dm.y + 40.0f && y < dm.y + 64.0f) {
                newHover = 0;
            } else if (y >= dm.y + 72.0f && y < dm.y + 96.0f) {
                newHover = 1;
            } else if (y >= dm.y + 96.0f && y < dm.y + 120.0f) {
                newHover = 2;
            }
        }
        if (newHover != hoveredDockMenuItem_) {
            hoveredDockMenuItem_ = newHover;
            dirty_ = true;
        }
    }

    if (dragTarget_ == DragTarget::None) return;

    float dx = x - dragStartX_;
    float dy = y - dragStartY_;
    switch (dragTarget_) {
        case DragTarget::Spotlight: spotDx_ = dragBaseDx_ + dx; spotDy_ = dragBaseDy_ + dy; dirty_ = true; break;
        case DragTarget::ControlCenter: ccDx_ = dragBaseDx_ + dx; ccDy_ = dragBaseDy_ + dy; dirty_ = true; break;
        case DragTarget::Widgets: widDx_ = dragBaseDx_ + dx; widDy_ = dragBaseDy_ + dy; dirty_ = true; break;
        case DragTarget::FinderWindow: findDx_ = dragBaseDx_ + dx; findDy_ = dragBaseDy_ + dy; dirty_ = true; break;
        case DragTarget::Tuner: tunerDx_ = dragBaseDx_ + dx; tunerDy_ = dragBaseDy_ + dy; dirty_ = true; break;
        case DragTarget::AlertDialog: alertDx_ = dragBaseDx_ + dx; alertDy_ = dragBaseDy_ + dy; dirty_ = true; break;
        case DragTarget::AboutDialog: aboutDx_ = dragBaseDx_ + dx; aboutDy_ = dragBaseDy_ + dy; dirty_ = true; break;
        default: updateSliderFromPointer(dragTarget_, x); break;
    }
}

void LiquidGlassUi::onPointerLeave() {
    pointerInside_ = false;
}

void LiquidGlassUi::onPointerDown(float x, float y, int button) {
    pointerX_ = x;
    pointerY_ = y;
    pointerInside_ = true;
    clickX_ = x;
    clickY_ = y;
    clickAgeSec_ = 0.0f;
    clickActive_ = true;

    // Right Click: button == 3
    if (button == 3) {
        if (dockRect().contains(x, y)) {
            int count = dockItemCount();
            for (int i = 0; i < count; ++i) {
                if (dockIconRect(i).contains(x, y)) {
                    dockMenuTargetIdx_ = i;
                    showDockMenu_ = true;
                    showAppleMenu_ = false;
                    dirty_ = true;
                    return;
                }
            }
        }
        return;
    }

    // Left Click: button == 1
    if (showDockMenu_) {
        if (handleDockMenuClick(x, y)) {
            showDockMenu_ = false;
            dirty_ = true;
            return;
        }
        showDockMenu_ = false;
        dirty_ = true;
    }

    if (showAppleMenu_) {
        if (handleAppleMenuClick(x, y)) {
            showAppleMenu_ = false;
            dirty_ = true;
            return;
        }
        showAppleMenu_ = false;
        dirty_ = true;
    }

    if (showAboutThisMac_) {
        if (handleAboutClick(x, y)) {
            showAboutThisMac_ = false;
            dirty_ = true;
            return;
        }
        Rect ab = aboutDialogRect();
        if (ab.contains(x, y)) {
            dragTarget_ = DragTarget::AboutDialog;
            dragStartX_ = x; dragStartY_ = y;
            dragBaseDx_ = aboutDx_; dragBaseDy_ = aboutDy_;
            return;
        } else {
            showAboutThisMac_ = false;
            dirty_ = true;
        }
    }

    Rect mb = menuBarRect();
    if (mb.contains(x, y)) {
        if (appleLogoRect().contains(x, y)) {
            showAppleMenu_ = !showAppleMenu_;
            showDockMenu_ = false;
            dirty_ = true;
            return;
        }
        if (clockRect().contains(x, y)) {
            showWidgets_ = !showWidgets_;
            dirty_ = true;
            return;
        }
        if (ccGlyphRect().contains(x, y)) {
            showControlCenter_ = !showControlCenter_;
            dirty_ = true;
            return;
        }
        if (spotGlyphRect().contains(x, y)) {
            showSpotlight_ = !showSpotlight_;
            spotlightFocused_ = showSpotlight_;
            dirty_ = true;
            return;
        }
        if (micPillRect().contains(x, y)) {
            micActive_ = !micActive_;
            dirty_ = true;
            return;
        }
        float rx = mb.w - 14.0f;
        if (Rect{rx - 400.0f, 3.0f, 82.0f, 20.0f}.contains(x, y)) {
            pendingActions_.requestToggleBackdropMode = true;
            return;
        }
        return;
    }

    if (showAlert_ && alertRect().contains(x, y)) {
        Rect al = alertRect();
        if (Rect{al.x + 18.0f, al.y + al.h - 82.0f, al.w - 36.0f, 30.0f}.contains(x, y) ||
            Rect{al.x + 18.0f, al.y + al.h - 44.0f, al.w - 36.0f, 30.0f}.contains(x, y)) {
            showAlert_ = false;
            dirty_ = true;
            return;
        }
        dragTarget_ = DragTarget::AlertDialog;
        dragStartX_ = x; dragStartY_ = y;
        dragBaseDx_ = alertDx_; dragBaseDy_ = alertDy_;
        return;
    }

    if (showControlCenter_) {
        if (ccWifiRect().contains(x, y)) { wifiOn_ = !wifiOn_; dirty_ = true; return; }
        if (ccBtCircleRect().contains(x, y)) { btOn_ = !btOn_; dirty_ = true; return; }
        if (ccAirCircleRect().contains(x, y)) { airdropOn_ = !airdropOn_; dirty_ = true; return; }
        if (ccFocusPillRect().contains(x, y)) { focusOn_ = !focusOn_; dirty_ = true; return; }
        if (ccStageCircleRect().contains(x, y)) { showFinder_ = !showFinder_; dirty_ = true; return; }
        if (ccMirrorCircleRect().contains(x, y)) { dockStyle_ = static_cast<DockIconStyle>((static_cast<int>(dockStyle_) + 1) % 4); dirty_ = true; return; }
        if (ccEditBtnRect().contains(x, y)) { showTuner_ = !showTuner_; dirty_ = true; return; }

        for (int i = 0; i < 8; ++i) {
            if (ccQuickCircleRect(i).contains(x, y)) {
                quickCircleState_[i] = !quickCircleState_[i];
                if (i == 0) {
                    darkAppearance_ = !darkAppearance_;
                    applyPreset(darkAppearance_ ? GlassPreset::Frosted : GlassPreset::Clear);
                } else if (i == 3) {
                    showAlert_ = !showAlert_;
                } else if (i == 7) {
                    showTuner_ = !showTuner_;
                }
                dirty_ = true;
                return;
            }
        }

        Rect mp = ccMediaRect();
        if (mp.contains(x, y)) {
            if (Rect{mp.x + 8.0f, mp.y + 66.0f, 32.0f, 26.0f}.contains(x, y)) { trackIndex_ = (trackIndex_ + 2) % 3; dirty_ = true; return; }
            if (Rect{mp.x + 44.0f, mp.y + 66.0f, 32.0f, 26.0f}.contains(x, y)) { musicPlaying_ = !musicPlaying_; if (musicPlaying_ && trackIndex_ == 0) trackIndex_ = 1; dirty_ = true; return; }
            if (Rect{mp.x + 80.0f, mp.y + 66.0f, 32.0f, 26.0f}.contains(x, y)) { trackIndex_ = (trackIndex_ + 1) % 3; dirty_ = true; return; }
        }

        if (ccSoundRect().contains(x, y)) {
            dragTarget_ = DragTarget::VolumeSlider;
            updateSliderFromPointer(dragTarget_, x);
            return;
        }
        if (ccDisplayRect().contains(x, y)) {
            dragTarget_ = DragTarget::BrightnessSlider;
            updateSliderFromPointer(dragTarget_, x);
            return;
        }
        if (ccBoundsRect().contains(x, y)) {
            dragTarget_ = DragTarget::ControlCenter;
            dragStartX_ = x; dragStartY_ = y;
            dragBaseDx_ = ccDx_; dragBaseDy_ = ccDy_;
            return;
        }
    }

    if (showSpotlight_ && spotlightRect().contains(x, y)) {
        spotlightFocused_ = true;
        dragTarget_ = DragTarget::Spotlight;
        dragStartX_ = x; dragStartY_ = y;
        dragBaseDx_ = spotDx_; dragBaseDy_ = spotDy_;
        dirty_ = true;
        return;
    } else if (spotlightFocused_) {
        spotlightFocused_ = false;
        dirty_ = true;
    }

    if (showTuner_ && tunerRect().contains(x, y)) {
        Rect tn = tunerRect();
        const DragTarget targets[] = {
            DragTarget::TunerRefraction,
            DragTarget::TunerDispersion,
            DragTarget::TunerFrost,
            DragTarget::TunerSpecular,
            DragTarget::TunerTint,
        };
        for (int i = 0; i < 5; ++i) {
            if (sliderRectInTuner(i).contains(x, y)) {
                dragTarget_ = targets[i];
                updateSliderFromPointer(dragTarget_, x);
                return;
            }
        }
        if (Rect{tn.x + 16.0f, tn.y + tn.h - 68.0f, 122.0f, 22.0f}.contains(x, y)) { applyPreset(static_cast<GlassPreset>((static_cast<int>(preset_) + 1) % 4)); return; }
        if (Rect{tn.x + 148.0f, tn.y + tn.h - 68.0f, 122.0f, 22.0f}.contains(x, y)) { dockStyle_ = static_cast<DockIconStyle>((static_cast<int>(dockStyle_) + 1) % 4); dirty_ = true; return; }
        if (Rect{tn.x + 16.0f, tn.y + tn.h - 36.0f, 122.0f, 22.0f}.contains(x, y)) { pendingActions_.requestRecapture = true; return; }
        if (Rect{tn.x + 148.0f, tn.y + tn.h - 36.0f, 122.0f, 22.0f}.contains(x, y)) { pendingActions_.requestToggleBackdropMode = true; return; }

        dragTarget_ = DragTarget::Tuner;
        dragStartX_ = x; dragStartY_ = y;
        dragBaseDx_ = tunerDx_; dragBaseDy_ = tunerDy_;
        return;
    }

    if (showFinder_ && finderRect().contains(x, y)) {
        Rect f = finderRect();
        if (Rect{f.x + 14.0f, f.y + 14.0f, 16.0f, 16.0f}.contains(x, y)) { showFinder_ = false; dirty_ = true; return; }
        dragTarget_ = DragTarget::FinderWindow;
        dragStartX_ = x; dragStartY_ = y;
        dragBaseDx_ = findDx_; dragBaseDy_ = findDy_;
        return;
    }

    if (showWidgets_ && widBoundsRect().contains(x, y)) {
        dragTarget_ = DragTarget::Widgets;
        dragStartX_ = x; dragStartY_ = y;
        dragBaseDx_ = widDx_; dragBaseDy_ = widDy_;
        return;
    }

    if (dockRect().contains(x, y)) {
        int count = dockItemCount();
        for (int i = 0; i < count; ++i) {
            if (dockIconRect(i).contains(x, y)) {
                pressedDockIdx_ = i;
                bouncingDockIdx_ = i;
                dockBounceAge_ = 0.0f;
                showDockMenu_ = false;

                const auto& item = tracker_.items()[i];
                if (item.id == "finder") {
                    showFinder_ = !showFinder_;
                } else if (item.id == "widgets") {
                    showWidgets_ = !showWidgets_;
                } else if (item.id == "tuner") {
                    showTuner_ = !showTuner_;
                } else if (item.id == "trash") {
                    showAlert_ = !showAlert_;
                } else {
                    tracker_.activateItem(i);
                }
                dirty_ = true;
                break;
            }
        }
    }
}

void LiquidGlassUi::onPointerUp(float x, float y, int button) {
    (void)button;
    dragTarget_ = DragTarget::None;
    if (pressedDockIdx_ >= 0) {
        pressedDockIdx_ = -1;
        dirty_ = true;
    }
}

bool LiquidGlassUi::onKeyPressed(uint32_t keyval, uint32_t unicodeChar, bool ctrl) {
    if (keyval == 0xff1b) {
        if (spotlightFocused_ && !spotlightQuery_.empty()) {
            spotlightQuery_.clear();
            dirty_ = true;
            return true;
        }
        pendingActions_.requestExit = true;
        return true;
    }

    if (spotlightFocused_) {
        if (keyval == 0xff08) {
            if (!spotlightQuery_.empty()) {
                spotlightQuery_.pop_back();
                dirty_ = true;
            }
            return true;
        }
        if (keyval == 0xff0d) {
            spotlightFocused_ = false;
            dirty_ = true;
            return true;
        }
        if (!ctrl && unicodeChar >= 32 && unicodeChar < 127 && spotlightQuery_.size() < 40) {
            spotlightQuery_.push_back(static_cast<char>(unicodeChar));
            dirty_ = true;
            return true;
        }
    }

    if (unicodeChar == '1') { applyPreset(GlassPreset::Clear); return true; }
    if (unicodeChar == '2') { applyPreset(GlassPreset::Frosted); return true; }
    if (unicodeChar == '3') { applyPreset(GlassPreset::Smoked); return true; }
    if (unicodeChar == '4') { applyPreset(GlassPreset::Aqua); return true; }
    if (unicodeChar == 'i' || unicodeChar == 'I') { dockStyle_ = static_cast<DockIconStyle>((static_cast<int>(dockStyle_) + 1) % 4); dirty_ = true; return true; }
    if (unicodeChar == 'r' || unicodeChar == 'R') { pendingActions_.requestRecapture = true; return true; }
    if (unicodeChar == 'b' || unicodeChar == 'B') { pendingActions_.requestToggleBackdropMode = true; return true; }
    if (unicodeChar == 't' || unicodeChar == 'T') { showTuner_ = !showTuner_; dirty_ = true; return true; }
    if (unicodeChar == 'c' || unicodeChar == 'C') { showControlCenter_ = !showControlCenter_; dirty_ = true; return true; }
    if (unicodeChar == 'w' || unicodeChar == 'W') { showWidgets_ = !showWidgets_; dirty_ = true; return true; }
    if (unicodeChar == 'f' || unicodeChar == 'F') { showFinder_ = !showFinder_; dirty_ = true; return true; }
    if (unicodeChar == 'a' || unicodeChar == 'A') { showAlert_ = !showAlert_; dirty_ = true; return true; }
    if (unicodeChar == 's' || unicodeChar == 'S') { showSpotlight_ = !showSpotlight_; spotlightFocused_ = showSpotlight_; dirty_ = true; return true; }
    if (unicodeChar == 'q' || unicodeChar == 'Q') { pendingActions_.requestExit = true; return true; }
    return false;
}

UiActions LiquidGlassUi::consumeActions() {
    UiActions out = pendingActions_;
    pendingActions_ = {};
    return out;
}

std::vector<GlassPanelSpec> LiquidGlassUi::collectGlassPanels() const {
    std::vector<GlassPanelSpec> panels;

    // 1. Ultra-clean Menu Bar
    Rect mb = menuBarRect();
    GlassMaterial barMat = material_;
    barMat.frost = 0.25f;
    barMat.tintR = 0.20f;
    barMat.tintG = 0.28f;
    barMat.tintB = 0.44f;
    barMat.tintAlpha = 0.04f;
    barMat.shadowAlpha = 0.0f;
    barMat.refraction = 0.15f;
    barMat.specular = 0.10f;
    panels.push_back({mb.x, mb.y, mb.w, mb.h, 0.0f, false, true, barMat});

    // 2. Slim Top-Left Widgets
    if (showWidgets_) {
        for (const Rect& r : {widCalendarRect(), widPhotoRect(), widWorldRect()}) {
            panels.push_back({r.x, r.y, r.w, r.h, 20.0f, false, false, {}});
        }
    }

    // 3. Light Quartz Frosted Applications/Finder Window (matching liquid-glass-macos.jpg)
    if (showFinder_) {
        Rect f = finderRect();
        GlassMaterial winBody = material_;
        winBody.frost = 0.85f;
        winBody.tintR = 0.96f;
        winBody.tintG = 0.97f;
        winBody.tintB = 0.99f;
        winBody.tintAlpha = 0.78f;
        winBody.shadowAlpha = 0.36f;
        winBody.refraction = 0.35f;
        panels.push_back({f.x, f.y, f.w, f.h, 20.0f, false, true, winBody});
    }

    // 4. Slim Spotlight Pill
    if (showSpotlight_) {
        Rect sp = spotlightRect();
        panels.push_back({sp.x, sp.y, sp.w, sp.h, 21.0f, true, false, {}});
        if (spotlightFocused_ || !spotlightQuery_.empty()) {
            Rect sr = spotlightResultsRect();
            panels.push_back({sr.x, sr.y, sr.w, sr.h, 18.0f, false, false, {}});
        }
    }

    // 5. Slim Control Center Pills & Circular Droplet Buttons
    if (showControlCenter_) {
        const Rect pills[] = {
            ccWifiRect(), ccBtCircleRect(), ccAirCircleRect(), ccMediaRect(),
            ccFocusPillRect(), ccStageCircleRect(), ccMirrorCircleRect(),
            ccSoundRect(), ccDisplayRect(), ccEditBtnRect(),
        };
        for (const Rect& r : pills) {
            panels.push_back({r.x, r.y, r.w, r.h, std::min(22.0f, r.h * 0.5f), true, false, {}});
        }
        for (int i = 0; i < 8; ++i) {
            Rect qr = ccQuickCircleRect(i);
            panels.push_back({qr.x, qr.y, qr.w, qr.h, qr.h * 0.5f, true, false, {}});
        }
    }

    if (showTuner_) {
        Rect tn = tunerRect();
        panels.push_back({tn.x, tn.y, tn.w, tn.h, 20.0f, false, false, {}});
    }

    if (showAlert_) {
        Rect al = alertRect();
        GlassMaterial alMat = material_;
        alMat.frost = 0.82f;
        alMat.tintR = 0.16f;
        alMat.tintG = 0.20f;
        alMat.tintB = 0.28f;
        alMat.tintAlpha = 0.56f;
        alMat.shadowAlpha = 0.42f;
        panels.push_back({al.x, al.y, al.w, al.h, 24.0f, false, true, alMat});
    }

    // 6. Slim Bottom Dock
    Rect dk = dockRect();
    panels.push_back({dk.x, dk.y, dk.w, dk.h, 19.0f, true, false, {}});

    // 7. Frosted Apple Menu Dropdown (matching Image 1)
    if (showAppleMenu_) {
        Rect ap = appleMenuRect();
        GlassMaterial menuMat = material_;
        menuMat.frost = 0.88f;
        menuMat.tintR = 0.95f;
        menuMat.tintG = 0.96f;
        menuMat.tintB = 0.98f;
        menuMat.tintAlpha = 0.82f;
        menuMat.shadowAlpha = 0.45f;
        menuMat.refraction = 0.30f;
        panels.push_back({ap.x, ap.y, ap.w, ap.h, 12.0f, false, true, menuMat});
    }

    // 8. Frosted Dock Context Menu
    if (showDockMenu_) {
        Rect dm = dockMenuRect();
        GlassMaterial menuMat = material_;
        menuMat.frost = 0.88f;
        menuMat.tintR = 0.95f;
        menuMat.tintG = 0.96f;
        menuMat.tintB = 0.98f;
        menuMat.tintAlpha = 0.82f;
        menuMat.shadowAlpha = 0.40f;
        menuMat.refraction = 0.30f;
        panels.push_back({dm.x, dm.y, dm.w, dm.h, 11.0f, false, true, menuMat});
    }

    // 9. About This Mac Modal Window
    if (showAboutThisMac_) {
        Rect ab = aboutDialogRect();
        GlassMaterial winBody = material_;
        winBody.frost = 0.88f;
        winBody.tintR = 0.95f;
        winBody.tintG = 0.96f;
        winBody.tintB = 0.98f;
        winBody.tintAlpha = 0.85f;
        winBody.shadowAlpha = 0.50f;
        winBody.refraction = 0.35f;
        panels.push_back({ab.x, ab.y, ab.w, ab.h, 18.0f, false, true, winBody});
    }

    if (dockStyle_ == DockIconStyle::ClearGlass || dockStyle_ == DockIconStyle::TintedGlass) {
        GlassMaterial iconMat = material_;
        iconMat.refraction = 1.25f;
        iconMat.dispersion = 1.25f;
        iconMat.frost = 0.20f;
        iconMat.specular = 1.05f;
        iconMat.shadowAlpha = 0.14f;
        if (dockStyle_ == DockIconStyle::TintedGlass) {
            iconMat.tintR = 0.18f;
            iconMat.tintG = 0.44f;
            iconMat.tintB = 0.90f;
            iconMat.tintAlpha = 0.20f;
        }
        int count = dockItemCount();
        for (int i = 0; i < count; ++i) {
            Rect ir = dockIconRect(i);
            panels.push_back({ir.x, ir.y, ir.w, ir.h, ir.w * 0.23f, true, true, iconMat});
        }
    }

    return panels;
}

void LiquidGlassUi::destroySurface() {
    if (surface_) {
        cairo_surface_destroy(surface_);
        surface_ = nullptr;
    }
    surfW_ = 0;
    surfH_ = 0;
}

void LiquidGlassUi::ensureSurface() {
    int targetW = width_ * scale_;
    int targetH = height_ * scale_;
    if (surface_ && surfW_ == targetW && surfH_ == targetH) return;
    destroySurface();
    surface_ = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, targetW, targetH);
    surfW_ = targetW;
    surfH_ = targetH;
    dirty_ = true;
}

bool LiquidGlassUi::renderUiIfDirty(int& outWidth, int& outHeight, const uint8_t*& outBgra) {
    ensureSurface();
    if (!dirty_) return false;
    redrawCairo();
    cairo_surface_flush(surface_);
    outWidth = surfW_;
    outHeight = surfH_;
    outBgra = cairo_image_surface_get_data(surface_);
    dirty_ = false;
    return true;
}

void LiquidGlassUi::redrawCairo() {
    cairo_t* cr = cairo_create(surface_);
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.0);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_scale(cr, static_cast<double>(scale_), static_cast<double>(scale_));

    drawMenuBar(cr);
    if (showWidgets_) drawWidgets(cr);
    if (showFinder_) drawFinderWindow(cr);
    if (showSpotlight_) drawSpotlight(cr);
    if (showControlCenter_) drawControlCenter(cr);
    if (showTuner_) drawTuner(cr);
    if (showAlert_) drawAlertDialog(cr);
    drawDock(cr);
    if (showAppleMenu_) drawAppleMenu(cr);
    if (showDockMenu_) drawDockMenu(cr);
    if (showAboutThisMac_) drawAboutThisMac(cr);

    cairo_destroy(cr);
}

void LiquidGlassUi::drawMenuBar(cairo_t* cr) const {
    Rect mb = menuBarRect();
    Rgba ink{0.98, 0.99, 1.0, 0.94};
    Rgba sub{0.90, 0.93, 0.98, 0.78};

    // 1. Apple Logo
    drawAppleLogo(cr, 18.0f, 13.0f, 13.5f, ink);

    // 2. Active Application Name in bold (dynamically from window manager)
    std::string appName = tracker_.activeAppTitle();
    if (appName.empty()) appName = "Finder";
    drawText(cr, appName, 32.0f, 0.0f, 140.0f, "Sans Bold 9", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_LEFT, true, mb.h);

    PangoLayout* appLayout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_from_string("Sans Bold 9");
    pango_layout_set_font_description(appLayout, desc);
    pango_font_description_free(desc);
    pango_layout_set_text(appLayout, appName.c_str(), -1);
    int appW = 0, appH = 0;
    pango_layout_get_pixel_size(appLayout, &appW, &appH);
    g_object_unref(appLayout);

    float menusX = 36.0f + static_cast<float>(appW) + 14.0f;
    drawText(cr, "File   Edit   View   Window   Help", menusX, 0.0f, 260.0f, "Sans 9", sub.r, sub.g, sub.b, sub.a, PANGO_ALIGN_LEFT, true, mb.h);

    // 3. Right Status Items matching Image 0
    float rx = mb.w - 14.0f;

    // Clock / Date: e.g. "Tue Apr 1  9:41 AM"
    std::time_t now = std::time(nullptr);
    std::tm tmNow{};
    localtime_r(&now, &tmNow);
    char clockBuf[64];
    std::strftime(clockBuf, sizeof(clockBuf), "%a %b %-d  %-I:%M %p", &tmNow);

    drawText(cr, clockBuf, rx - 128.0f, 0.0f, 128.0f, "Sans 9", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_RIGHT, true, mb.h);

    // Privacy orange dot (diameter 4px)
    cairo_save(cr);
    cairo_arc(cr, rx - 138.0f, 13.0f, 2.0, 0.0, 2.0 * kPi);
    cairo_set_source_rgba(cr, 0.95, 0.58, 0.16, 0.98);
    cairo_fill(cr);
    cairo_restore(cr);

    // Control Centre stacked capsule icon
    drawControlCenterStackedGlyph(cr, rx - 162.0f, 13.0f, 13.0f, ink);

    // Spotlight magnifying glass
    drawSearchGlyph(cr, rx - 192.0f, 13.0f, 12.5f, ink);

    // Battery icon
    drawBatteryGlyph(cr, rx - 236.0f, 7.5f, 22.0f, 11.0f, batteryPercent_, batteryCharging_, ink);

    // Wi-Fi icon
    drawWifiGlyph(cr, rx - 264.0f, 13.0f, 12.5f, wifiOn_ ? ink : Rgba{ink.r, ink.g, ink.b, 0.40});

    // Orange Microphone Pill
    if (micActive_) {
        drawMicPill(cr, rx - 308.0f, 3.0f, 32.0f, 20.0f);
    }

    // Backdrop mode pill
    const char* modeStr = (backdropMode_ == 0 && hasDesktopCapture_)
        ? "Live BG"
        : (backdropMode_ == 2 ? "Optics Lab" : "Lake Tahoe");
    pathRoundedRect(cr, rx - 400.0f, 3.0f, 82.0f, 20.0f, 10.0f);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
    cairo_fill(cr);
    drawText(cr, modeStr, rx - 400.0f, 3.0f, 82.0f, "Sans Bold 7.5", 1.0, 1.0, 1.0, 0.94, PANGO_ALIGN_CENTER, true, 20.0f);
}

void LiquidGlassUi::drawSpotlight(cairo_t* cr) const {
    Rect sp = spotlightRect();
    Rgba ink = inkPrimary(darkAppearance_);
    Rgba sub = inkSecondary(darkAppearance_);

    drawSearchGlyph(cr, sp.x + 22.0f, sp.y + sp.h * 0.5f, 16.0f, sub);
    std::string display = spotlightQuery_.empty()
        ? (spotlightFocused_ ? "|" : "Spotlight Search")
        : (spotlightFocused_ ? (spotlightQuery_ + "|") : spotlightQuery_);
    Rgba txtCol = spotlightQuery_.empty() ? sub : ink;
    drawText(cr, display, sp.x + 42.0f, sp.y, sp.w - 60.0f, "Sans 11", txtCol.r, txtCol.g, txtCol.b, txtCol.a, PANGO_ALIGN_LEFT, true, sp.h);

    if (spotlightFocused_ || !spotlightQuery_.empty()) {
        Rect sr = spotlightResultsRect();
        std::string q = toLower(spotlightQuery_);
        float rowY = sr.y + 10.0f;
        int shown = 0;
        for (const auto& entry : kSpotlightEntries) {
            if (!q.empty() && toLower(entry.name).find(q) == std::string::npos &&
                toLower(entry.category).find(q) == std::string::npos) {
                continue;
            }
            if (shown >= 5) break;
            if (shown == 0) {
                pathRoundedRect(cr, sr.x + 10.0f, rowY, sr.w - 20.0f, 36.0f, 11.0f);
                cairo_set_source_rgba(cr, 0.24, 0.58, 1.0, 0.26);
                cairo_fill(cr);
            }
            pathRoundedRect(cr, sr.x + 16.0f, rowY + 6.0f, 24.0f, 24.0f, 7.0f);
            cairo_set_source_rgba(cr, entry.r, entry.g, entry.b, 0.94);
            cairo_fill(cr);
            drawText(cr, entry.name, sr.x + 48.0f, rowY, 200.0f, "Sans Bold 9.5", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_LEFT, true, 36.0f);
            drawText(cr, entry.category, sr.x + sr.w - 190.0f, rowY, 172.0f, "Sans 8", sub.r, sub.g, sub.b, sub.a, PANGO_ALIGN_RIGHT, true, 36.0f);
            rowY += 38.0f;
            ++shown;
        }
    }
}

void LiquidGlassUi::drawControlCenter(cairo_t* cr) const {
    Rgba ink = inkPrimary(darkAppearance_);
    Rgba sub = inkSecondary(darkAppearance_);

    // Wi-Fi slim pill
    Rect wf = ccWifiRect();
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_arc(cr, wf.x + 22.0f, wf.y + wf.h * 0.5f, 14.0f, 0.0, 2.0 * kPi);
    cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, wifiOn_ ? 0.26 : 0.10);
    cairo_fill(cr);
    cairo_restore(cr);
    drawWifiGlyph(cr, wf.x + 22.0f, wf.y + wf.h * 0.5f, 14.0f, wifiOn_ ? Rgba{0.35, 0.72, 1.0, 1.0} : ink);
    drawText(cr, "Wi-Fi", wf.x + 42.0f, wf.y + 8.0f, 70.0f, "Sans Bold 8", ink.r, ink.g, ink.b, ink.a);
    drawText(cr, wifiOn_ ? "Connected" : "Off", wf.x + 42.0f, wf.y + 22.0f, 70.0f, "Sans 7", sub.r, sub.g, sub.b, sub.a);

    // Bluetooth + AirDrop circle droplets
    Rect bt = ccBtCircleRect();
    drawBluetoothGlyph(cr, bt.x + bt.w * 0.5f, bt.y + bt.h * 0.5f, 16.0f, btOn_ ? Rgba{0.38, 0.74, 1.0, 1.0} : ink);
    Rect ad = ccAirCircleRect();
    drawAirDropGlyph(cr, ad.x + ad.w * 0.5f, ad.y + ad.h * 0.5f, 16.0f, airdropOn_ ? Rgba{0.38, 0.74, 1.0, 1.0} : ink);

    // Media card
    Rect mp = ccMediaRect();
    pathRoundedRect(cr, mp.x + 12.0f, mp.y + 10.0f, 34.0f, 34.0f, 8.0f);
    if (musicPlaying_) {
        cairo_pattern_t* pat = cairo_pattern_create_linear(mp.x + 12.0f, mp.y + 10.0f, mp.x + 46.0f, mp.y + 44.0f);
        cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.25, 0.65, 1.0, 0.95);
        cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.68, 0.28, 0.95, 0.95);
        cairo_set_source(cr, pat);
        cairo_fill(cr);
        cairo_pattern_destroy(pat);
    } else {
        cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, 0.14);
        cairo_fill(cr);
    }
    drawText(cr, kTracks[trackIndex_], mp.x + 12.0f, mp.y + 49.0f, mp.w - 24.0f, "Sans Bold 8", ink.r, ink.g, ink.b, ink.a);

    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, 0.88);
    float ty = mp.y + 78.0f;
    cairo_move_to(cr, mp.x + 30.0f, ty - 5.0f); cairo_line_to(cr, mp.x + 22.0f, ty); cairo_line_to(cr, mp.x + 30.0f, ty + 5.0f); cairo_close_path(cr); cairo_fill(cr);
    if (musicPlaying_) {
        cairo_rectangle(cr, mp.x + 54.0f, ty - 5.5f, 3.5f, 11.0f);
        cairo_rectangle(cr, mp.x + 61.0f, ty - 5.5f, 3.5f, 11.0f);
        cairo_fill(cr);
    } else {
        cairo_move_to(cr, mp.x + 55.0f, ty - 6.0f); cairo_line_to(cr, mp.x + 66.0f, ty); cairo_line_to(cr, mp.x + 55.0f, ty + 6.0f); cairo_close_path(cr); cairo_fill(cr);
    }
    cairo_move_to(cr, mp.x + 88.0f, ty - 5.0f); cairo_line_to(cr, mp.x + 96.0f, ty); cairo_line_to(cr, mp.x + 88.0f, ty + 5.0f); cairo_close_path(cr); cairo_fill(cr);
    cairo_restore(cr);

    // Focus pill + Stage / Mirror buttons
    Rect fp = ccFocusPillRect();
    drawMoonGlyph(cr, fp.x + 22.0f, fp.y + fp.h * 0.5f, 14.0f, focusOn_ ? Rgba{0.62, 0.50, 1.0, 1.0} : ink);
    drawText(cr, "Focus", fp.x + 42.0f, fp.y, 70.0f, "Sans Bold 8", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_LEFT, true, fp.h);

    auto drawBoxIcon = [&](Rect r, bool active, bool doubleBox) {
        float cx = r.x + r.w * 0.5f;
        float cy = r.y + r.h * 0.5f;
        cairo_save(cr);
        cairo_new_path(cr);
        cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, active ? 0.98 : 0.85);
        cairo_set_line_width(cr, 1.3);
        pathRoundedRect(cr, cx - 8.0f, cy - 5.5f, 11.0f, 8.5f, 2.0f);
        cairo_stroke(cr);
        if (doubleBox) {
            pathRoundedRect(cr, cx - 2.0f, cy - 2.0f, 11.0f, 8.5f, 2.0f);
            cairo_stroke(cr);
        } else {
            cairo_rectangle(cr, cx - 5.0f, cy - 3.0f, 2.5f, 4.0f);
            cairo_fill(cr);
        }
        cairo_restore(cr);
    };
    drawBoxIcon(ccStageCircleRect(), showFinder_, false);
    drawBoxIcon(ccMirrorCircleRect(), dockStyle_ != DockIconStyle::Default, true);

    // Slim Sound & Display Slider Pills
    auto drawCcSlider = [&](Rect r, const char* title, float val, bool isSound) {
        drawText(cr, title, r.x + 14.0f, r.y + 6.0f, 100.0f, "Sans Bold 8", ink.r, ink.g, ink.b, ink.a);
        float trackX = r.x + 30.0f;
        float trackY = r.y + 31.0f;
        float trackW = r.w - (isSound ? 82.0f : 58.0f);

        if (isSound) {
            drawSpeakerGlyph(cr, r.x + 16.0f, trackY + 1.5f, 11.0f, ink, false);
            drawSpeakerGlyph(cr, r.x + r.w - 38.0f, trackY + 1.5f, 11.0f, ink, true);
            cairo_save(cr);
            cairo_new_path(cr);
            cairo_arc(cr, r.x + r.w - 17.0f, trackY + 1.5f, 9.5f, 0.0, 2.0 * kPi);
            cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, 0.14);
            cairo_fill(cr);
            cairo_restore(cr);
            drawAirDropGlyph(cr, r.x + r.w - 17.0f, trackY + 1.5f, 10.0f, ink);
        } else {
            drawSunGlyph(cr, r.x + 16.0f, trackY + 1.5f, 11.0f, sub);
            drawSunGlyph(cr, r.x + r.w - 16.0f, trackY + 1.5f, 13.0f, ink);
        }

        pathRoundedRect(cr, trackX, trackY, trackW, 3.0f, 1.5f);
        cairo_set_source_rgba(cr, 0.04, 0.06, 0.10, 0.45);
        cairo_fill(cr);

        float fillW = std::max(3.0f, trackW * val);
        pathRoundedRect(cr, trackX, trackY, fillW, 3.0f, 1.5f);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.94);
        cairo_fill(cr);

        cairo_save(cr);
        cairo_new_path(cr);
        cairo_arc(cr, trackX + fillW, trackY + 1.5f, 6.5f, 0.0, 2.0 * kPi);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.98);
        cairo_fill(cr);
        cairo_restore(cr);
    };

    drawCcSlider(ccSoundRect(), "Sound", volume_, true);
    drawCcSlider(ccDisplayRect(), "Display", brightness_, false);

    // 8 circular quick-action droplets (2 rows of 4, matching liquid-glass-macos.jpg)
    const char* quickLabels[8] = {"◐", "▦", "◷", "⌑", "⊞", "◫", "◎", "⚙"};
    for (int i = 0; i < 8; ++i) {
        Rect qr = ccQuickCircleRect(i);
        if (i == 0) {
            float cx = qr.x + qr.w * 0.5f;
            float cy = qr.y + qr.h * 0.5f;
            cairo_save(cr);
            cairo_new_path(cr);
            cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, 0.92);
            cairo_arc(cr, cx, cy, 7.5f, 0.0, 2.0 * kPi);
            cairo_set_line_width(cr, 1.4);
            cairo_stroke(cr);
            cairo_arc(cr, cx, cy, 7.0f, -kPi * 0.5, kPi * 0.5);
            cairo_fill(cr);
            cairo_restore(cr);
        } else {
            drawText(cr, quickLabels[i], qr.x, qr.y, qr.w, "Sans 11", ink.r, ink.g, ink.b,
                     quickCircleState_[i] ? 0.98 : 0.78, PANGO_ALIGN_CENTER, true, qr.h);
        }
    }

    Rect eb = ccEditBtnRect();
    drawText(cr, "Edit Controls", eb.x, eb.y, eb.w, "Sans Bold 7.5", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_CENTER, true, eb.h);
}

void LiquidGlassUi::drawWidgets(cairo_t* cr) const {
    Rgba ink = inkPrimary(darkAppearance_);
    Rgba sub = inkSecondary(darkAppearance_);

    // 1. Slim Calendar Card
    Rect ca = widCalendarRect();
    drawText(cr, "NOVEMBER", ca.x + 10.0f, ca.y + 8.0f, ca.w - 20.0f, "Sans Bold 6", ink.r, ink.g, ink.b, 0.90);
    const char* wd[7] = {"M", "T", "W", "T", "F", "S", "S"};
    float colW = (ca.w - 16.0f) / 7.0f;
    for (int c = 0; c < 7; ++c) {
        drawText(cr, wd[c], ca.x + 8.0f + c * colW, ca.y + 19.0f, colW, "Sans Bold 5.5", sub.r, sub.g, sub.b, 0.72, PANGO_ALIGN_CENTER);
    }
    for (int day = 1; day <= 30; ++day) {
        int idx = day - 1;
        int row = idx / 7;
        int col = idx % 7;
        float dx = ca.x + 8.0f + col * colW;
        float dy = ca.y + 30.0f + row * 12.0f;
        if (day == 26) {
            cairo_save(cr);
            cairo_new_path(cr);
            cairo_arc(cr, dx + colW * 0.5f, dy + 4.8f, 5.2f, 0.0, 2.0 * kPi);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.88);
            cairo_fill(cr);
            cairo_restore(cr);
        }
        char dBuf[4];
        std::snprintf(dBuf, sizeof(dBuf), "%d", day);
        drawText(cr, dBuf, dx, dy, colW, (day == 26) ? "Sans Bold 5.5" : "Sans 5.5",
                 (day == 26) ? 0.12 : ink.r, (day == 26) ? 0.14 : ink.g, (day == 26) ? 0.18 : ink.b, 0.92, PANGO_ALIGN_CENTER);
    }

    // 2. Architectural Photo Card (clean monochrome illustration inside glass card)
    Rect ph = widPhotoRect();
    cairo_save(cr);
    pathRoundedRect(cr, ph.x + 3.0f, ph.y + 3.0f, ph.w - 6.0f, ph.h - 6.0f, 17.0f);
    cairo_clip(cr);
    cairo_pattern_t* skyP = cairo_pattern_create_linear(ph.x, ph.y, ph.x, ph.y + ph.h);
    cairo_pattern_add_color_stop_rgba(skyP, 0.0, 0.64, 0.70, 0.78, 0.48);
    cairo_pattern_add_color_stop_rgba(skyP, 1.0, 0.42, 0.48, 0.56, 0.48);
    cairo_set_source(cr, skyP);
    cairo_paint(cr);
    cairo_pattern_destroy(skyP);

    // Pediment + columns silhouette
    cairo_set_source_rgba(cr, 0.92, 0.95, 0.98, 0.55);
    cairo_move_to(cr, ph.x + 14.0f, ph.y + 36.0f);
    cairo_line_to(cr, ph.x + ph.w * 0.5f, ph.y + 18.0f);
    cairo_line_to(cr, ph.x + ph.w - 14.0f, ph.y + 36.0f);
    cairo_close_path(cr);
    cairo_fill(cr);
    for (int c = 0; c < 4; ++c) {
        cairo_rectangle(cr, ph.x + 21.0f + c * 15.0f, ph.y + 38.0f, 6.0f, 44.0f);
    }
    cairo_fill(cr);
    cairo_restore(cr);

    // 3. Slim Translucent World Clocks Pill
    Rect wc = widWorldRect();
    std::time_t now = std::time(nullptr);
    std::tm tmNow{};
    localtime_r(&now, &tmNow);
    const char* cities[] = {"Cupertino", "Tokyo", "Sydney", "Paris"};
    const int hrsOff[] = {-8, 9, 11, 1};
    for (int i = 0; i < 4; ++i) {
        float cx = wc.x + 27.0f + i * 47.0f;
        int hh = (tmNow.tm_hour + hrsOff[i] + 24) % 24;
        drawTranslucentClock(cr, cx, wc.y + 27.0f, 17.0f, hh, tmNow.tm_min);
        drawText(cr, cities[i], cx - 22.0f, wc.y + 49.0f, 44.0f, "Sans Bold 6", ink.r, ink.g, ink.b, 0.92, PANGO_ALIGN_CENTER);
        drawText(cr, "Today", cx - 22.0f, wc.y + 59.0f, 44.0f, "Sans 5.5", sub.r, sub.g, sub.b, 0.80, PANGO_ALIGN_CENTER);
    }
}

void LiquidGlassUi::drawFinderWindow(cairo_t* cr) const {
    Rect f = finderRect();
    Rgba darkInk{0.10, 0.12, 0.16, 0.94};
    Rgba darkSub{0.34, 0.38, 0.45, 0.80};

    // Traffic lights
    const double tl[3][3] = {{1.0, 0.37, 0.34}, {1.0, 0.74, 0.18}, {0.16, 0.78, 0.25}};
    for (int i = 0; i < 3; ++i) {
        cairo_save(cr);
        cairo_new_path(cr);
        cairo_arc(cr, f.x + 20.0f + i * 18.0f, f.y + 20.0f, 5.5f, 0.0, 2.0 * kPi);
        cairo_set_source_rgba(cr, tl[i][0], tl[i][1], tl[i][2], 0.98);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    drawText(cr, "<   >", f.x + 80.0f, f.y + 11.0f, 44.0f, "Sans Bold 9", darkSub.r, darkSub.g, darkSub.b, 0.85);
    drawText(cr, "Applications", f.x + 126.0f, f.y + 11.0f, 160.0f, "Sans Bold 10", darkInk.r, darkInk.g, darkInk.b, 0.95);

    const char* appNames[12] = {
        "Finder", "Launchpad", "Safari", "Messages",
        "Mail", "Photos", "Calendar", "Notes",
        "Music", "Terminal", "Settings", "Trash",
    };
    float startX = f.x + 48.0f;
    float startY = f.y + 60.0f;
    float colStep = (f.w - 96.0f) / 4.0f;
    float rowStep = 98.0f;
    for (int i = 0; i < 12; ++i) {
        int col = i % 4;
        int row = i / 4;
        float ix = startX + col * colStep + (colStep - 52.0f) * 0.5f;
        float iy = startY + row * rowStep;
        drawVectorAppIcon(cr, i, ix, iy, 52.0f, DockIconStyle::Default);
        drawText(cr, appNames[i], ix - 16.0f, iy + 58.0f, 84.0f, "Sans 8", darkInk.r, darkInk.g, darkInk.b, 0.90, PANGO_ALIGN_CENTER);
    }

    drawText(cr, "12 items, Liquid Glass Preview", f.x, f.y + f.h - 24.0f, f.w, "Sans 7.5", darkSub.r, darkSub.g, darkSub.b, 0.82, PANGO_ALIGN_CENTER);
}

void LiquidGlassUi::drawAlertDialog(cairo_t* cr) const {
    Rect al = alertRect();
    Rgba ink{0.98, 0.99, 1.0, 0.96};
    Rgba sub{0.84, 0.89, 0.97, 0.80};

    pathRoundedRect(cr, al.x + al.w * 0.5f - 20.0f, al.y + 18.0f, 40.0f, 40.0f, 11.0f);
    cairo_set_source_rgba(cr, 0.16, 0.48, 0.96, 0.96);
    cairo_fill(cr);
    drawText(cr, ">_", al.x + al.w * 0.5f - 20.0f, al.y + 18.0f, 40.0f, "Sans Bold 11", 1.0, 1.0, 1.0, 0.98, PANGO_ALIGN_CENTER, true, 40.0f);

    drawText(cr, "\"Wallpaper.png\" already exists.\nDo you want to replace it?",
             al.x + 16.0f, al.y + 68.0f, al.w - 32.0f, "Sans Bold 9", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_CENTER);
    drawText(cr, "Replacing it will overwrite its current\nLiquid Glass backdrop.",
             al.x + 16.0f, al.y + 104.0f, al.w - 32.0f, "Sans 7.5", sub.r, sub.g, sub.b, sub.a, PANGO_ALIGN_CENTER);

    pathRoundedRect(cr, al.x + 18.0f, al.y + al.h - 82.0f, al.w - 36.0f, 30.0f, 15.0f);
    cairo_set_source_rgba(cr, 0.08, 0.52, 1.0, 0.96);
    cairo_fill(cr);
    drawText(cr, "Replace", al.x + 18.0f, al.y + al.h - 82.0f, al.w - 36.0f, "Sans Bold 9", 1.0, 1.0, 1.0, 0.98, PANGO_ALIGN_CENTER, true, 30.0f);

    pathRoundedRect(cr, al.x + 18.0f, al.y + al.h - 44.0f, al.w - 36.0f, 30.0f, 15.0f);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.16);
    cairo_fill(cr);
    drawText(cr, "Cancel", al.x + 18.0f, al.y + al.h - 44.0f, al.w - 36.0f, "Sans Bold 9", 1.0, 1.0, 1.0, 0.95, PANGO_ALIGN_CENTER, true, 30.0f);
}

void LiquidGlassUi::drawTuner(cairo_t* cr) const {
    Rect tn = tunerRect();
    Rgba ink = inkPrimary(darkAppearance_);
    Rgba sub = inkSecondary(darkAppearance_);

    drawText(cr, "Liquid Glass Shader Lab", tn.x + 16.0f, tn.y + 14.0f, tn.w - 32.0f, "Sans Bold 9.5", ink.r, ink.g, ink.b, ink.a);
    drawText(cr, "1-4 Presets • I Icons • F Window • B Backdrop", tn.x + 16.0f, tn.y + 30.0f, tn.w - 32.0f, "Sans 6.5", sub.r, sub.g, sub.b, sub.a);

    struct Row { const char* name; float norm; float val; };
    const Row rows[] = {
        {"Refraction", material_.refraction / 2.0f, material_.refraction},
        {"Dispersion", material_.dispersion / 2.5f, material_.dispersion},
        {"Frost / Blur", material_.frost, material_.frost},
        {"Rim Shine", material_.specular / 2.0f, material_.specular},
        {"Tint Opacity", material_.tintAlpha / 0.45f, material_.tintAlpha},
    };
    for (int i = 0; i < 5; ++i) {
        Rect sr = sliderRectInTuner(i);
        char valBuf[16];
        std::snprintf(valBuf, sizeof(valBuf), "%.2f", rows[i].val);
        drawText(cr, rows[i].name, sr.x, sr.y - 3.0f, 150.0f, "Sans 8", ink.r, ink.g, ink.b, ink.a);
        drawText(cr, valBuf, sr.x + sr.w - 40.0f, sr.y - 3.0f, 40.0f, "Sans Bold 7.5", sub.r, sub.g, sub.b, sub.a, PANGO_ALIGN_RIGHT);

        float ty = sr.y + 14.0f;
        pathRoundedRect(cr, sr.x, ty, sr.w, 4.0f, 2.0f);
        cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, 0.18);
        cairo_fill(cr);

        float n = std::clamp(rows[i].norm, 0.0f, 1.0f);
        pathRoundedRect(cr, sr.x, ty, std::max(4.0f, sr.w * n), 4.0f, 2.0f);
        cairo_set_source_rgba(cr, 0.28, 0.68, 1.0, 0.94);
        cairo_fill(cr);

        cairo_save(cr);
        cairo_new_path(cr);
        cairo_arc(cr, sr.x + n * sr.w, ty + 2.0f, 5.5f, 0.0, 2.0 * kPi);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.98);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    const char* presetNames[] = {"Preset: Clear", "Preset: Frost", "Preset: Smoked", "Preset: Aqua"};
    const char* dockNames[] = {"Icons: Default", "Icons: Dark", "Icons: Clear", "Icons: Tinted"};
    auto drawBtn = [&](float x, float y, float w, const char* label) {
        pathRoundedRect(cr, x, y, w, 22.0f, 11.0f);
        cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, 0.14);
        cairo_fill(cr);
        drawText(cr, label, x, y, w, "Sans Bold 7.5", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_CENTER, true, 22.0f);
    };
    drawBtn(tn.x + 16.0f, tn.y + tn.h - 68.0f, 122.0f, presetNames[static_cast<int>(preset_)]);
    drawBtn(tn.x + 148.0f, tn.y + tn.h - 68.0f, 122.0f, dockNames[static_cast<int>(dockStyle_)]);
    drawBtn(tn.x + 16.0f, tn.y + tn.h - 36.0f, 122.0f, "Recapture (R)");
    drawBtn(tn.x + 148.0f, tn.y + tn.h - 36.0f, 122.0f, "Toggle BG (B)");
}

void LiquidGlassUi::drawAppleLogo(cairo_t* cr, float cx, float cy, float size, Rgba col) const {
    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    float s = size / 20.0f;
    cairo_scale(cr, s, s);

    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);

    // Leaf
    cairo_new_path(cr);
    cairo_move_to(cr, 0.6f, -5.6f);
    cairo_curve_to(cr, 0.6f, -7.2f, 2.4f, -8.0f, 3.4f, -8.0f);
    cairo_curve_to(cr, 3.6f, -6.4f, 2.0f, -5.2f, 0.6f, -5.6f);
    cairo_close_path(cr);
    cairo_fill(cr);

    // Body with bite
    cairo_new_path(cr);
    cairo_move_to(cr, 0.0f, -3.6f);
    cairo_curve_to(cr, -1.2f, -5.0f, -4.0f, -5.0f, -5.4f, -3.0f);
    cairo_curve_to(cr, -7.2f, -0.4f, -6.4f, 4.4f, -4.0f, 7.6f);
    cairo_curve_to(cr, -2.8f, 9.2f, -1.0f, 9.2f, 0.0f, 8.0f);
    cairo_curve_to(cr, 1.0f, 9.2f, 2.8f, 9.2f, 4.0f, 7.6f);
    cairo_curve_to(cr, 5.6f, 5.2f, 6.2f, 3.0f, 6.4f, 2.4f);
    // Bite
    cairo_curve_to(cr, 4.0f, 2.2f, 3.6f, -1.2f, 5.6f, -2.4f);
    // Top right shoulder
    cairo_curve_to(cr, 4.8f, -4.2f, 2.4f, -5.0f, 1.0f, -3.6f);
    cairo_curve_to(cr, 0.4f, -3.2f, 0.2f, -3.2f, 0.0f, -3.6f);
    cairo_close_path(cr);
    cairo_fill(cr);

    cairo_restore(cr);
}

void LiquidGlassUi::drawControlCenterStackedGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) const {
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a);
    cairo_set_line_width(cr, 1.15);
    float w = size * 0.88f;
    float h = size * 0.36f;

    // Top capsule: slider with knob on right
    pathRoundedRect(cr, cx - w * 0.5f, cy - h - 1.2f, w, h, h * 0.5f);
    cairo_stroke(cr);
    cairo_arc(cr, cx + w * 0.22f, cy - h * 0.5f - 1.2f, h * 0.34f, 0.0, 2.0 * kPi);
    cairo_fill(cr);

    // Bottom capsule: slider with knob on left
    pathRoundedRect(cr, cx - w * 0.5f, cy + 1.2f, w, h, h * 0.5f);
    cairo_stroke(cr);
    cairo_arc(cr, cx - w * 0.22f, cy + h * 0.5f + 1.2f, h * 0.34f, 0.0, 2.0 * kPi);
    cairo_fill(cr);

    cairo_restore(cr);
}

void LiquidGlassUi::drawMicPill(cairo_t* cr, float x, float y, float w, float h) const {
    cairo_save(cr);
    pathRoundedRect(cr, x, y, w, h, h * 0.5f);
    cairo_set_source_rgba(cr, 0.94, 0.52, 0.16, 0.96);
    cairo_fill(cr);

    float cx = x + w * 0.5f;
    float cy = y + h * 0.5f;
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.98);

    // Mic head capsule
    pathRoundedRect(cr, cx - 2.5f, cy - 5.5f, 5.0f, 7.0f, 2.5f);
    cairo_fill(cr);

    // Mic cradle
    cairo_set_line_width(cr, 1.1);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_new_sub_path(cr);
    cairo_arc(cr, cx, cy - 2.0f, 4.2f, 0.1, kPi - 0.1);
    cairo_stroke(cr);

    // Stem and base
    cairo_move_to(cr, cx, cy + 2.2f);
    cairo_line_to(cr, cx, cy + 4.8f);
    cairo_move_to(cr, cx - 3.0f, cy + 4.8f);
    cairo_line_to(cr, cx + 3.0f, cy + 4.8f);
    cairo_stroke(cr);

    cairo_restore(cr);
}

void LiquidGlassUi::drawBatteryGlyph(cairo_t* cr, float x, float y, float w, float h, int percent, bool charging, Rgba col) const {
    cairo_save(cr);
    float bodyW = w - 3.5f;
    float bodyH = h;
    float r = 2.5f;

    // Outline
    pathRoundedRect(cr, x, y, bodyW, bodyH, r);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a * 0.85);
    cairo_set_line_width(cr, 1.1);
    cairo_stroke(cr);

    // Positive terminal nub
    pathRoundedRect(cr, x + bodyW + 0.5f, y + bodyH * 0.5f - 2.0f, 2.0f, 4.0f, 1.0f);
    cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a * 0.70);
    cairo_fill(cr);

    // Battery fill
    float fillPct = std::clamp(percent / 100.0f, 0.05f, 1.0f);
    float innerW = (bodyW - 4.0f) * fillPct;
    if (innerW > 0.5f) {
        pathRoundedRect(cr, x + 2.0f, y + 2.0f, innerW, bodyH - 4.0f, 1.5f);
        if (charging) {
            cairo_set_source_rgba(cr, 0.32, 0.85, 0.45, 0.96);
        } else if (percent > 20) {
            cairo_set_source_rgba(cr, col.r, col.g, col.b, col.a * 0.95);
        } else {
            cairo_set_source_rgba(cr, 1.0, 0.28, 0.24, 0.95);
        }
        cairo_fill(cr);
    }

    cairo_restore(cr);
}

void LiquidGlassUi::drawDock(cairo_t* cr) const {
    Rect dk = dockRect();
    Rgba ink = inkPrimary(darkAppearance_);
    const auto& items = tracker_.items();
    int count = static_cast<int>(items.size());

    // Separator line before the last item (Trash)
    if (count > 1) {
        float sepX = dk.x + 12.0f + (count - 1) * 47.0f - 2.5f;
        cairo_save(cr);
        cairo_new_path(cr);
        cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, 0.22);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, sepX, dk.y + 12.0f);
        cairo_line_to(cr, sepX, dk.y + dk.h - 12.0f);
        cairo_stroke(cr);
        cairo_restore(cr);
    }

    for (int i = 0; i < count; ++i) {
        const auto& item = items[i];
        Rect ir = dockIconRect(i);

        // Try getting loaded desktop/theme icon surface
        cairo_surface_t* iconSurf = const_cast<AppTracker&>(tracker_).getIconSurface(item.iconName, 48);
        if (iconSurf) {
            cairo_save(cr);
            pathRoundedRect(cr, ir.x, ir.y, ir.w, ir.h, ir.w * 0.22f);
            cairo_clip(cr);
            int sw = cairo_image_surface_get_width(iconSurf);
            int sh = cairo_image_surface_get_height(iconSurf);
            cairo_translate(cr, ir.x, ir.y);
            cairo_scale(cr, static_cast<double>(ir.w) / sw, static_cast<double>(ir.h) / sh);
            cairo_set_source_surface(cr, iconSurf, 0, 0);
            cairo_paint(cr);
            cairo_restore(cr);
        } else if (item.builtinVectorIdx >= 0) {
            drawVectorAppIcon(cr, item.builtinVectorIdx, ir.x, ir.y, ir.w, dockStyle_);
        } else {
            // Sleek fallback vector icon with colored gradient
            cairo_save(cr);
            pathRoundedRect(cr, ir.x, ir.y, ir.w, ir.h, ir.w * 0.22f);
            cairo_pattern_t* pat = cairo_pattern_create_linear(ir.x, ir.y, ir.x, ir.y + ir.h);
            cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.25, 0.52, 0.95, 0.98);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.12, 0.28, 0.65, 0.98);
            cairo_set_source(cr, pat);
            cairo_fill(cr);
            cairo_pattern_destroy(pat);

            std::string initial = !item.name.empty() ? item.name.substr(0, 1) : ">";
            drawText(cr, initial, ir.x, ir.y, ir.w, "Sans Bold 16", 1.0, 1.0, 1.0, 0.95, PANGO_ALIGN_CENTER, true, ir.h);
            cairo_restore(cr);
        }

        // Running indicator dot under open apps
        if (item.isRunning) {
            float cx = ir.x + ir.w * 0.5f;
            float cy = dk.y + dk.h - 4.5f;
            cairo_save(cr);
            cairo_new_path(cr);
            if (item.isFocused) {
                // Brighter/larger dot for focused app
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.98);
                cairo_arc(cr, cx, cy, 2.2f, 0.0, 2.0 * kPi);
            } else {
                cairo_set_source_rgba(cr, ink.r, ink.g, ink.b, 0.85);
                cairo_arc(cr, cx, cy, 1.8f, 0.0, 2.0 * kPi);
            }
            cairo_fill(cr);
            cairo_restore(cr);
        }
    }
}

void LiquidGlassUi::drawAppleMenu(cairo_t* cr) const {
    Rect ap = appleMenuRect();
    Rgba ink = inkPrimary(darkAppearance_);
    Rgba sub = inkSecondary(darkAppearance_);

    // Outer subtle 1px border
    cairo_save(cr);
    pathRoundedRect(cr, ap.x, ap.y, ap.w, ap.h, 12.0f);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.18);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    cairo_restore(cr);

    const char* user = std::getenv("USER");
    std::string username = user ? user : "User";
    std::string logOutStr = "Log Out " + username + "...";

    struct MenuItemInfo {
        int id;
        std::string title;
        std::string shortcut;
        bool separatorAfter;
    };

    std::vector<MenuItemInfo> items = {
        {0, "About This Mac", "", true},
        {1, "System Settings...", "", false},
        {2, "App Store", "", true},
        {3, "Recent Items", ">", true},
        {4, "Force Quit...", "⌥⌘⎋", true},
        {5, "Sleep", "", false},
        {6, "Restart...", "", false},
        {7, "Shut Down...", "", true},
        {8, "Lock Screen", "⌃⌘Q", false},
        {9, logOutStr, "⇧⌘Q", false},
    };

    float curY = ap.y + 6.0f;
    for (size_t i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        bool isHovered = (hoveredAppleMenuItem_ == static_cast<int>(i));

        float rowH = 25.0f;
        float rowY = curY;

        if (isHovered) {
            // Blue macOS selection pill (matching Image 1)
            cairo_save(cr);
            pathRoundedRect(cr, ap.x + 5.0f, rowY, ap.w - 10.0f, rowH, 6.0f);
            cairo_set_source_rgba(cr, 0.23, 0.51, 0.96, 0.98); // #3b82f6 macOS Blue
            cairo_fill(cr);
            cairo_restore(cr);
        }

        Rgba textCol = isHovered ? Rgba{1.0, 1.0, 1.0, 1.0} : ink;
        Rgba subCol = isHovered ? Rgba{1.0, 1.0, 1.0, 0.92} : sub;

        // Draw icon on left
        float iconCx = ap.x + 22.0f;
        float iconCy = rowY + rowH * 0.5f;
        cairo_save(cr);
        cairo_set_source_rgba(cr, textCol.r, textCol.g, textCol.b, textCol.a);
        switch (it.id) {
            case 0: // About This Mac / Apple
                drawAppleLogo(cr, iconCx, iconCy, 12.0f, textCol);
                break;
            case 1: // System Settings (gear)
                drawGearIcon(cr, iconCx, iconCy, 6.5f, textCol, 8);
                break;
            case 2: // App Store ('A')
                drawText(cr, "A", iconCx - 5.0f, rowY, 10.0f, "Sans Bold 9", textCol.r, textCol.g, textCol.b, textCol.a, PANGO_ALIGN_CENTER, true, rowH);
                break;
            case 3: // Recent items (clock)
                cairo_arc(cr, iconCx, iconCy, 5.5, 0.0, 2.0 * kPi);
                cairo_set_line_width(cr, 1.1);
                cairo_stroke(cr);
                cairo_move_to(cr, iconCx, iconCy);
                cairo_line_to(cr, iconCx, iconCy - 3.2f);
                cairo_move_to(cr, iconCx, iconCy);
                cairo_line_to(cr, iconCx + 2.4f, iconCy);
                cairo_stroke(cr);
                break;
            case 4: // Force Quit (circle with cross)
                cairo_arc(cr, iconCx, iconCy, 5.5, 0.0, 2.0 * kPi);
                cairo_set_line_width(cr, 1.1);
                cairo_stroke(cr);
                cairo_move_to(cr, iconCx - 2.8f, iconCy - 2.8f);
                cairo_line_to(cr, iconCx + 2.8f, iconCy + 2.8f);
                cairo_move_to(cr, iconCx + 2.8f, iconCy - 2.8f);
                cairo_line_to(cr, iconCx - 2.8f, iconCy + 2.8f);
                cairo_stroke(cr);
                break;
            case 5: // Sleep (crescent moon)
                cairo_arc(cr, iconCx + 1.5f, iconCy, 5.0, 0.7 * kPi, 1.5 * kPi);
                cairo_arc_negative(cr, iconCx, iconCy, 4.0, 1.5 * kPi, 0.7 * kPi);
                cairo_close_path(cr);
                cairo_fill(cr);
                break;
            case 6: // Restart (triangle / cycle)
                cairo_move_to(cr, iconCx + 3.5f, iconCy - 4.5f);
                cairo_line_to(cr, iconCx - 4.0f, iconCy);
                cairo_line_to(cr, iconCx + 3.5f, iconCy + 4.5f);
                cairo_close_path(cr);
                cairo_fill(cr);
                break;
            case 7: // Shut Down (power symbol)
                cairo_arc(cr, iconCx, iconCy + 0.8f, 5.0, -kPi * 0.7, -kPi * 0.3);
                cairo_stroke(cr);
                cairo_move_to(cr, iconCx, iconCy - 4.5f);
                cairo_line_to(cr, iconCx, iconCy);
                cairo_stroke(cr);
                break;
            case 8: // Lock Screen
                pathRoundedRect(cr, iconCx - 4.0f, iconCy - 1.0f, 8.0f, 6.5f, 1.5f);
                cairo_fill(cr);
                cairo_arc(cr, iconCx, iconCy - 1.5f, 3.2f, kPi, 2.0 * kPi);
                cairo_set_line_width(cr, 1.1);
                cairo_stroke(cr);
                break;
            case 9: // Log Out (avatar)
                cairo_arc(cr, iconCx, iconCy - 2.0f, 3.0f, 0.0, 2.0 * kPi);
                cairo_fill(cr);
                cairo_arc(cr, iconCx, iconCy + 6.0f, 5.0f, -kPi * 0.85, -kPi * 0.15);
                cairo_fill(cr);
                break;
        }
        cairo_restore(cr);

        // Title text
        drawText(cr, it.title, ap.x + 36.0f, rowY, ap.w - 95.0f, "Sans 9", textCol.r, textCol.g, textCol.b, textCol.a, PANGO_ALIGN_LEFT, true, rowH);

        // Shortcut or chevron text
        if (!it.shortcut.empty()) {
            drawText(cr, it.shortcut, ap.x + ap.w - 56.0f, rowY, 46.0f, "Sans 8.5", subCol.r, subCol.g, subCol.b, subCol.a, PANGO_ALIGN_RIGHT, true, rowH);
        }

        curY += rowH;

        if (it.separatorAfter) {
            float sepY = curY + 3.0f;
            cairo_save(cr);
            cairo_move_to(cr, ap.x + 12.0f, sepY);
            cairo_line_to(cr, ap.x + ap.w - 12.0f, sepY);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
            cairo_set_line_width(cr, 1.0);
            cairo_stroke(cr);
            cairo_restore(cr);
            curY += 7.0f;
        }
    }
}

void LiquidGlassUi::drawAboutThisMac(cairo_t* cr) const {
    Rect ab = aboutDialogRect();
    Rgba ink = inkPrimary(darkAppearance_);
    Rgba sub = inkSecondary(darkAppearance_);

    // Outer subtle 1px border
    cairo_save(cr);
    pathRoundedRect(cr, ab.x, ab.y, ab.w, ab.h, 18.0f);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.20);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    cairo_restore(cr);

    // Large Apple logo
    drawAppleLogo(cr, ab.x + ab.w * 0.5f, ab.y + 48.0f, 38.0f, ink);

    drawText(cr, "macOS Tahoe", ab.x, ab.y + 76.0f, ab.w, "Sans Bold 14", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_CENTER);
    drawText(cr, "Mizzle Liquid Glass UI Edition", ab.x, ab.y + 98.0f, ab.w, "Sans 8.5", sub.r, sub.g, sub.b, sub.a, PANGO_ALIGN_CENTER);

    // Separator line
    cairo_save(cr);
    cairo_move_to(cr, ab.x + 24.0f, ab.y + 122.0f);
    cairo_line_to(cr, ab.x + ab.w - 24.0f, ab.y + 122.0f);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    cairo_restore(cr);

    // Specs
    float sy = ab.y + 138.0f;
    auto drawSpec = [&](const char* label, const char* value) {
        drawText(cr, label, ab.x + 32.0f, sy, 110.0f, "Sans Bold 8.5", sub.r, sub.g, sub.b, sub.a, PANGO_ALIGN_RIGHT);
        drawText(cr, value, ab.x + 152.0f, sy, ab.w - 180.0f, "Sans 8.5", ink.r, ink.g, ink.b, ink.a, PANGO_ALIGN_LEFT);
        sy += 24.0f;
    };

    drawSpec("Operating System", "CachyOS Linux (x86_64)");
    drawSpec("Compositor", "Wayland (Niri Layer-Shell)");
    drawSpec("Graphics", "GLSL Dual-Kawase Meniscus Blur");
    drawSpec("Memory", "32 GB RAM");
    drawSpec("Mizzle Core", "v1.0.0 (Liquid Glass)");

    // Blue OK Button
    Rect btn{ab.x + ab.w * 0.5f - 45.0f, ab.y + ab.h - 44.0f, 90.0f, 26.0f};
    cairo_save(cr);
    pathRoundedRect(cr, btn.x, btn.y, btn.w, btn.h, 13.0f);
    cairo_set_source_rgba(cr, 0.23, 0.51, 0.96, 0.98);
    cairo_fill(cr);
    cairo_restore(cr);
    drawText(cr, "OK", btn.x, btn.y, btn.w, "Sans Bold 9", 1.0, 1.0, 1.0, 0.98, PANGO_ALIGN_CENTER, true, btn.h);
}

void LiquidGlassUi::drawDockMenu(cairo_t* cr) const {
    Rect dm = dockMenuRect();
    int count = static_cast<int>(tracker_.items().size());
    if (dockMenuTargetIdx_ < 0 || dockMenuTargetIdx_ >= count) return;
    const auto& item = tracker_.items()[dockMenuTargetIdx_];

    Rgba ink = inkPrimary(darkAppearance_);
    Rgba sub = inkSecondary(darkAppearance_);

    // Outer subtle 1px border
    cairo_save(cr);
    pathRoundedRect(cr, dm.x, dm.y, dm.w, dm.h, 11.0f);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.18);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    cairo_restore(cr);

    // App header
    drawText(cr, item.name, dm.x + 12.0f, dm.y + 7.0f, dm.w - 24.0f, "Sans Bold 9.5", ink.r, ink.g, ink.b, ink.a);
    std::string st = item.isRunning ? "Running" : "Application";
    drawText(cr, st, dm.x + 12.0f, dm.y + 21.0f, dm.w - 24.0f, "Sans 7.5", sub.r, sub.g, sub.b, sub.a);

    // Separator line
    cairo_save(cr);
    cairo_move_to(cr, dm.x + 8.0f, dm.y + 36.0f);
    cairo_line_to(cr, dm.x + dm.w - 8.0f, dm.y + 36.0f);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    cairo_restore(cr);

    // Option 0: Keep in Dock
    float row0Y = dm.y + 40.0f;
    float rowH = 24.0f;
    bool hover0 = (hoveredDockMenuItem_ == 0);
    if (hover0) {
        cairo_save(cr);
        pathRoundedRect(cr, dm.x + 4.0f, row0Y, dm.w - 8.0f, rowH, 5.5f);
        cairo_set_source_rgba(cr, 0.23, 0.51, 0.96, 0.98);
        cairo_fill(cr);
        cairo_restore(cr);
    }
    Rgba col0 = hover0 ? Rgba{1.0, 1.0, 1.0, 1.0} : ink;
    if (item.isPinned) {
        drawText(cr, "✓", dm.x + 10.0f, row0Y, 14.0f, "Sans Bold 9", col0.r, col0.g, col0.b, col0.a, PANGO_ALIGN_LEFT, true, rowH);
    }
    drawText(cr, "Keep in Dock", dm.x + 26.0f, row0Y, dm.w - 36.0f, "Sans 9", col0.r, col0.g, col0.b, col0.a, PANGO_ALIGN_LEFT, true, rowH);

    // Separator before Quit if running
    if (item.isRunning) {
        cairo_save(cr);
        cairo_move_to(cr, dm.x + 8.0f, dm.y + 68.0f);
        cairo_line_to(cr, dm.x + dm.w - 8.0f, dm.y + 68.0f);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);
        cairo_restore(cr);

        // Option 1: Quit
        float row1Y = dm.y + 72.0f;
        bool hover1 = (hoveredDockMenuItem_ == 1);
        if (hover1) {
            cairo_save(cr);
            pathRoundedRect(cr, dm.x + 4.0f, row1Y, dm.w - 8.0f, rowH, 5.5f);
            cairo_set_source_rgba(cr, 0.23, 0.51, 0.96, 0.98);
            cairo_fill(cr);
            cairo_restore(cr);
        }
        Rgba col1 = hover1 ? Rgba{1.0, 1.0, 1.0, 1.0} : ink;
        drawText(cr, "Quit", dm.x + 12.0f, row1Y, dm.w - 24.0f, "Sans 9", col1.r, col1.g, col1.b, col1.a, PANGO_ALIGN_LEFT, true, rowH);

        // Option 2: Open
        float row2Y = dm.y + 96.0f;
        bool hover2 = (hoveredDockMenuItem_ == 2);
        if (hover2) {
            cairo_save(cr);
            pathRoundedRect(cr, dm.x + 4.0f, row2Y, dm.w - 8.0f, rowH, 5.5f);
            cairo_set_source_rgba(cr, 0.23, 0.51, 0.96, 0.98);
            cairo_fill(cr);
            cairo_restore(cr);
        }
        Rgba col2 = hover2 ? Rgba{1.0, 1.0, 1.0, 1.0} : ink;
        drawText(cr, "Open", dm.x + 12.0f, row2Y, dm.w - 24.0f, "Sans 9", col2.r, col2.g, col2.b, col2.a, PANGO_ALIGN_LEFT, true, rowH);
    } else {
        // Option 1: Open
        float row1Y = dm.y + 68.0f;
        bool hover1 = (hoveredDockMenuItem_ == 1);
        if (hover1) {
            cairo_save(cr);
            pathRoundedRect(cr, dm.x + 4.0f, row1Y, dm.w - 8.0f, rowH, 5.5f);
            cairo_set_source_rgba(cr, 0.23, 0.51, 0.96, 0.98);
            cairo_fill(cr);
            cairo_restore(cr);
        }
        Rgba col1 = hover1 ? Rgba{1.0, 1.0, 1.0, 1.0} : ink;
        drawText(cr, "Open", dm.x + 12.0f, row1Y, dm.w - 24.0f, "Sans 9", col1.r, col1.g, col1.b, col1.a, PANGO_ALIGN_LEFT, true, rowH);
    }
}

bool LiquidGlassUi::handleAppleMenuClick(float x, float y) {
    Rect ap = appleMenuRect();
    if (!ap.contains(x, y)) return false;

    float curY = ap.y + 6.0f;
    int clickedRow = -1;
    for (int i = 0; i < 10; ++i) {
        if (y >= curY && y < curY + 25.0f) {
            clickedRow = i;
            break;
        }
        curY += 25.0f;
        if (i == 0 || i == 2 || i == 3 || i == 4 || i == 7) curY += 7.0f;
    }

    if (clickedRow < 0) return true;

    switch (clickedRow) {
        case 0:
            showAboutThisMac_ = true;
            break;
        case 1:
            system("cinnamon-settings & || gnome-control-center & || systemsettings &");
            break;
        case 2:
            system("pamac-manager & || btrfs-assistant & || cachyos-pi &");
            break;
        case 3:
            system("thunar recent:/// & || nemo recent:/// & || nautilus recent:/// &");
            break;
        case 4:
            showAlert_ = true;
            break;
        case 5:
            system("systemctl suspend &");
            break;
        case 6:
            system("systemctl reboot &");
            break;
        case 7:
            system("systemctl poweroff &");
            break;
        case 8:
            system("loginctl lock-session &");
            break;
        case 9:
            system("loginctl terminate-user $USER &");
            break;
        default:
            break;
    }
    return true;
}

bool LiquidGlassUi::handleDockMenuClick(float x, float y) {
    Rect dm = dockMenuRect();
    if (!dm.contains(x, y)) return false;
    int count = static_cast<int>(tracker_.items().size());
    if (dockMenuTargetIdx_ < 0 || dockMenuTargetIdx_ >= count) return false;

    if (y >= dm.y + 40.0f && y < dm.y + 64.0f) {
        tracker_.togglePin(dockMenuTargetIdx_);
        return true;
    }

    const auto& item = tracker_.items()[dockMenuTargetIdx_];
    if (item.isRunning) {
        if (y >= dm.y + 72.0f && y < dm.y + 96.0f) {
            tracker_.closeItem(dockMenuTargetIdx_);
            return true;
        } else if (y >= dm.y + 96.0f && y < dm.y + 120.0f) {
            tracker_.activateItem(dockMenuTargetIdx_);
            return true;
        }
    } else {
        if (y >= dm.y + 68.0f && y < dm.y + 92.0f) {
            tracker_.activateItem(dockMenuTargetIdx_);
            return true;
        }
    }
    return true;
}

bool LiquidGlassUi::handleAboutClick(float x, float y) {
    Rect ab = aboutDialogRect();
    if (!ab.contains(x, y)) {
        showAboutThisMac_ = false;
        dirty_ = true;
        return true;
    }
    Rect btn{ab.x + ab.w * 0.5f - 45.0f, ab.y + ab.h - 44.0f, 90.0f, 26.0f};
    if (btn.contains(x, y)) {
        showAboutThisMac_ = false;
        dirty_ = true;
        return true;
    }
    return false;
}

} // namespace lg
