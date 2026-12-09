#include <metrolist/UiComponents.hpp>

namespace metrolist {

bool UiComponents::card(
    const UiRect& bounds,
    UiColor fill,
    UiColor border
) noexcept {
    const bool background = renderer_.drawSolidRectDp(
        bounds.x, bounds.y, bounds.width, bounds.height,
        fill.r, fill.g, fill.b, fill.a
    );
    const float edge = 1.0f;
    const bool top = renderer_.drawSolidRectDp(
        bounds.x, bounds.y, bounds.width, edge,
        border.r, border.g, border.b, border.a
    );
    const bool bottom = renderer_.drawSolidRectDp(
        bounds.x, bounds.y + bounds.height - edge, bounds.width, edge,
        border.r, border.g, border.b, border.a
    );
    const bool left = renderer_.drawSolidRectDp(
        bounds.x, bounds.y, edge, bounds.height,
        border.r, border.g, border.b, border.a
    );
    const bool right = renderer_.drawSolidRectDp(
        bounds.x + bounds.width - edge, bounds.y, edge, bounds.height,
        border.r, border.g, border.b, border.a
    );
    return background && top && bottom && left && right;
}

bool UiComponents::label(
    float x,
    float y,
    float scale,
    const char* text,
    UiColor color
) noexcept {
    return renderer_.drawTextDp(
        x, y, scale, text,
        color.r, color.g, color.b, color.a
    );
}

bool UiComponents::button(
    const UiRect& bounds,
    const char* text,
    UiColor fill,
    UiColor textColor,
    UiColor outline
) noexcept {
    const bool background = renderer_.drawSolidRectDp(
        bounds.x, bounds.y, bounds.width, bounds.height,
        fill.r, fill.g, fill.b, fill.a
    );
    const float edge = 2.0f;
    renderer_.drawSolidRectDp(
        bounds.x, bounds.y, bounds.width, edge,
        outline.r, outline.g, outline.b, outline.a
    );
    renderer_.drawSolidRectDp(
        bounds.x, bounds.y + bounds.height - edge, bounds.width, edge,
        outline.r, outline.g, outline.b, outline.a
    );

    const float textScale = 2.0f;
    const float textWidth = renderer_.measureTextDp(text, textScale);
    const float textX = bounds.x + (bounds.width - textWidth) * 0.5f;
    const float textY = bounds.y + (bounds.height - 8.0f * textScale) * 0.5f;
    const bool textDrawn = renderer_.drawTextDp(
        textX, textY, textScale, text,
        textColor.r, textColor.g, textColor.b, textColor.a
    );
    return background && textDrawn;
}

bool UiComponents::image(
    const UiTextureRegion& texture,
    const UiRect& bounds
) noexcept {
    return renderer_.drawImageDp(
        texture, bounds.x, bounds.y, bounds.width, bounds.height
    );
}

bool UiComponents::trackRow(
    const UiRect& bounds,
    const UiTextureRegion& artwork,
    const char* title,
    const char* subtitle,
    bool selected
) noexcept {
    if (selected) {
        renderer_.drawSolidRectDp(
            bounds.x, bounds.y, bounds.width, bounds.height,
            0.16f, 0.19f, 0.24f, 1.0f
        );
    }

    const float artworkSize = bounds.height - 16.0f;
    const bool imageDrawn = renderer_.drawImageDp(
        artwork,
        bounds.x + 8.0f,
        bounds.y + 8.0f,
        artworkSize,
        artworkSize
    );

    const float textX = bounds.x + artworkSize + 22.0f;
    const float titleY = bounds.y + 20.0f;
    const bool titleDrawn = renderer_.drawTextDp(
        textX, titleY, 2.0f, title,
        0.94f, 0.95f, 0.97f, 1.0f
    );
    const bool subtitleDrawn = renderer_.drawTextDp(
        textX, titleY + 22.0f, 1.5f, subtitle,
        0.62f, 0.66f, 0.72f, 1.0f
    );
    return imageDrawn && titleDrawn && subtitleDrawn;
}

} // namespace metrolist
