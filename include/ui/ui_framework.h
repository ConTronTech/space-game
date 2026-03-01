#pragma once
// ============================================================
// Modular UI Framework
// Immediate-mode OpenGL 2.1 + SDL2_ttf
// 
// Systems:
//   UIColors      — shared color palette
//   UIText/UIDraw — rendering primitives
//   UIElement     — polymorphic UI element (text, button, slider, toggle, bar, grid, list, separator)
//   UIPanel       — auto-layout container with navigation
//   UIWindow      — panel manager with dimming and status messages
//   UITabBar      — horizontal tab row, content swap per tab
//   UIPopup       — stackable warning/info/urgent popups
//   UIManager     — window stack, screen detection, input blocking, popup manager
// ============================================================

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <GL/gl.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <functional>
#include <algorithm>
#include <map>

// ============ COLORS ============
struct UIColor {
    float r, g, b, a;
    UIColor(float r=1,float g=1,float b=1,float a=1):r(r),g(g),b(b),a(a){}
    SDL_Color toSDL() const {
        return {(Uint8)(r*255),(Uint8)(g*255),(Uint8)(b*255),(Uint8)(a*255)};
    }
    UIColor withAlpha(float na) const { return {r,g,b,na}; }
};

namespace UIColors {
    inline UIColor bg        = {0.05f, 0.08f, 0.12f, 0.92f};
    inline UIColor bgDark    = {0.03f, 0.05f, 0.08f, 0.95f};
    inline UIColor border    = {0.2f, 0.6f, 0.4f, 0.7f};
    inline UIColor highlight = {0.0f, 1.0f, 0.55f, 1.0f};
    inline UIColor text      = {0.6f, 0.7f, 0.65f, 0.86f};
    inline UIColor textBright= {0.0f, 1.0f, 0.55f, 1.0f};
    inline UIColor textDim   = {0.4f, 0.45f, 0.42f, 0.7f};
    inline UIColor danger    = {1.0f, 0.3f, 0.3f, 1.0f};
    inline UIColor warning   = {1.0f, 0.8f, 0.2f, 1.0f};
    inline UIColor info      = {0.3f, 0.8f, 1.0f, 1.0f};
    inline UIColor success   = {0.0f, 1.0f, 0.55f, 1.0f};
    inline UIColor dimBg     = {0.0f, 0.0f, 0.0f, 0.7f};
    inline UIColor slotBg    = {0.08f, 0.10f, 0.14f, 0.7f};
    inline UIColor slotBorder= {0.2f, 0.3f, 0.25f, 0.5f};
    inline UIColor separator = {0.2f, 0.5f, 0.3f, 0.5f};
    inline UIColor tabActive = {0.1f, 0.2f, 0.15f, 0.95f};
    inline UIColor tabInactive={0.05f, 0.08f, 0.1f, 0.8f};
}

// ============ ANCHOR ============
enum UIAnchor {
    ANCHOR_CENTER,
    ANCHOR_TOP_LEFT,
    ANCHOR_TOP_RIGHT,
    ANCHOR_BOTTOM_LEFT,
    ANCHOR_BOTTOM_RIGHT,
    ANCHOR_TOP_CENTER,
    ANCHOR_BOTTOM_CENTER,
    ANCHOR_LEFT_CENTER,
    ANCHOR_RIGHT_CENTER
};

// ============ LAYOUT ============
enum UILayout { LAYOUT_VERTICAL, LAYOUT_HORIZONTAL, LAYOUT_NONE };

// ============ INPUT MODE ============
enum UIInputMode {
    INPUT_BLOCKING,    // blocks game input when open
    INPUT_OVERLAY      // game input still active (e.g. quick action bar)
};

// ============ SCREEN SCALE ============
namespace UIScreen {
    enum ScaleBracket { SCALE_720, SCALE_1080, SCALE_1440, SCALE_4K };

    inline ScaleBracket getBracket(int screenH) {
        if (screenH >= 2160) return SCALE_4K;
        if (screenH >= 1440) return SCALE_1440;
        if (screenH >= 1080) return SCALE_1080;
        return SCALE_720;
    }

    inline float getScale(int screenH) {
        switch (getBracket(screenH)) {
            case SCALE_4K:   return 2.0f;
            case SCALE_1440: return 1.5f;
            case SCALE_1080: return 1.0f;
            case SCALE_720:  return 0.85f;
        }
        return 1.0f;
    }
}

// ============ TEXT RENDERER ============
namespace UIText {
    inline void render(TTF_Font* font, const char* text, float x, float y,
                       UIColor color, bool centered = false) {
        if (!font || !text || !text[0]) return;
        SDL_Surface* surf = TTF_RenderText_Blended(font, text, color.toSDL());
        if (!surf) return;
        SDL_Surface* rgba = SDL_ConvertSurfaceFormat(surf, SDL_PIXELFORMAT_ABGR8888, 0);
        SDL_FreeSurface(surf);
        if (!rgba) return;
        GLuint tex; glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, rgba->w, rgba->h, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
        float w = (float)rgba->w, h = (float)rgba->h;
        SDL_FreeSurface(rgba);
        float dx = centered ? x - w/2.0f : x;
        glEnable(GL_TEXTURE_2D);
        glColor4f(1,1,1,1);
        glBegin(GL_QUADS);
        glTexCoord2f(0,0); glVertex2f(dx, y);
        glTexCoord2f(1,0); glVertex2f(dx+w, y);
        glTexCoord2f(1,1); glVertex2f(dx+w, y-h);
        glTexCoord2f(0,1); glVertex2f(dx, y-h);
        glEnd();
        glDisable(GL_TEXTURE_2D);
        glDeleteTextures(1, &tex);
    }

    inline void measure(TTF_Font* font, const char* text, int& w, int& h) {
        if (!font || !text || !text[0]) { w=0; h=0; return; }
        TTF_SizeText(font, text, &w, &h);
    }
}

// ============ DRAW HELPERS ============
namespace UIDraw {
    inline void quad(float x, float y, float w, float h) {
        glBegin(GL_QUADS);
        glVertex2f(x,y); glVertex2f(x+w,y); glVertex2f(x+w,y+h); glVertex2f(x,y+h);
        glEnd();
    }

