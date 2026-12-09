#pragma once

#include <metrolist/UiRenderer.hpp>

namespace metrolist {

struct UiRect {
    float x;
    float y;
    float width;
    float height;
};

struct UiColor {
    float r;
    float g;
    float b;
    float a;
};

class UiComponents final {
public:
    explicit UiComponents(UiRenderer& renderer) noexcept : renderer_(renderer) {}

    bool card(const UiRect& bounds, UiColor fill, UiColor border) noexcept;
    bool label(
        float x,
        float y,
        float scale,
        const char* text,
        UiColor color
    ) noexcept;
    bool button(
        const UiRect& bounds,
        const char* text,
        UiColor fill,
        UiColor textColor,
        UiColor outline
    ) noexcept;
    bool image(
        const UiTextureRegion& texture,
        const UiRect& bounds
    ) noexcept;
    bool trackRow(
        const UiRect& bounds,
        const UiTextureRegion& artwork,
        const char* title,
        const char* subtitle,
        bool selected
    ) noexcept;

private:
    UiRenderer& renderer_;
};

} // namespace metrolist
