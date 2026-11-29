#pragma once

#include <cairo.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gtk/gtk.h>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace lg {

struct DockItem {
    std::string id;            // Unique identifier (app_id or name)
    std::string name;          // User-facing display name (e.g. "Terminal", "Brave")
    std::string exec;          // Command to launch
    std::string desktopFile;   // Associated .desktop file path or name
    std::string iconName;      // Icon name in theme or file path
    bool isPinned = false;     // Pinned permanently by user
    bool isRunning = false;    // Currently has open window
    bool isFocused = false;    // Currently active/focused window
    int64_t windowId = -1;     // Window manager ID
    int pid = 0;               // Process ID
    int builtinVectorIdx = -1; // Built-in vector fallback index (0..11)
};

struct RunningAppInfo {
    int64_t windowId = -1;
    int pid = 0;
    std::string appId;
    std::string title;
    std::string displayName;
    std::string iconName;
    std::string exec;
    bool isFocused = false;
};

class AppTracker {
public:
    AppTracker();
    ~AppTracker();

    AppTracker(const AppTracker&) = delete;
    AppTracker& operator=(const AppTracker&) = delete;

    void init();
    bool refresh(); // Polls window manager; returns true if dock or focus state changed

    const std::vector<DockItem>& items() const { return items_; }
    const std::string& activeAppTitle() const { return activeAppTitle_; }
    bool isWindowFocused() const { return hasFocusedWindow_; }

    void pinItem(size_t index);
    void unpinItem(size_t index);
    void togglePin(size_t index);
    void closeItem(size_t index);
    void activateItem(size_t index);

    // Cairo icon surface provider with caching
    cairo_surface_t* getIconSurface(const std::string& iconName, int size = 48);

    void saveConfig();
    void loadConfig();

private:
    struct DesktopAppMeta {
        std::string name;
        std::string exec;
        std::string icon;
        std::string wmClass;
        std::string path;
    };

    void indexDesktopFiles();
    std::vector<RunningAppInfo> queryRunningWindows();
    DesktopAppMeta findAppMeta(const std::string& appId);
    void ensureDefaultDock();

    std::vector<DockItem> items_;
    std::string activeAppTitle_ = "Finder";
    bool hasFocusedWindow_ = false;

    std::unordered_map<std::string, DesktopAppMeta> desktopAppsMap_;
    std::unordered_map<std::string, cairo_surface_t*> iconCache_;

    std::string configPath_;
    float pollTimer_ = 0.0f;
};

} // namespace lg