    inline void border(float x, float y, float w, float h, float lineW = 1.0f) {
        glLineWidth(lineW);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x,y); glVertex2f(x+w,y); glVertex2f(x+w,y+h); glVertex2f(x,y+h);
        glEnd();
    }

    inline void hline(float x, float y, float w, float lineW = 1.0f) {
        glLineWidth(lineW);
        glBegin(GL_LINES);
        glVertex2f(x, y); glVertex2f(x+w, y);
        glEnd();
    }

    inline void vline(float x, float y, float h, float lineW = 1.0f) {
        glLineWidth(lineW);
        glBegin(GL_LINES);
        glVertex2f(x, y); glVertex2f(x, y+h);
        glEnd();
    }

    inline void dimScreen(int screenW, int screenH) {
        glColor4f(UIColors::dimBg.r, UIColors::dimBg.g, UIColors::dimBg.b, UIColors::dimBg.a);
        quad(0, 0, (float)screenW, (float)screenH);
    }

    inline void begin2D(int screenW, int screenH) {
        glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
        glOrtho(0, screenW, 0, screenH, -1, 1);
        glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
        glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    inline void end2D() {
        glEnable(GL_DEPTH_TEST);
        glMatrixMode(GL_PROJECTION); glPopMatrix();
        glMatrixMode(GL_MODELVIEW); glPopMatrix();
    }
}

// ============ UI ELEMENT TYPES ============
enum UIElementType {
    UI_TEXT,
    UI_BUTTON,
    UI_SLIDER,
    UI_TOGGLE,
    UI_BAR,
    UI_GRID,
    UI_LIST,
    UI_SEPARATOR,
    UI_SPACER,
    UI_CUSTOM      // custom draw callback — for complex/unique content
};

// ============ GRID SLOT ============
struct UIGridSlot {
    std::string label;
    std::string subLabel;    // second line (count, etc.)
    UIColor color = UIColors::text;
    UIColor bgColor = UIColors::slotBg;
    bool empty = true;
    int userData = -1;       // app-specific data (item type, ore type, etc.)
};

// ============ UI ELEMENT ============
struct UIElement {
    UIElementType type = UI_TEXT;
    std::string label;
    UIColor color = UIColors::text;
    bool selectable = false;
    bool selected = false;
    bool enabled = true;
    float height = 36.0f;
    float width = 0;        // 0 = auto (fill parent)
    float padding = 4.0f;

    // Callback
    std::function<void()> onClick;

    // Dynamic text (evaluated each frame)
    std::function<std::string()> dynamicText;

    // Slider data
    float sliderVal = 0;
    float sliderMin = 0;
    float sliderMax = 100;
    float sliderStep = 1;
    std::function<void(float)> onSliderChange;
    std::function<std::string(float)> sliderFormat;

    // Toggle data
    bool toggleVal = false;
    std::function<void(bool)> onToggleChange;

    // Bar data
    float barValue = 0;
    float barMax = 1;
    UIColor barColor = UIColors::highlight;
    std::function<float()> barDynamic;  // dynamic bar value

    // Grid data
    int gridCols = 4;
    int gridRows = 2;
    float gridSlotSize = 48;
    int gridSelCol = 0, gridSelRow = 0;
    std::vector<UIGridSlot> gridSlots;
    std::function<void(int col, int row, const UIGridSlot&)> onGridSelect;

    // Custom draw callback (for UI_CUSTOM)
    // Args: x, y (top-left), w, h (content area), fontSmall, fontMed, focused (show selection?)
    std::function<void(float, float, float, float, TTF_Font*, TTF_Font*, bool)> customDraw;
    // Custom navigate (for UI_CUSTOM) — dir: -1=up, 1=down, horiz: -1=left, 1=right
    // Returns true if handled, false if at boundary (cursor should exit content)
    std::function<bool(int dir, int horiz)> customNavigate;
    // Custom confirm (for UI_CUSTOM)
    std::function<void()> customConfirm;

    // List data
    std::vector<std::string> listItems;
    int listIdx = 0;
    std::function<void(int, const std::string&)> onListSelect;
    int listVisibleCount = 6;
    int listScrollOffset = 0;

    // ============ STATIC CONSTRUCTORS ============

    static UIElement Text(const std::string& label, UIColor col = UIColors::text) {
        UIElement e; e.type = UI_TEXT; e.label = label; e.color = col;
        e.height = 24; return e;
    }

    static UIElement DynamicText(std::function<std::string()> fn, UIColor col = UIColors::text) {
        UIElement e; e.type = UI_TEXT; e.dynamicText = fn; e.color = col;
        e.height = 24; return e;
    }

    static UIElement Button(const std::string& label, std::function<void()> cb,
                            UIColor col = UIColors::text) {
        UIElement e; e.type = UI_BUTTON; e.label = label; e.onClick = cb;
        e.color = col; e.selectable = true; e.height = 36; return e;
    }

    static UIElement Slider(const std::string& label, float val, float mn, float mx,
                            float step, std::function<void(float)> cb,
                            std::function<std::string(float)> fmt = nullptr) {
        UIElement e; e.type = UI_SLIDER; e.label = label; e.selectable = true;
        e.sliderVal = val; e.sliderMin = mn; e.sliderMax = mx; e.sliderStep = step;
        e.onSliderChange = cb; e.sliderFormat = fmt; e.height = 36; return e;
    }

    static UIElement Toggle(const std::string& label, bool val,
                            std::function<void(bool)> cb) {
        UIElement e; e.type = UI_TOGGLE; e.label = label; e.selectable = true;
        e.toggleVal = val; e.onToggleChange = cb; e.height = 36; return e;
    }

    static UIElement Bar(const std::string& label, float val, float mx,
                         UIColor col = UIColors::highlight) {
        UIElement e; e.type = UI_BAR; e.label = label; e.barValue = val;
        e.barMax = mx; e.barColor = col; e.height = 28; return e;
    }

    static UIElement DynamicBar(const std::string& label, std::function<float()> fn,
                                float mx, UIColor col = UIColors::highlight) {
        UIElement e; e.type = UI_BAR; e.label = label; e.barDynamic = fn;
        e.barMax = mx; e.barColor = col; e.height = 28; return e;
    }

