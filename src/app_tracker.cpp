#include "app_tracker.hpp"

#include <dirent.h>
#include <fcntl.h>
#include <glob.h>
#include <nlohmann/json.hpp>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

namespace lg {

namespace {

std::string toLower(const std::string& str) {
    std::string out = str;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    return out;
}

std::string runCommandCapture(const std::string& cmd) {
    FILE* fp = popen(cmd.c_str(), "r");
    if (!fp) return "";
    char buf[1024];
    std::string result;
    while (fgets(buf, sizeof(buf), fp) != nullptr) {
        result.append(buf);
    }
    pclose(fp);
    return result;
}

void ensureNiriSocketEnv() {
    if (std::getenv("NIRI_SOCKET") != nullptr) return;

    uid_t uid = getuid();
    std::string pattern = "/run/user/" + std::to_string(uid) + "/niri*.sock";
    glob_t g;
    if (glob(pattern.c_str(), 0, nullptr, &g) == 0) {
        if (g.gl_pathc > 0) {
            setenv("NIRI_SOCKET", g.gl_pathv[0], 1);
        }
        globfree(&g);
    }
}

cairo_surface_t* createCairoSurfaceFromPixbuf(GdkPixbuf* pb) {
    if (!pb) return nullptr;
    int w = gdk_pixbuf_get_width(pb);
    int h = gdk_pixbuf_get_height(pb);
    int nChannels = gdk_pixbuf_get_n_channels(pb);
    int rowstride = gdk_pixbuf_get_rowstride(pb);
    const guchar* pixels = gdk_pixbuf_read_pixels(pb);

    cairo_surface_t* surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_surface_flush(surface);
    uint32_t* dst = reinterpret_cast<uint32_t*>(cairo_image_surface_get_data(surface));
    int dstStride = cairo_image_surface_get_stride(surface) / 4;

    for (int y = 0; y < h; ++y) {
        const guchar* srcRow = pixels + y * rowstride;
        uint32_t* dstRow = dst + y * dstStride;
        for (int x = 0; x < w; ++x) {
            uint8_t r = srcRow[x * nChannels + 0];
            uint8_t g = srcRow[x * nChannels + 1];
            uint8_t b = srcRow[x * nChannels + 2];
            uint8_t a = (nChannels >= 4) ? srcRow[x * nChannels + 3] : 255;
            // Pre-multiply alpha for Cairo ARGB32
            uint8_t pr = (static_cast<uint32_t>(r) * a) / 255;
            uint8_t pg = (static_cast<uint32_t>(g) * a) / 255;
            uint8_t pbCol = (static_cast<uint32_t>(b) * a) / 255;
            dstRow[x] = (static_cast<uint32_t>(a) << 24) |
                        (static_cast<uint32_t>(pr) << 16) |
                        (static_cast<uint32_t>(pg) << 8) |
                        (static_cast<uint32_t>(pbCol));
        }
    }
    cairo_surface_mark_dirty(surface);
    return surface;
}

} // namespace

AppTracker::AppTracker() {
    const char* home = std::getenv("HOME");
    if (home) {
        configPath_ = std::string(home) + "/.config/mizzle/dock_apps.json";
    } else {
        configPath_ = "/tmp/mizzle_dock_apps.json";
    }
}

AppTracker::~AppTracker() {
    for (auto& pair : iconCache_) {
        if (pair.second) {
            cairo_surface_destroy(pair.second);
        }
    }
    iconCache_.clear();
}

void AppTracker::init() {
    indexDesktopFiles();
    loadConfig();
    refresh();
}

void AppTracker::indexDesktopFiles() {
    desktopAppsMap_.clear();

    std::vector<std::string> dirs = {
        "/usr/share/applications",
        "/usr/local/share/applications",
        "/var/lib/flatpak/exports/share/applications",
    };
    const char* home = std::getenv("HOME");
    if (home) {
        dirs.push_back(std::string(home) + "/.local/share/applications");
    }

    for (const auto& dirPath : dirs) {
        DIR* d = opendir(dirPath.c_str());
        if (!d) continue;
        struct dirent* ent;
        while ((ent = readdir(d)) != nullptr) {
            std::string fname = ent->d_name;
            if (fname.size() < 8 || fname.substr(fname.size() - 8) != ".desktop") continue;

            std::string fullPath = dirPath + "/" + fname;
            std::ifstream file(fullPath);
            if (!file) continue;

            DesktopAppMeta meta;
            meta.path = fullPath;
            std::string line;
            bool inDesktopEntry = false;
            while (std::getline(file, line)) {
                if (line == "[Desktop Entry]") {
                    inDesktopEntry = true;
                    continue;
                }
                if (!inDesktopEntry) continue;
                if (!line.empty() && line[0] == '[' && line != "[Desktop Entry]") break;

                if (line.rfind("Name=", 0) == 0 && meta.name.empty()) {
                    meta.name = line.substr(5);
                } else if (line.rfind("Exec=", 0) == 0 && meta.exec.empty()) {
                    meta.exec = line.substr(5);
                    // Strip %u, %U, %f etc.
                    size_t p = meta.exec.find(" %");
                    if (p != std::string::npos) meta.exec = meta.exec.substr(0, p);
                } else if (line.rfind("Icon=", 0) == 0 && meta.icon.empty()) {
                    meta.icon = line.substr(5);
                } else if (line.rfind("StartupWMClass=", 0) == 0 && meta.wmClass.empty()) {
                    meta.wmClass = line.substr(15);
                }
            }

            if (!meta.name.empty()) {
                std::string baseId = fname.substr(0, fname.size() - 8);
                desktopAppsMap_[toLower(baseId)] = meta;
                if (!meta.wmClass.empty()) {
                    desktopAppsMap_[toLower(meta.wmClass)] = meta;
                }
                if (!meta.name.empty()) {
                    desktopAppsMap_[toLower(meta.name)] = meta;
                }
            }
        }
        closedir(d);
    }
}

AppTracker::DesktopAppMeta AppTracker::findAppMeta(const std::string& appId) {
    std::string key = toLower(appId);
    auto it = desktopAppsMap_.find(key);
    if (it != desktopAppsMap_.end()) {
        return it->second;
    }
    // Try matching without hyphens or domain
    size_t lastDot = key.find_last_of('.');
    if (lastDot != std::string::npos && lastDot + 1 < key.size()) {
        std::string sub = key.substr(lastDot + 1);
        auto itSub = desktopAppsMap_.find(sub);
        if (itSub != desktopAppsMap_.end()) return itSub->second;
    }

    DesktopAppMeta fallback;
    fallback.name = appId;
    fallback.exec = appId;
    fallback.icon = appId;
    return fallback;
}

std::vector<RunningAppInfo> AppTracker::queryRunningWindows() {
    std::vector<RunningAppInfo> running;

    ensureNiriSocketEnv();

    // 1. Check Niri
    if (std::getenv("NIRI_SOCKET") != nullptr) {
        std::string jsonStr = runCommandCapture("niri msg --json windows 2>/dev/null");
        if (!jsonStr.empty()) {
            try {
                auto j = nlohmann::json::parse(jsonStr, nullptr, false);
                if (!j.is_discarded() && j.is_array()) {
                    for (const auto& w : j) {
                        RunningAppInfo info;
                        info.windowId = w.value("id", -1);
                        info.appId = w.value("app_id", "");
                        info.title = w.value("title", "");
                        info.pid = w.value("pid", 0);
                        info.isFocused = w.value("is_focused", false);

                        DesktopAppMeta meta = findAppMeta(info.appId);
                        info.displayName = !meta.name.empty() ? meta.name : info.appId;
                        info.iconName = !meta.icon.empty() ? meta.icon : info.appId;
                        info.exec = !meta.exec.empty() ? meta.exec : info.appId;

                        running.push_back(info);
                    }
                    return running;
                }
            } catch (...) {}
        }
    }

    // 2. Check Hyprland
    if (std::getenv("HYPRLAND_INSTANCE_SIGNATURE") != nullptr) {
        std::string jsonStr = runCommandCapture("hyprctl clients -j 2>/dev/null");
        if (!jsonStr.empty()) {
            try {
                auto j = nlohmann::json::parse(jsonStr, nullptr, false);
                if (!j.is_discarded() && j.is_array()) {
                    for (const auto& w : j) {
                        RunningAppInfo info;
                        info.windowId = 0;
                        info.appId = w.value("class", "");
                        info.title = w.value("title", "");
                        info.pid = w.value("pid", 0);
                        info.isFocused = (w.value("focusHistoryID", -1) == 0);

                        DesktopAppMeta meta = findAppMeta(info.appId);
                        info.displayName = !meta.name.empty() ? meta.name : info.appId;
                        info.iconName = !meta.icon.empty() ? meta.icon : info.appId;
                        info.exec = !meta.exec.empty() ? meta.exec : info.appId;

                        running.push_back(info);
                    }
                    return running;
                }
            } catch (...) {}
        }
    }

    // 3. Check Sway
    if (std::getenv("SWAYSOCK") != nullptr) {
        std::string jsonStr = runCommandCapture("swaymsg -t get_tree 2>/dev/null");
        // Sway tree parser can be added if running sway
    }

    return running;
}

bool AppTracker::refresh() {
    auto runningWindows = queryRunningWindows();

    bool stateChanged = false;
    std::string newActiveTitle = "Finder";
    bool anyFocused = false;

    // Reset running states on all items
    for (auto& item : items_) {
        item.isRunning = false;
        item.isFocused = false;
        item.windowId = -1;
    }

    // Match running windows to dock items
    std::vector<RunningAppInfo> unpinnedWindows;
    for (const auto& win : runningWindows) {
        if (win.isFocused) {
            newActiveTitle = win.displayName.empty() ? win.appId : win.displayName;
            anyFocused = true;
        }

        bool matched = false;
        std::string winAppLower = toLower(win.appId);
        for (auto& item : items_) {
            if (toLower(item.id) == winAppLower ||
                toLower(item.name) == winAppLower ||
                (!item.iconName.empty() && toLower(item.iconName) == toLower(win.iconName))) {
                item.isRunning = true;
                item.windowId = win.windowId;
                item.pid = win.pid;
                if (win.isFocused) item.isFocused = true;
                matched = true;
                break;
            }
        }
        if (!matched) {
            unpinnedWindows.push_back(win);
        }
    }

    // Remove unpinned items that are no longer running
    for (auto it = items_.begin(); it != items_.end();) {
        if (!it->isPinned && !it->isRunning) {
            it = items_.erase(it);
            stateChanged = true;
        } else {
            ++it;
        }
    }

    // Add newly opened unpinned windows
    for (const auto& win : unpinnedWindows) {
        // Prevent duplicate entries for same app
        bool exists = false;
        for (const auto& item : items_) {
            if (toLower(item.id) == toLower(win.appId)) {
                exists = true;
                break;
            }
        }
        if (exists) continue;

        DockItem item;
        item.id = win.appId;
        item.name = win.displayName;
        item.exec = win.exec;
        item.iconName = win.iconName;
        item.isPinned = false;
        item.isRunning = true;
        item.isFocused = win.isFocused;
        item.windowId = win.windowId;
        item.pid = win.pid;
        item.builtinVectorIdx = -1;

        // Insert before Trash (last item if trash exists)
        if (!items_.empty() && items_.back().id == "trash") {
            items_.insert(items_.end() - 1, item);
        } else {
            items_.push_back(item);
        }
        stateChanged = true;
    }

    if (activeAppTitle_ != newActiveTitle || hasFocusedWindow_ != anyFocused) {
        activeAppTitle_ = newActiveTitle;
        hasFocusedWindow_ = anyFocused;
        stateChanged = true;
    }

    return stateChanged;
}

void AppTracker::ensureDefaultDock() {
    items_.clear();

    // Default pinned items matching macOS Tahoe layout
    DockItem finder;
    finder.id = "finder";
    finder.name = "Finder";
    finder.exec = "thunar";
    finder.iconName = "system-file-manager";
    finder.isPinned = true;
    finder.builtinVectorIdx = 0;
    items_.push_back(finder);

    DockItem browser;
    browser.id = "browser";
    browser.name = "Safari";
    browser.exec = "brave";
    browser.iconName = "brave-desktop";
    browser.isPinned = true;
    browser.builtinVectorIdx = 2;
    items_.push_back(browser);

    DockItem term;
    term.id = "terminal";
    term.name = "Terminal";
    term.exec = "alacritty";
    term.iconName = "Alacritty";
    term.isPinned = true;
    term.builtinVectorIdx = 10;
    items_.push_back(term);

    DockItem settings;
    settings.id = "settings";
    settings.name = "System Settings";
    settings.exec = "cinnamon-settings";
    settings.iconName = "preferences-system";
    settings.isPinned = true;
    settings.builtinVectorIdx = 9;
    items_.push_back(settings);

    DockItem music;
    music.id = "music";
    music.name = "Music";
    music.exec = "";
    music.iconName = "music-app";
    music.isPinned = true;
    music.builtinVectorIdx = 8;
    items_.push_back(music);

    DockItem widgets;
    widgets.id = "widgets";
    widgets.name = "Widgets";
    widgets.exec = "";
    widgets.iconName = "view-grid";
    widgets.isPinned = true;
    widgets.builtinVectorIdx = 1;
    items_.push_back(widgets);

    DockItem tuner;
    tuner.id = "tuner";
    tuner.name = "Glass Tuner";
    tuner.exec = "";
    tuner.iconName = "preferences-color";
    tuner.isPinned = true;
    tuner.builtinVectorIdx = 10;
    items_.push_back(tuner);

    DockItem trash;
    trash.id = "trash";
    trash.name = "Trash";
    trash.exec = "thunar trash:///";
    trash.iconName = "user-trash";
    trash.isPinned = true;
    trash.builtinVectorIdx = 11;
    items_.push_back(trash);
}

void AppTracker::loadConfig() {
    items_.clear();

    std::ifstream in(configPath_);
    if (!in) {
        ensureDefaultDock();
        saveConfig();
        return;
    }

    try {
        nlohmann::json j;
        in >> j;
        if (j.is_array()) {
            for (const auto& itemJ : j) {
                DockItem item;
                item.id = itemJ.value("id", "");
                item.name = itemJ.value("name", "");
                item.exec = itemJ.value("exec", "");
                item.desktopFile = itemJ.value("desktopFile", "");
                item.iconName = itemJ.value("iconName", "");
                item.isPinned = itemJ.value("isPinned", true);
                item.builtinVectorIdx = itemJ.value("builtinVectorIdx", -1);
                items_.push_back(item);
            }
        }
    } catch (...) {
        ensureDefaultDock();
    }

    if (items_.empty()) {
        ensureDefaultDock();
        saveConfig();
    }
}

void AppTracker::saveConfig() {
    namespace fs = std::filesystem;
    try {
        fs::path p(configPath_);
        std::error_code ec;
        if (p.has_parent_path()) {
            fs::create_directories(p.parent_path(), ec);
        }
        if (ec) {
            configPath_ = "/tmp/mizzle_dock_apps.json";
        }

        nlohmann::json j = nlohmann::json::array();
        for (const auto& item : items_) {
            if (!item.isPinned) continue; // Only persist pinned items
            nlohmann::json obj;
            obj["id"] = item.id;
            obj["name"] = item.name;
            obj["exec"] = item.exec;
            obj["desktopFile"] = item.desktopFile;
            obj["iconName"] = item.iconName;
            obj["isPinned"] = true;
            obj["builtinVectorIdx"] = item.builtinVectorIdx;
            j.push_back(obj);
        }

        std::ofstream out(configPath_);
        if (out) {
            out << j.dump(2) << std::endl;
        }
    } catch (const std::exception& e) {
        // Silently fallback if needed
    }
}

void AppTracker::pinItem(size_t index) {
    if (index >= items_.size()) return;
    items_[index].isPinned = true;
    saveConfig();
}

void AppTracker::unpinItem(size_t index) {
    if (index >= items_.size()) return;
    items_[index].isPinned = false;
    if (!items_[index].isRunning) {
        items_.erase(items_.begin() + index);
    }
    saveConfig();
}

void AppTracker::togglePin(size_t index) {
    if (index >= items_.size()) return;
    if (items_[index].isPinned) {
        unpinItem(index);
    } else {
        pinItem(index);
    }
}

void AppTracker::closeItem(size_t index) {
    if (index >= items_.size()) return;
    auto& item = items_[index];
    if (!item.isRunning) return;

    if (item.windowId >= 0 && std::getenv("NIRI_SOCKET") != nullptr) {
        std::string cmd = "niri msg action close-window";
        // Also focus it first or send SIGTERM to pid
        if (item.pid > 0) {
            kill(item.pid, SIGTERM);
        } else {
            runCommandCapture(cmd);
        }
    } else if (item.pid > 0) {
        kill(item.pid, SIGTERM);
    }
    item.isRunning = false;
}

void AppTracker::activateItem(size_t index) {
    if (index >= items_.size()) return;
    auto& item = items_[index];

    if (item.isRunning && item.windowId >= 0 && std::getenv("NIRI_SOCKET") != nullptr) {
        std::string cmd = "niri msg action focus-window --id " + std::to_string(item.windowId);
        runCommandCapture(cmd);
        return;
    }

    if (!item.exec.empty()) {
        std::string cmd = item.exec + " &";
        int res = system(cmd.c_str());
        (void)res;
    }
}

cairo_surface_t* AppTracker::getIconSurface(const std::string& iconName, int size) {
    if (iconName.empty()) return nullptr;

    std::string key = iconName + "@" + std::to_string(size);
    auto it = iconCache_.find(key);
    if (it != iconCache_.end()) {
        return it->second;
    }

    GdkDisplay* dpy = gdk_display_get_default();
    if (!dpy) return nullptr;
    GtkIconTheme* theme = gtk_icon_theme_get_for_display(dpy);
    if (!theme) return nullptr;

    std::vector<std::string> namesToTry = {
        iconName,
        toLower(iconName),
    };
    // Also try adding -desktop or desktop
    namesToTry.push_back(iconName + "-desktop");
    namesToTry.push_back(toLower(iconName) + "-desktop");

    GtkIconPaintable* paintable = nullptr;
    for (const auto& n : namesToTry) {
        paintable = gtk_icon_theme_lookup_icon(theme,
                                               n.c_str(),
                                               nullptr,
                                               size,
                                               1,
                                               GTK_TEXT_DIR_NONE,
                                               GTK_ICON_LOOKUP_FORCE_REGULAR);
        if (paintable) break;
    }

    cairo_surface_t* surface = nullptr;
    if (paintable) {
        GFile* f = gtk_icon_paintable_get_file(paintable);
        if (f) {
            char* path = g_file_get_path(f);
            if (path) {
                GError* err = nullptr;
                GdkPixbuf* pb = gdk_pixbuf_new_from_file_at_scale(path, size, size, TRUE, &err);
                if (pb) {
                    surface = createCairoSurfaceFromPixbuf(pb);
                    g_object_unref(pb);
                } else if (err) {
                    g_error_free(err);
                }
                g_free(path);
            }
        }
        g_object_unref(paintable);
    }

    // Direct path fallback
    if (!surface && !iconName.empty() && iconName[0] == '/') {
        GdkPixbuf* pb = gdk_pixbuf_new_from_file_at_scale(iconName.c_str(), size, size, TRUE, nullptr);
        if (pb) {
            surface = createCairoSurfaceFromPixbuf(pb);
            g_object_unref(pb);
        }
    }

    iconCache_[key] = surface;
    return surface;
}

} // namespace lg
