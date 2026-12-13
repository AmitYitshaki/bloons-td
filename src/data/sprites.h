// Texture table: every image the game loads, with its sprite-sheet layout. Files live under
// assets/ and follow docs/assets-guide.md (names, sizes and frame counts must match).
#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace bloons {

enum class TextureId : std::uint8_t {
    Map,
    Panel,
    ShopButton,
    StartButton,
    RestartButton,
    IconCoin,
    IconHeart,
    IconRound,
    RangeRing,
    BannerVictory,
    BannerDefeat,
    Digits,
    Bloon,
    TowerDartMonkey,
    TowerDartMonkeyFast,
    TowerBombCannon,
    TowerBombCannonFast,
    TowerMonkeyBoat,
    TowerMonkeyBoatFast,
    TowerCannonBoat,
    TowerCannonBoatFast,
    Dart,
    Bomb,
    EffectPop,
    EffectExplosion,
    RestartIcon,
    DialogDim,
    DialogRestart,
    DialogConfirmButton,
    DialogCancelButton,
    TowerCards,
    HelpIcon,
    DialogInstructions,
    DialogBloons,
    DialogPlayButton,
    DialogNextButton,
    DialogBackButton,
    Count
};

struct TextureDefinition {
    const char* file;   // path relative to the assets folder
    int frameCount;     // frames in one horizontal row (1 for a single image)
    int frameWidth;     // pixels
    int frameHeight;    // pixels
};

constexpr TextureDefinition TEXTURES[] = {
    /* Map                 */ {"maps/map_meadow.png", 1, 1440, 1080},
    /* Panel               */ {"ui/ui_panel.png", 1, 480, 1080},
    /* ShopButton          */ {"ui/ui_shop_button.png", 1, 210, 185},
    /* StartButton         */ {"ui/ui_start_sheet.png", 2, 180, 76},
    /* RestartButton       */ {"ui/ui_restart_sheet.png", 2, 300, 96},
    /* IconCoin            */ {"ui/ui_icon_coin.png", 1, 48, 48},
    /* IconHeart           */ {"ui/ui_icon_heart.png", 1, 48, 48},
    /* IconRound           */ {"ui/ui_icon_round.png", 1, 48, 48},
    /* RangeRing           */ {"ui/ui_range_ring.png", 1, 512, 512},
    /* BannerVictory       */ {"ui/ui_banner_victory.png", 1, 900, 300},
    /* BannerDefeat        */ {"ui/ui_banner_defeat.png", 1, 900, 300},
    /* Digits              */ {"fonts/font_digits_sheet.png", 12, 48, 64},
    /* Bloon               */ {"sprites/bloon_base.png", 1, 72, 72},
    /* TowerDartMonkey     */ {"sprites/tower_dart_monkey_sheet.png", 4, 112, 112},
    /* TowerDartMonkeyFast */ {"sprites/tower_dart_monkey_fast_sheet.png", 4, 112, 112},
    /* TowerBombCannon     */ {"sprites/tower_bomb_cannon_sheet.png", 4, 112, 112},
    /* TowerBombCannonFast */ {"sprites/tower_bomb_cannon_fast_sheet.png", 4, 112, 112},
    /* TowerMonkeyBoat     */ {"sprites/tower_monkey_boat_sheet.png", 4, 112, 112},
    /* TowerMonkeyBoatFast */ {"sprites/tower_monkey_boat_fast_sheet.png", 4, 112, 112},
    /* TowerCannonBoat     */ {"sprites/tower_cannon_boat_sheet.png", 4, 112, 112},
    /* TowerCannonBoatFast */ {"sprites/tower_cannon_boat_fast_sheet.png", 4, 112, 112},
    /* Dart                */ {"sprites/projectile_dart.png", 1, 24, 72},
    /* Bomb                */ {"sprites/projectile_bomb.png", 1, 48, 48},
    /* EffectPop           */ {"sprites/fx_pop_sheet.png", 6, 144, 144},
    /* EffectExplosion     */ {"sprites/fx_explosion_sheet.png", 6, 224, 224},
    /* RestartIcon         */ {"ui/ui_restart_icon.png", 1, 80, 80},
    /* DialogDim           */ {"ui/ui_dialog_dim.png", 1, 16, 16},
    /* DialogRestart       */ {"ui/ui_dialog_restart.png", 1, 760, 380},
    /* DialogConfirmButton */ {"ui/ui_dialog_confirm.png", 1, 240, 90},
    /* DialogCancelButton  */ {"ui/ui_dialog_cancel.png", 1, 240, 90},
    /* TowerCards          */ {"ui/ui_tower_cards_sheet.png", 8, 198, 128},  // frame = TowerKind
    /* HelpIcon            */ {"ui/ui_help_icon.png", 1, 80, 80},
    /* DialogInstructions  */ {"ui/ui_dialog_instructions.png", 1, 900, 780},
    /* DialogBloons        */ {"ui/ui_dialog_bloons.png", 1, 900, 780},
    /* DialogPlayButton    */ {"ui/ui_dialog_play.png", 1, 240, 90},
    /* DialogNextButton    */ {"ui/ui_dialog_next.png", 1, 200, 80},
    /* DialogBackButton    */ {"ui/ui_dialog_back.png", 1, 200, 80},
};
static_assert(std::size(TEXTURES) == static_cast<std::size_t>(TextureId::Count), "one row per TextureId");

constexpr const TextureDefinition& textureDefinition(TextureId texture)
{
    return TEXTURES[static_cast<int>(texture)];
}

// Characters of the digits sprite sheet, in frame order.
constexpr char DIGIT_SHEET_CHARACTERS[] = "0123456789/$";

} // namespace bloons