    static UIElement Grid(int cols, int rows, float slotSize,
                          std::function<void(int, int, const UIGridSlot&)> cb = nullptr) {
        UIElement e; e.type = UI_GRID; e.selectable = true;
        e.gridCols = cols; e.gridRows = rows; e.gridSlotSize = slotSize;
        e.onGridSelect = cb;
        e.gridSlots.resize(cols * rows);
        e.height = rows * (slotSize + 4) + 4;
        return e;
    }

    static UIElement List(const std::vector<std::string>& items, int selected,
                          std::function<void(int, const std::string&)> cb,
                          int visibleCount = 6) {
        UIElement e; e.type = UI_LIST; e.selectable = true;
        e.listItems = items; e.listIdx = selected; e.onListSelect = cb;
        e.listVisibleCount = visibleCount;
        e.height = visibleCount * 32.0f + 8.0f;
        return e;
    }

    static UIElement Sep() {
        UIElement e; e.type = UI_SEPARATOR; e.height = 12; return e;
    }

    static UIElement Spacer(float h = 8) {
        UIElement e; e.type = UI_SPACER; e.height = h; return e;
    }

    static UIElement Custom(float h,
                            std::function<void(float,float,float,float,TTF_Font*,TTF_Font*,bool)> drawFn,
                            std::function<bool(int,int)> navFn = nullptr,
                            std::function<void()> confirmFn = nullptr) {
        UIElement e; e.type = UI_CUSTOM; e.selectable = (navFn != nullptr);
        e.height = h; e.customDraw = drawFn; e.customNavigate = navFn;
        e.customConfirm = confirmFn; return e;
    }
};

// ============ UI PANEL ============
struct UIPanel {
    std::string title;
    UIAnchor anchor = ANCHOR_CENTER;
    UILayout layout = LAYOUT_VERTICAL;
    UIInputMode inputMode = INPUT_BLOCKING;
    float minWidth = 200;
    float maxWidth = 500;
    float padding = 16;
    float spacing = 4;
    float offsetX = 0, offsetY = 0;  // pixel offset from anchor
    float fixedWidth = 0;   // if > 0, override calcSize width
    float fixedHeight = 0;  // if > 0, override calcSize height
    bool showBorder = true;
    bool showTitle = true;
    bool dimBackground = true;
    UIColor bgColor = UIColors::bg;
    UIColor borderColor = UIColors::border;
    UIColor titleColor = UIColors::textBright;

    std::vector<UIElement> elements;
    int selectedIdx = 0;
    bool active = false;

    // Navigation — vertical movement through elements
    // Returns true if handled, false if at boundary (cursor wants to exit)
    bool navigate(int dir) {
        if (elements.empty()) return false;

        // If selected element is a list, handle internal scroll first
        if (selectedIdx >= 0 && selectedIdx < (int)elements.size()) {
            UIElement& sel = elements[selectedIdx];
            if (sel.type == UI_LIST) {
                int newIdx = sel.listIdx + dir;
                if (newIdx >= 0 && newIdx < (int)sel.listItems.size()) {
                    sel.listIdx = newIdx;
                    if (sel.listIdx < sel.listScrollOffset)
                        sel.listScrollOffset = sel.listIdx;
                    if (sel.listIdx >= sel.listScrollOffset + sel.listVisibleCount)
                        sel.listScrollOffset = sel.listIdx - sel.listVisibleCount + 1;
                    return true;
                }
                // At boundary of list — fall through
            }
            // If selected element is a grid, handle internal navigation
            if (sel.type == UI_GRID) {
                int newRow = sel.gridSelRow + dir;
                if (newRow >= 0 && newRow < sel.gridRows) {
                    sel.gridSelRow = newRow;
                    return true;
                }
                // At boundary of grid — fall through
            }
            // Custom element handles its own navigation — returns false if at boundary
            if (sel.type == UI_CUSTOM && sel.customNavigate) {
                if (sel.customNavigate(dir, 0)) return true;
                return false;  // custom element says it's at boundary
            }
        }

        // Move between elements
        int start = selectedIdx;
        do {
            selectedIdx += dir;
            if (selectedIdx < 0 || selectedIdx >= (int)elements.size()) {
                selectedIdx = start;  // don't wrap — signal boundary
                return false;
            }
            if (elements[selectedIdx].selectable && elements[selectedIdx].enabled)
                return true;
        } while (selectedIdx != start);
        return false;
    }

    // Horizontal adjust — sliders, toggles, grid columns
    void adjust(int dir) {
        if (selectedIdx < 0 || selectedIdx >= (int)elements.size()) return;
        UIElement& e = elements[selectedIdx];
        if (e.type == UI_SLIDER) {
            e.sliderVal += e.sliderStep * dir;
            if (e.sliderVal < e.sliderMin) e.sliderVal = e.sliderMin;
            if (e.sliderVal > e.sliderMax) e.sliderVal = e.sliderMax;
            if (e.onSliderChange) e.onSliderChange(e.sliderVal);
        } else if (e.type == UI_TOGGLE) {
            e.toggleVal = !e.toggleVal;
            if (e.onToggleChange) e.onToggleChange(e.toggleVal);
        } else if (e.type == UI_GRID) {
            int newCol = e.gridSelCol + dir;
            if (newCol >= 0 && newCol < e.gridCols)
                e.gridSelCol = newCol;
        } else if (e.type == UI_CUSTOM && e.customNavigate) {
            e.customNavigate(0, dir);
        }
    }

    // Confirm/select current element
    void confirm() {
        if (selectedIdx < 0 || selectedIdx >= (int)elements.size()) return;
        UIElement& e = elements[selectedIdx];
        if (!e.enabled) return;
        if (e.type == UI_BUTTON && e.onClick) e.onClick();
        else if (e.type == UI_TOGGLE) {
            e.toggleVal = !e.toggleVal;
            if (e.onToggleChange) e.onToggleChange(e.toggleVal);
        } else if (e.type == UI_LIST && e.onListSelect) {
            if (e.listIdx >= 0 && e.listIdx < (int)e.listItems.size())
                e.onListSelect(e.listIdx, e.listItems[e.listIdx]);
        } else if (e.type == UI_GRID && e.onGridSelect) {
            int idx = e.gridSelRow * e.gridCols + e.gridSelCol;
            if (idx >= 0 && idx < (int)e.gridSlots.size())
                e.onGridSelect(e.gridSelCol, e.gridSelRow, e.gridSlots[idx]);
        } else if (e.type == UI_CUSTOM && e.customConfirm) {
            e.customConfirm();
        }
    }

