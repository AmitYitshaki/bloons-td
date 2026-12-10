#include "systems/render/hud_system.h"

#include "core/ecs.h"
#include "core/sdl_context.h"
#include "data/rounds.h"
#include "data/ui.h"
#include "systems/render/render_system.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace bloons {
namespace {

enum class Align { Left, Center };

// Draws `text` (characters of DIGIT_SHEET_CHARACTERS only) with the digits sheet.
void drawText(const SdlContext& sdl, const char* text, float x, float centerY, float height, Align align,
              unsigned int tintRgba)
{
    const TextureDefinition& sheet = textureDefinition(TextureId::Digits);
    const float width = height * static_cast<float>(sheet.frameWidth) / static_cast<float>(sheet.frameHeight);
    const float advance = width * 0.8f;   // glyphs overlap a little, like a tight font
    const auto length = static_cast<float>(std::strlen(text));
    float left = align == Align::Left ? x : x - advance * length / 2.0f;
    for (const char* character = text; *character != '\0'; ++character) {
        const char* found = std::strchr(DIGIT_SHEET_CHARACTERS, *character);
        if (found != nullptr && *found != '\0') {
            const int frame = static_cast<int>(found - DIGIT_SHEET_CHARACTERS);
            drawTextureFrame(sdl, static_cast<int>(TextureId::Digits), frame, left + width / 2.0f, centerY, width,
                             height, 0.0f, tintRgba);
        }
        left += advance;
    }
}

void drawBanner(const SdlContext& sdl, TextureId banner)
{
    drawTextureFrame(sdl, static_cast<int>(banner), 0, BANNER_POSITION.x, BANNER_POSITION.y, BANNER_WIDTH,
                     BANNER_HEIGHT, 0.0f, TINT_NONE);
}

} // namespace

void HudSystem::update(const SdlContext& sdl)
{
    static const bagel::Mask playerMask = maskOf<Wallet, Lives>();
    static const bagel::Mask levelMask = maskOf<RoundState>();
    static const bagel::Mask buttonMask = maskOf<Position, Button>();
    const std::optional<bagel::Entity> player = findFirstEntity(playerMask);
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    if (!player || !level) {
        return;
    }
    const int money = component<Wallet>(*player).money;
    const RoundState& roundState = component<RoundState>(*level);

    char text[32];
    std::snprintf(text, sizeof(text), "$%d", money);
    drawText(sdl, text, HUD_TEXT_X, HUD_MONEY_Y, HUD_DIGIT_HEIGHT, Align::Left, TINT_TEXT);
    std::snprintf(text, sizeof(text), "%d", component<Lives>(*player).lives);
    drawText(sdl, text, HUD_TEXT_X, HUD_LIVES_Y, HUD_DIGIT_HEIGHT, Align::Left, TINT_TEXT);
    // While Preparing, `round` is the next round to play; after the last one it equals ROUND_COUNT.
    const int shownRound = std::min(roundState.round + 1, ROUND_COUNT);
    std::snprintf(text, sizeof(text), "%d/%d", shownRound, ROUND_COUNT);
    drawText(sdl, text, HUD_TEXT_X, HUD_ROUND_Y, HUD_DIGIT_HEIGHT, Align::Left, TINT_TEXT);

    forEachEntity(buttonMask, [&](bagel::Entity entity) {
        const Button& button = component<Button>(entity);
        if (button.action != ButtonAction::BuyTower) {
            return;
        }
        const Position& position = component<Position>(entity);
        const int price = towerDefinition(button.towerKind).price;
        char priceText[16];
        std::snprintf(priceText, sizeof(priceText), "$%d", price);
        drawText(sdl, priceText, position.x, position.y + SHOP_PRICE_OFFSET_Y, SHOP_PRICE_DIGIT_HEIGHT, Align::Center,
                 money >= price ? TINT_TEXT : TINT_TEXT_UNAFFORDABLE);
    });

    if (roundState.phase == Phase::Won) {
        drawBanner(sdl, TextureId::BannerVictory);
    } else if (roundState.phase == Phase::Lost) {
        drawBanner(sdl, TextureId::BannerDefeat);
    }
}

} // namespace bloons
