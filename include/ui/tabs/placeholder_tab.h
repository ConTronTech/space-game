#pragma once
// Placeholder tab -- "NOT YET IMPLEMENTED" template
// Drop-in for any future tab that hasn't been built yet

#include "../ui_framework.h"

struct PlaceholderTab {
    std::string tabName = "???";

    void build(UIPanel& panel) {
        panel.minWidth = 300;
        panel.maxWidth = 700;

        panel.elements.push_back(UIElement::Custom(200,
            [this](float x, float y, float w, float h, TTF_Font* fs, TTF_Font* fm, bool focused) {
                // Centered "NOT YET IMPLEMENTED" text
                UIText::render(fm, tabName.c_str(), x + w / 2, y - h / 2 + 30,
                               UIColors::textDim, true);
                UIText::render(fs, "NOT YET IMPLEMENTED", x + w / 2, y - h / 2,
                               UIColors::textDim, true);

                // Decorative border box
                float bw = 250, bh = 60;
                float bx = x + (w - bw) / 2;
                float by = y - h / 2 - bh / 2 + 10;
                glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g,
                          UIColors::slotBorder.b, UIColors::slotBorder.a);
                UIDraw::border(bx, by, bw, bh, 1.0f);
            },
            nullptr, nullptr
        ));
    }
};