    // Select first selectable element
    void selectFirst() {
        selectedIdx = -1;
        for (int i = 0; i < (int)elements.size(); i++) {
            if (elements[i].selectable && elements[i].enabled) {
                selectedIdx = i;
                return;
            }
        }
    }

    // Calculate content size
    void calcSize(float& outW, float& outH) const {
        float contentW = minWidth;
        float contentH = 0;
        for (auto& e : elements) {
            contentH += e.height + spacing;
            // Grid width
            if (e.type == UI_GRID) {
                float gw = e.gridCols * (e.gridSlotSize + 4) + 4;
                if (gw > contentW) contentW = gw;
            }
            if (e.width > contentW) contentW = e.width;
        }
        if (!elements.empty()) contentH -= spacing;
        if (showTitle) contentH += 28;
        outW = (fixedWidth > 0) ? fixedWidth : std::min(contentW + padding * 2, maxWidth);
        outH = (fixedHeight > 0) ? fixedHeight : contentH + padding * 2;
    }

    // Calculate position from anchor + offset
    void calcPosition(int screenW, int screenH, float panelW, float panelH,
                      float& outX, float& outY) const {
        switch (anchor) {
            case ANCHOR_CENTER:       outX=(screenW-panelW)/2; outY=(screenH-panelH)/2; break;
            case ANCHOR_TOP_LEFT:     outX=20; outY=screenH-panelH-20; break;
            case ANCHOR_TOP_RIGHT:    outX=screenW-panelW-20; outY=screenH-panelH-20; break;
            case ANCHOR_BOTTOM_LEFT:  outX=20; outY=20; break;
            case ANCHOR_BOTTOM_RIGHT: outX=screenW-panelW-20; outY=20; break;
            case ANCHOR_TOP_CENTER:   outX=(screenW-panelW)/2; outY=screenH-panelH-20; break;
            case ANCHOR_BOTTOM_CENTER:outX=(screenW-panelW)/2; outY=20; break;
            case ANCHOR_LEFT_CENTER:  outX=20; outY=(screenH-panelH)/2; break;
            case ANCHOR_RIGHT_CENTER: outX=screenW-panelW-20; outY=(screenH-panelH)/2; break;
        }
        outX += offsetX;
        outY += offsetY;
    }

    void draw(int screenW, int screenH, TTF_Font* fontSmall, TTF_Font* fontMed) {
        float panelW, panelH;
        calcSize(panelW, panelH);
        float px, py;
        calcPosition(screenW, screenH, panelW, panelH, px, py);
        float contentW = panelW - padding * 2;

        // Background
        glColor4f(bgColor.r, bgColor.g, bgColor.b, bgColor.a);
        UIDraw::quad(px, py, panelW, panelH);

        if (showBorder) {
            glColor4f(borderColor.r, borderColor.g, borderColor.b, borderColor.a);
            UIDraw::border(px, py, panelW, panelH, 2.0f);
        }

        float cy = py + panelH - padding;

        // Title
        if (showTitle && !title.empty()) {
            UIText::render(fontMed, title.c_str(), px + panelW / 2, cy, titleColor, true);
            cy -= 28;
        }

        // Elements
        float elemX = px + padding;
        for (int i = 0; i < (int)elements.size(); i++) {
            UIElement& e = elements[i];
            bool isSel = active && (i == selectedIdx);

            switch (e.type) {
                case UI_TEXT: {
                    const char* txt = e.label.c_str();
                    std::string dynStr;
                    if (e.dynamicText) {
                        dynStr = e.dynamicText();
                        txt = dynStr.c_str();
                    }
                    UIText::render(fontSmall, txt, elemX, cy, e.color, false);
                } break;

                case UI_BUTTON:    drawButton(e, elemX, cy, contentW, isSel, fontSmall); break;
                case UI_SLIDER:    drawSlider(e, elemX, cy, contentW, isSel, fontSmall); break;
                case UI_TOGGLE:    drawToggle(e, elemX, cy, contentW, isSel, fontSmall); break;
                case UI_BAR:       drawBar(e, elemX, cy, contentW, fontSmall); break;
                case UI_GRID:      drawGrid(e, elemX, cy, contentW, isSel, fontSmall); break;
                case UI_LIST:      drawList(e, elemX, cy, contentW, isSel, fontSmall); break;
                case UI_SEPARATOR:
                    glColor4f(UIColors::separator.r, UIColors::separator.g,
                              UIColors::separator.b, UIColors::separator.a);
                    UIDraw::hline(elemX, cy - e.height / 2, contentW, 1.0f);
                    break;
                case UI_CUSTOM:
                    if (e.customDraw) e.customDraw(elemX, cy, contentW, e.height, fontSmall, fontMed, isSel);
                    break;
                case UI_SPACER: break;
            }
            cy -= e.height + spacing;
        }
    }

private:
    void drawButton(UIElement& e, float x, float y, float w, bool sel, TTF_Font* font) {
        float h = e.height;
        if (sel) {
            float pulse = 0.3f + 0.15f * sinf(SDL_GetTicks() * 0.006f);
            glColor4f(0.1f, pulse, 0.2f, 0.8f);
        } else {
            glColor4f(UIColors::slotBg.r, UIColors::slotBg.g, UIColors::slotBg.b, UIColors::slotBg.a);
        }
        UIDraw::quad(x, y - h, w, h);

        if (sel) {
            glColor4f(UIColors::highlight.r, UIColors::highlight.g, UIColors::highlight.b, 0.9f);
            UIDraw::border(x, y - h, w, h, 2.0f);
        } else {
            glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g, UIColors::slotBorder.b, UIColors::slotBorder.a);
            UIDraw::border(x, y - h, w, h, 1.0f);
        }

