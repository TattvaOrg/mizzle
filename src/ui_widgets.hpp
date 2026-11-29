#pragma once

#include "app_tracker.hpp"
#include "glass_renderer.hpp"

#include <cairo.h>
#include <cstdint>
#include <string>
#include <vector>

namespace lg {

struct Rgba {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    double a = 1.0;
};

enum class GlassPreset {
    Clear = 0,
    Frosted = 1,
    Smoked = 2,
    Aqua = 3,
};

enum class DockIconStyle {
    Default = 0,
    Dark = 1,
    ClearGlass = 2,
    TintedGlass = 3,
};

struct UiActions {
    bool requestExit = false;
    bool requestRecapture = false;
    bool requestToggleBackdropMode = false;
};

class LiquidGlassUi {
public:
    LiquidGlassUi();
    ~LiquidGlassUi();

    LiquidGlassUi(const LiquidGlassUi&) = delete;
    LiquidGlassUi& operator=(const LiquidGlassUi&) = delete;

    void setViewport(int width, int height, int scaleFactor = 1);
    void applyPreset(GlassPreset preset);
    GlassPreset currentPreset() const { return preset_; }
    DockIconStyle dockIconStyle() const { return dockStyle_; }

    const GlassMaterial& material() const { return material_; }
    GlassMaterial& materialMutable() { return material_; }

    void setBackdropModeLabel(int modeIndex, bool hasCapture); // 0=Live, 1=Lake Tahoe, 2=Optics Lab

    float clickPixelX() const { return clickX_ * static_cast<float>(scale_); }
    float clickPixelY() const { return clickY_ * static_cast<float>(scale_); }
    float clickAgeSec() const { return clickAgeSec_; }
    bool clickActive() const { return clickActive_; }
    bool isDragging() const { return dragTarget_ != DragTarget::None; }

    bool tick(float dtSec, float timeSec);

    void onPointerMove(float x, float y);
    void onPointerLeave();
    void onPointerDown(float x, float y, int button = 1);
    void onPointerUp(float x, float y, int button = 1);
    bool onKeyPressed(uint32_t keyval, uint32_t unicodeChar, bool ctrl);

    std::vector<GlassPanelSpec> collectGlassPanels() const;
    bool renderUiIfDirty(int& outWidth, int& outHeight, const uint8_t*& outBgra);
    UiActions consumeActions();

    AppTracker& appTracker() { return tracker_; }

private:
    struct Rect {
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;

        bool contains(float px, float py) const {
            return px >= x && px <= x + w && py >= y && py <= y + h;
        }
    };

    enum class DragTarget {
        None,
        Spotlight,
        ControlCenter,
        Widgets,
        FinderWindow,
        Tuner,
        AlertDialog,
        AboutDialog,
        BrightnessSlider,
        VolumeSlider,
        TunerRefraction,
        TunerDispersion,
        TunerFrost,
        TunerSpecular,
        TunerTint,
    };

    int width_ = 1360;
    int height_ = 820;
    int scale_ = 1;
    bool layoutInitialized_ = false;
    bool dirty_ = true;

    GlassPreset preset_ = GlassPreset::Clear;
    DockIconStyle dockStyle_ = DockIconStyle::Default;
    GlassMaterial material_{};
    int backdropMode_ = 0; // 0=Live Desktop, 1=Lake Tahoe, 2=Optics Lab
    bool hasDesktopCapture_ = false;

    // Desktop overlay component toggles
    bool showWidgets_ = true;
    bool showControlCenter_ = true;
    bool showSpotlight_ = true;
    bool showFinder_ = false;
    bool showAlert_ = false;
    bool showTuner_ = false;

    // macOS Tahoe Menu Bar dropdowns & dialogs
    bool showAppleMenu_ = false;
    int hoveredAppleMenuItem_ = -1;
    bool showAboutThisMac_ = false;
    float aboutDx_ = 0.0f, aboutDy_ = 0.0f;

    // Dock context menu state
    bool showDockMenu_ = false;
    int dockMenuTargetIdx_ = -1;
    int hoveredDockMenuItem_ = -1;

    // System status
    bool micActive_ = true;
    int batteryPercent_ = 100;
    bool batteryCharging_ = false;
    float appTrackerPollTimer_ = 0.0f;

    // Search
    bool spotlightFocused_ = false;
    std::string spotlightQuery_;

    // Control Center states
    bool wifiOn_ = true;
    bool btOn_ = true;
    bool airdropOn_ = false;
    bool focusOn_ = false;
    bool darkAppearance_ = false;
    bool musicPlaying_ = false;
    int trackIndex_ = 0;
    bool quickCircleState_[8]{};