        UIColor tc = !e.enabled ? UIColors::textDim : (sel ? UIColors::textBright : e.color);
        if (sel) {
            char buf[256];
            snprintf(buf, sizeof(buf), "> %s", e.label.c_str());
            UIText::render(font, buf, x + 10, y - h/2 + 7, tc, false);
        } else {
            UIText::render(font, e.label.c_str(), x + 18, y - h/2 + 7, tc, false);
        }
    }

    void drawSlider(UIElement& e, float x, float y, float w, bool sel, TTF_Font* font) {
        float h = e.height;
        if (sel) {
            float pulse = 0.25f + 0.1f * sinf(SDL_GetTicks() * 0.006f);
            glColor4f(0.1f, pulse, 0.15f, 0.8f);
        } else {
            glColor4f(UIColors::slotBg.r, UIColors::slotBg.g, UIColors::slotBg.b, UIColors::slotBg.a);
        }
        UIDraw::quad(x, y - h, w, h);
        if (sel) {
            glColor4f(UIColors::highlight.r, UIColors::highlight.g, UIColors::highlight.b, 0.9f);
            UIDraw::border(x, y - h, w, h, 2.0f);
        }

        UIColor tc = sel ? UIColors::textBright : UIColors::text;
        UIText::render(font, e.label.c_str(), x + 10, y - h/2 + 7, tc, false);

        char valBuf[64];
        if (e.sliderFormat) {
            std::string s = e.sliderFormat(e.sliderVal);
            snprintf(valBuf, sizeof(valBuf), "< %s >", s.c_str());
        } else {
            snprintf(valBuf, sizeof(valBuf), "< %d >", (int)e.sliderVal);
        }
        UIColor vc = sel ? UIColors::highlight : UIColors::text;
        int tw, th;
        UIText::measure(font, valBuf, tw, th);
        UIText::render(font, valBuf, x + w - tw - 10, y - h/2 + 7, vc, false);
    }

    void drawToggle(UIElement& e, float x, float y, float w, bool sel, TTF_Font* font) {
        float h = e.height;
        if (sel) {
            float pulse = 0.25f + 0.1f * sinf(SDL_GetTicks() * 0.006f);
            glColor4f(0.1f, pulse, 0.15f, 0.8f);
        } else {
            glColor4f(UIColors::slotBg.r, UIColors::slotBg.g, UIColors::slotBg.b, UIColors::slotBg.a);
        }
        UIDraw::quad(x, y - h, w, h);
        if (sel) {
            glColor4f(UIColors::highlight.r, UIColors::highlight.g, UIColors::highlight.b, 0.9f);
            UIDraw::border(x, y - h, w, h, 2.0f);
        }

        UIColor tc = sel ? UIColors::textBright : UIColors::text;
        UIText::render(font, e.label.c_str(), x + 10, y - h/2 + 7, tc, false);

        const char* valStr = e.toggleVal ? "ON" : "OFF";
        UIColor vc = e.toggleVal ? UIColors::success : UIColors::textDim;
        char buf[64];
        snprintf(buf, sizeof(buf), "[ %s ]", valStr);
        int tw, th;
        UIText::measure(font, buf, tw, th);
        UIText::render(font, buf, x + w - tw - 10, y - h/2 + 7, vc, false);
    }

    void drawBar(UIElement& e, float x, float y, float w, TTF_Font* font) {
        float h = e.height;
        if (e.barDynamic) e.barValue = e.barDynamic();

        UIText::render(font, e.label.c_str(), x + 10, y - h/2 + 7, UIColors::text, false);

        float barX = x + w * 0.4f;
        float barW = w * 0.55f;
        float barH = 12;
        float barY = y - h/2 - barH/2;

        glColor4f(0.1f, 0.1f, 0.1f, 0.8f);
        UIDraw::quad(barX, barY, barW, barH);

        float fill = (e.barMax > 0) ? (e.barValue / e.barMax) : 0;
        if (fill > 1) fill = 1; if (fill < 0) fill = 0;
        glColor4f(e.barColor.r, e.barColor.g, e.barColor.b, e.barColor.a);
        UIDraw::quad(barX, barY, barW * fill, barH);

        glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g, UIColors::slotBorder.b, UIColors::slotBorder.a);
        UIDraw::border(barX, barY, barW, barH, 1.0f);
    }

    void drawGrid(UIElement& e, float x, float y, float w, bool sel, TTF_Font* font) {
        float slotS = e.gridSlotSize;
        float gap = 4;
        float totalW = e.gridCols * (slotS + gap) + gap;
        float startX = x + (w - totalW) / 2 + gap;

        for (int row = 0; row < e.gridRows; row++) {
            for (int col = 0; col < e.gridCols; col++) {
                int idx = row * e.gridCols + col;
                float sx = startX + col * (slotS + gap);
                float sy = y - row * (slotS + gap) - slotS;
                bool slotSel = sel && (col == e.gridSelCol && row == e.gridSelRow);

                UIGridSlot& slot = (idx < (int)e.gridSlots.size()) ?
                    e.gridSlots[idx] : e.gridSlots[0]; // safety

                if (slotSel) {
                    float pulse = 0.3f + 0.15f * sinf(SDL_GetTicks() * 0.006f);
                    glColor4f(0.1f, pulse, 0.2f, 0.8f);
                } else {
                    glColor4f(slot.bgColor.r, slot.bgColor.g, slot.bgColor.b, slot.bgColor.a);
                }
                UIDraw::quad(sx, sy, slotS, slotS);

                if (slotSel) {
                    glColor4f(UIColors::highlight.r, UIColors::highlight.g, UIColors::highlight.b, 0.9f);
                    UIDraw::border(sx, sy, slotS, slotS, 2.0f);
                } else {
                    glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g, UIColors::slotBorder.b, UIColors::slotBorder.a);
                    UIDraw::border(sx, sy, slotS, slotS, 1.0f);
                }

                if (!slot.empty && !slot.label.empty()) {
                    UIColor tc = slotSel ? UIColors::textBright : slot.color;
                    UIText::render(font, slot.label.c_str(), sx + slotS/2, sy + slotS/2 + 7, tc, true);
                    if (!slot.subLabel.empty()) {
                        UIText::render(font, slot.subLabel.c_str(), sx + slotS/2, sy + 12, UIColors::textDim, true);
                    }
                }
            }
        }
    }

    void drawList(UIElement& e, float x, float y, float w, bool sel, TTF_Font* font) {
        float itemH = 32;
        int vis = e.listVisibleCount;
        int total = (int)e.listItems.size();

        for (int v = 0; v < vis && (v + e.listScrollOffset) < total; v++) {
            int idx = v + e.listScrollOffset;
            float iy = y - v * itemH;
            bool itemSel = sel && (idx == e.listIdx);

            if (itemSel) {
                float pulse = 0.3f + 0.15f * sinf(SDL_GetTicks() * 0.006f);
                glColor4f(0.1f, pulse, 0.2f, 0.8f);
            } else {
                glColor4f(UIColors::slotBg.r, UIColors::slotBg.g, UIColors::slotBg.b, UIColors::slotBg.a);
            }
            UIDraw::quad(x, iy - itemH, w, itemH);

            if (itemSel) {
                glColor4f(UIColors::highlight.r, UIColors::highlight.g, UIColors::highlight.b, 0.9f);
                UIDraw::border(x, iy - itemH, w, itemH, 2.0f);
            } else {
                glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g, UIColors::slotBorder.b, UIColors::slotBorder.a);
                UIDraw::border(x, iy - itemH, w, itemH, 1.0f);
            }

            UIColor tc = itemSel ? UIColors::textBright : UIColors::text;
            if (itemSel) {
                char buf[256];
                snprintf(buf, sizeof(buf), "> %s", e.listItems[idx].c_str());
                UIText::render(font, buf, x + 10, iy - itemH/2 + 7, tc, false);
            } else {
                UIText::render(font, e.listItems[idx].c_str(), x + 18, iy - itemH/2 + 7, tc, false);
            }
        }

        // Scroll indicators
        if (e.listScrollOffset > 0)
            UIText::render(font, "^", x + w - 20, y + 2, UIColors::textDim, false);
        if (e.listScrollOffset + vis < total)
            UIText::render(font, "v", x + w - 20, y - vis * itemH + 10, UIColors::textDim, false);
    }
};

// ============ UI WINDOW ============
// Manages one or more panels, handles panel switching
struct UIWindow {
    bool open = false;
    std::vector<UIPanel> panels;
    int activePanelIdx = 0;
    float statusTimer = 0;
    char statusMsg[128] = "";
    UIColor statusColor = UIColors::success;

    void addPanel(UIPanel panel) { panels.push_back(std::move(panel)); }

    void show() {
        open = true;
        activePanelIdx = 0;
        if (!panels.empty()) {
            panels[0].active = true;
            panels[0].selectFirst();
        }
    }

    void hide() {
        open = false;
        for (auto& p : panels) p.active = false;
    }

    void toggle() { if (open) hide(); else show(); }

    void showStatus(const char* msg, UIColor col = UIColors::success, float duration = 2.0f) {
        snprintf(statusMsg, sizeof(statusMsg), "%s", msg);
        statusColor = col; statusTimer = duration;
    }

    void update(float dt) { if (statusTimer > 0) statusTimer -= dt; }

    void navigateUp()   { if (activePanelIdx < (int)panels.size()) panels[activePanelIdx].navigate(-1); }
    void navigateDown() { if (activePanelIdx < (int)panels.size()) panels[activePanelIdx].navigate(1); }
    void adjustLeft()   { if (activePanelIdx < (int)panels.size()) panels[activePanelIdx].adjust(-1); }
    void adjustRight()  { if (activePanelIdx < (int)panels.size()) panels[activePanelIdx].adjust(1); }
    void confirm()      { if (activePanelIdx < (int)panels.size()) panels[activePanelIdx].confirm(); }

    void switchPanel(int dir) {
        if (panels.size() <= 1) return;
        panels[activePanelIdx].active = false;
        activePanelIdx += dir;
        if (activePanelIdx < 0) activePanelIdx = (int)panels.size() - 1;
        if (activePanelIdx >= (int)panels.size()) activePanelIdx = 0;
        panels[activePanelIdx].active = true;
        panels[activePanelIdx].selectFirst();
    }

    bool dimBackground = true;  // dim game behind this window

    void draw(int screenW, int screenH, TTF_Font* fontSmall, TTF_Font* fontMed) {
        if (!open) return;

        UIDraw::begin2D(screenW, screenH);

        if (dimBackground) UIDraw::dimScreen(screenW, screenH);

        for (auto& p : panels) p.draw(screenW, screenH, fontSmall, fontMed);

        // Status message
        if (statusTimer > 0 && statusMsg[0]) {
            float alpha = statusTimer > 0.5f ? 1.0f : statusTimer / 0.5f;
            UIColor sc = statusColor.withAlpha(alpha);
            UIText::render(fontSmall, statusMsg, screenW / 2.0f, 40, sc, true);
        }

        UIDraw::end2D();
    }
};

// ============ UI TAB ============
struct UITab {
    std::string name;
    std::function<void(UIPanel& content)> buildContent;  // rebuilds panel content
    std::function<void(UIPanel& content, int action)> handleInput;  // custom input handler (optional)
};

// ============ UI TAB BAR ============
// Horizontal tab row with swappable content panel below
struct UITabBar {
    bool open = false;
    bool tabBarFocused = true;   // true = d-pad controls tab row, false = d-pad controls content
    std::vector<UITab> tabs;
    int activeTab = 0;
    UIPanel contentPanel;    // the content area below tabs
    UIInputMode inputMode = INPUT_BLOCKING;

    float tabBarHeight = 32;
    float tabPadding = 16;

    // Fixed dimensions — UI stays one size regardless of tab content
    float panelFixedW = 700;
    float panelFixedH = 550;

    void addTab(const std::string& name,
                std::function<void(UIPanel&)> build,
                std::function<void(UIPanel&, int)> input = nullptr) {
        UITab t;
        t.name = name;
        t.buildContent = build;
        t.handleInput = input;
        tabs.push_back(std::move(t));
    }

    void show() {
        open = true;
        activeTab = 0;
        tabBarFocused = true;
        rebuildContent();
    }