    float brightness_ = 0.72f;
    float volume_ = 0.76f;

    float spotDx_ = 0.0f, spotDy_ = 0.0f;
    float ccDx_ = 0.0f, ccDy_ = 0.0f;
    float widDx_ = 0.0f, widDy_ = 0.0f;
    float findDx_ = 0.0f, findDy_ = 0.0f;
    float tunerDx_ = 0.0f, tunerDy_ = 0.0f;
    float alertDx_ = 0.0f, alertDy_ = 0.0f;

    float pointerX_ = -1000.0f;
    float pointerY_ = -1000.0f;
    bool pointerInside_ = false;
    DragTarget dragTarget_ = DragTarget::None;
    float dragStartX_ = 0.0f;
    float dragStartY_ = 0.0f;
    float dragBaseDx_ = 0.0f;
    float dragBaseDy_ = 0.0f;

    // Dock interactions
    AppTracker tracker_;
    int pressedDockIdx_ = -1;
    int bouncingDockIdx_ = -1;
    float dockBounceAge_ = 0.0f;
    float clickX_ = 0.0f;
    float clickY_ = 0.0f;
    float clickAgeSec_ = 0.0f;
    bool clickActive_ = false;
    int lastClockSecond_ = -1;

    UiActions pendingActions_{};

    cairo_surface_t* surface_ = nullptr;
    int surfW_ = 0;
    int surfH_ = 0;

    // Menu bar geometry & sub-rects
    Rect menuBarRect() const;
    Rect appleLogoRect() const;
    Rect micPillRect() const;
    Rect wifiStatusRect() const;
    Rect batteryStatusRect() const;
    Rect spotGlyphRect() const;
    Rect ccGlyphRect() const;
    Rect clockRect() const;

    // Menus & Modals
    Rect appleMenuRect() const;
    Rect aboutDialogRect() const;
    Rect dockMenuRect() const;

    // Spotlight geometry
    Rect spotlightRect() const;
    Rect spotlightResultsRect() const;

    // Control Center geometry
    Rect ccOrigin() const;
    Rect ccWifiRect() const;
    Rect ccBtCircleRect() const;
    Rect ccAirCircleRect() const;
    Rect ccMediaRect() const;
    Rect ccFocusPillRect() const;
    Rect ccStageCircleRect() const;
    Rect ccMirrorCircleRect() const;
    Rect ccSoundRect() const;
    Rect ccDisplayRect() const;
    Rect ccQuickCircleRect(int index) const; // 0..7 in 2 rows of 4
    Rect ccEditBtnRect() const;
    Rect ccBoundsRect() const;

    // Top-Left Widgets geometry
    Rect widOrigin() const;
    Rect widCalendarRect() const;
    Rect widPhotoRect() const;
    Rect widWorldRect() const;
    Rect widBoundsRect() const;

    // Windows geometry
    Rect finderRect() const;
    Rect alertRect() const;
    Rect tunerRect() const;
    Rect sliderRectInTuner(int index) const;

    // Dock geometry
    int dockItemCount() const;
    Rect dockRect() const;
    Rect dockIconRect(int index) const;

    void readBatteryInfo();
    void updateSliderFromPointer(DragTarget target, float px);
    void ensureSurface();
    void destroySurface();
    void redrawCairo();

    // Drawing routines
    void drawMenuBar(cairo_t* cr) const;
    void drawAppleMenu(cairo_t* cr) const;
    void drawAboutThisMac(cairo_t* cr) const;
    void drawDockMenu(cairo_t* cr) const;
    void drawSpotlight(cairo_t* cr) const;
    void drawControlCenter(cairo_t* cr) const;
    void drawWidgets(cairo_t* cr) const;
    void drawFinderWindow(cairo_t* cr) const;
    void drawAlertDialog(cairo_t* cr) const;
    void drawTuner(cairo_t* cr) const;
    void drawDock(cairo_t* cr) const;

    // Vector icon glyphs
    void drawAppleLogo(cairo_t* cr, float cx, float cy, float size, Rgba col) const;
    void drawControlCenterStackedGlyph(cairo_t* cr, float cx, float cy, float size, Rgba col) const;
    void drawMicPill(cairo_t* cr, float x, float y, float w, float h) const;
    void drawBatteryGlyph(cairo_t* cr, float x, float y, float w, float h, int percent, bool charging, Rgba col) const;

    // Click handlers for dropdowns/modals
    bool handleAppleMenuClick(float x, float y);
    bool handleDockMenuClick(float x, float y);
    bool handleAboutClick(float x, float y);
};

} // namespace lg