    void hide() { open = false; }
    void toggle() { if (open) hide(); else show(); }

    void switchTab(int dir) {
        if (tabs.empty()) return;
        activeTab += dir;
        if (activeTab < 0) activeTab = (int)tabs.size() - 1;
        if (activeTab >= (int)tabs.size()) activeTab = 0;
        rebuildContent();
    }

    void rebuildContent() {
        contentPanel = UIPanel();
        contentPanel.showTitle = false;
        contentPanel.anchor = ANCHOR_CENTER;
        contentPanel.fixedWidth = panelFixedW;
        contentPanel.fixedHeight = panelFixedH;
        contentPanel.minWidth = panelFixedW;
        contentPanel.maxWidth = panelFixedW;
        contentPanel.padding = 16;
        contentPanel.spacing = 4;
        contentPanel.offsetY = -(tabBarHeight / 2 + 4);
        contentPanel.active = !tabBarFocused;

        if (activeTab >= 0 && activeTab < (int)tabs.size() && tabs[activeTab].buildContent) {
            tabs[activeTab].buildContent(contentPanel);
        }

        // Clamp element heights to fit within fixed panel
        float availH = panelFixedH - contentPanel.padding * 2;
        for (auto& e : contentPanel.elements) {
            if (e.height > availH) e.height = availH;
        }

        if (!tabBarFocused) contentPanel.selectFirst();
    }

    // D-pad navigation — two-level focus: tab bar vs content
    void handleUp() {
        if (tabBarFocused) return;  // already at top level
        if (!contentPanel.navigate(-1)) {
            // At top boundary of content — move cursor to tab bar
            tabBarFocused = true;
            contentPanel.active = false;
        }
    }

    void handleDown() {
        if (tabBarFocused) {
            // Enter content
            tabBarFocused = false;
            contentPanel.active = true;
            contentPanel.selectFirst();
        } else {
            contentPanel.navigate(1);
        }
    }

    void handleLeft() {
        if (tabBarFocused) {
            switchTab(-1);
        } else {
            contentPanel.adjust(-1);
        }
    }

    void handleRight() {
        if (tabBarFocused) {
            switchTab(1);
        } else {
            contentPanel.adjust(1);
        }
    }

    void handleConfirm() {
        if (tabBarFocused) {
            // A on tab bar = enter content
            tabBarFocused = false;
            contentPanel.active = true;
            contentPanel.selectFirst();
        } else {
            contentPanel.confirm();
        }
    }

    // Returns true if handled (stayed in menu), false if should close menu
    bool handleBack() {
        if (!tabBarFocused) {
            // Go back to tab bar
            tabBarFocused = true;
            contentPanel.active = false;
            return true;
        }
        // Already on tab bar — caller should close menu
        return false;
    }

    bool dimBackground = true;

    void draw(int screenW, int screenH, TTF_Font* fontSmall, TTF_Font* fontMed) {
        if (!open || tabs.empty()) return;

        UIDraw::begin2D(screenW, screenH);
        if (dimBackground) UIDraw::dimScreen(screenW, screenH);

        // Calculate content panel size for positioning
        float contentW, contentH;
        contentPanel.calcSize(contentW, contentH);
        float cx, cy;
        contentPanel.calcPosition(screenW, screenH, contentW, contentH, cx, cy);

        // Tab bar sits on top of content panel
        float barY = cy + contentH;
        float barX = cx;
        float barW = contentW;

        // Tab bar background
        glColor4f(UIColors::bgDark.r, UIColors::bgDark.g, UIColors::bgDark.b, UIColors::bgDark.a);
        UIDraw::quad(barX, barY, barW, tabBarHeight);
        glColor4f(UIColors::border.r, UIColors::border.g, UIColors::border.b, UIColors::border.a);
        UIDraw::border(barX, barY, barW, tabBarHeight, 2.0f);

        // Draw tabs
        float tx = barX + 4;
        for (int i = 0; i < (int)tabs.size(); i++) {
            int tw, th;
            UIText::measure(fontSmall, tabs[i].name.c_str(), tw, th);
            float tabW = tw + tabPadding * 2;

            bool isActive = (i == activeTab);

            if (isActive) {
                if (tabBarFocused) {
                    // Pulsing highlight when tab bar has focus
                    float pulse = 0.15f + 0.1f * sinf(SDL_GetTicks() * 0.006f);
                    glColor4f(0.05f, pulse, 0.1f, 0.95f);
                } else {
                    glColor4f(UIColors::tabActive.r, UIColors::tabActive.g,
                              UIColors::tabActive.b, UIColors::tabActive.a);
                }
            } else {
                glColor4f(UIColors::tabInactive.r, UIColors::tabInactive.g,
                          UIColors::tabInactive.b, UIColors::tabInactive.a);
            }
            UIDraw::quad(tx, barY + 2, tabW, tabBarHeight - 4);

            if (isActive) {
                float highlightAlpha = tabBarFocused ? 1.0f : 0.5f;
                glColor4f(UIColors::highlight.r, UIColors::highlight.g, UIColors::highlight.b, highlightAlpha);
                // Bottom highlight bar
                UIDraw::quad(tx, barY + 2, tabW, 3);
                if (tabBarFocused) {
                    // Border around active tab when focused
                    glColor4f(UIColors::highlight.r, UIColors::highlight.g, UIColors::highlight.b, 0.9f);
                    UIDraw::border(tx, barY + 2, tabW, tabBarHeight - 4, 2.0f);
                }
            }

            UIColor tc = isActive ? (tabBarFocused ? UIColors::textBright : UIColors::text) : UIColors::textDim;
            UIText::render(fontSmall, tabs[i].name.c_str(), tx + tabW/2, barY + tabBarHeight/2 + 7, tc, true);

            tx += tabW + 2;
        }

        // Draw content panel
        contentPanel.draw(screenW, screenH, fontSmall, fontMed);

        UIDraw::end2D();
    }
};

// ============ POPUP PRIORITY ============
enum UIPopupPriority {
    POPUP_INFO,      // cyan, short fade
    POPUP_WARNING,   // yellow, medium fade
    POPUP_URGENT     // red, persistent until dismissed
};

// ============ UI POPUP ============
struct UIPopup {
    std::string message;
    UIPopupPriority priority = POPUP_INFO;
    float duration = 3.0f;   // total lifetime
    float timer = 0;         // time remaining
    bool dismissed = false;

    UIColor getColor() const {
        float alpha = 1.0f;
        if (priority != POPUP_URGENT && timer < 0.5f) alpha = timer / 0.5f;
        switch (priority) {
            case POPUP_INFO:    return UIColors::info.withAlpha(alpha);
            case POPUP_WARNING: return UIColors::warning.withAlpha(alpha);
            case POPUP_URGENT: {
                // Pulsing red
                float pulse = 0.7f + 0.3f * sinf(SDL_GetTicks() * 0.008f);
                return UIColor(1.0f, 0.2f, 0.2f, pulse);
            }
        }
        return UIColors::text;
    }
};

// ============ UI POPUP MANAGER ============
struct UIPopupManager {
    std::vector<UIPopup> popups;
    int maxVisible = 5;

    void push(const std::string& msg, UIPopupPriority priority, float duration = 0) {
        UIPopup p;
        p.message = msg;
        p.priority = priority;
        if (duration > 0) {
            p.duration = duration;
        } else {
            switch (priority) {
                case POPUP_INFO:    p.duration = 3.0f; break;
                case POPUP_WARNING: p.duration = 5.0f; break;
                case POPUP_URGENT:  p.duration = 999.0f; break; // stays until dismissed
            }
        }
        p.timer = p.duration;
        popups.push_back(std::move(p));
    }

    void dismiss(const std::string& msg) {
        for (auto& p : popups) {
            if (p.message == msg) p.dismissed = true;
        }
    }

    void dismissAll() {
        for (auto& p : popups) p.dismissed = true;
    }

    void update(float dt) {
        for (auto& p : popups) {
            if (!p.dismissed) p.timer -= dt;
        }
        // Remove expired/dismissed
        popups.erase(
            std::remove_if(popups.begin(), popups.end(),
                [](const UIPopup& p) { return p.dismissed || p.timer <= 0; }),
            popups.end()
        );
    }

    void draw(int screenW, int screenH, TTF_Font* font) {
        if (popups.empty()) return;

        // Top-left corner, stacking downward
        float x = 20;
        float y = screenH - 40;  // start near top
        int drawn = 0;
        for (int i = (int)popups.size() - 1; i >= 0 && drawn < maxVisible; i--) {
            UIPopup& p = popups[i];
            UIColor col = p.getColor();

            int tw, th;
            UIText::measure(font, p.message.c_str(), tw, th);
            float barW = tw + 24;
            float barH = th + 10;

            // Left-aligned background bar
            glColor4f(0.0f, 0.0f, 0.0f, col.a * 0.6f);
            UIDraw::quad(x, y - barH, barW, barH);

            // Left accent line (color-coded)
            glColor4f(col.r, col.g, col.b, col.a * 0.9f);
            UIDraw::quad(x, y - barH, 3, barH);

            // Border
            glColor4f(col.r, col.g, col.b, col.a * 0.3f);
            UIDraw::border(x, y - barH, barW, barH, 1.0f);

            // Text — left aligned with padding
            UIText::render(font, p.message.c_str(), x + 14, y - barH/2 + 7, col, false);

            y -= barH + 3;
            drawn++;
        }
    }
};

// ============ SUB-CONTENT REGISTRY ============
// Reusable content panels callable by name from any tab
struct UISubContent {
    std::string name;
    std::function<void(UIPanel& target, float x, float y, float w, float h)> draw;
    std::function<void(int action)> handleInput;
};

struct UISubContentRegistry {
    std::map<std::string, UISubContent> registry;

    void add(const std::string& name,
             std::function<void(UIPanel&, float, float, float, float)> drawFn,
             std::function<void(int)> inputFn = nullptr) {
        UISubContent sc;
        sc.name = name;
        sc.draw = drawFn;
        sc.handleInput = inputFn;
        registry[name] = std::move(sc);
    }

    bool has(const std::string& name) const {
        return registry.find(name) != registry.end();
    }

    UISubContent* get(const std::string& name) {
        auto it = registry.find(name);
        return (it != registry.end()) ? &it->second : nullptr;
    }
};

// ============ UI MANAGER ============
// Top-level manager: window stack, screen detection, popup overlay, input blocking
struct UIManager {
    std::vector<UIWindow*> windowStack;  // non-owning pointers, bottom to top
    UIPopupManager popups;
    UISubContentRegistry subContent;
    int screenW = 1280, screenH = 720;

    void updateScreenSize(int w, int h) { screenW = w; screenH = h; }

    // Push/pop windows onto the stack
    void pushWindow(UIWindow* w) {
        windowStack.push_back(w);
    }

    void popWindow() {
        if (!windowStack.empty()) {
            windowStack.back()->hide();
            windowStack.pop_back();
        }
    }

    void removeWindow(UIWindow* w) {
        windowStack.erase(
            std::remove(windowStack.begin(), windowStack.end(), w),
            windowStack.end());
    }

    // Is any blocking window open?
    bool isBlocking() const {
        for (auto* w : windowStack) {
            if (w->open) return true;
        }
        return false;
    }

    // Top window gets input
    UIWindow* topWindow() {
        for (int i = (int)windowStack.size() - 1; i >= 0; i--) {
            if (windowStack[i]->open) return windowStack[i];
        }
        return nullptr;
    }

    void update(float dt) {
        popups.update(dt);
        for (auto* w : windowStack) {
            if (w->open) w->update(dt);
        }
    }

    void draw(TTF_Font* fontSmall, TTF_Font* fontMed) {
        // Windows (bottom to top)
        for (auto* w : windowStack) {
            if (w->open) w->draw(screenW, screenH, fontSmall, fontMed);
        }
        // Popups always on top
        popups.draw(screenW, screenH, fontSmall);
    }

    // Convenience popup
    void popup(const std::string& msg, UIPopupPriority priority, float duration = 0) {
        popups.push(msg, priority, duration);
    }

    void dismissPopup(const std::string& msg) { popups.dismiss(msg); }
};
