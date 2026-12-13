#include "entities/ui_elements.h"

#include "core/ecs.h"
#include "data/ui.h"

#include <initializer_list>

namespace bloons {

bagel::Entity createButton(ButtonAction action, TowerKind towerKind, Vec2 center, float width, float height,
                           TextureId texture, DrawLayer layer)
{
    const bagel::Entity button = createDecoration(texture, center, width, height, layer);
    addComponent(button, Button{action, towerKind, width, height});
    return button;
}

bagel::Entity createDecoration(TextureId texture, Vec2 center, float width, float height, DrawLayer layer, int frame)
{
    const bagel::Entity decoration = createEntityChecked();
    addComponent(decoration, Position{center.x, center.y});
    Sprite sprite;
    sprite.texture = texture;
    sprite.frame = frame;
    sprite.width = width;
    sprite.height = height;
    sprite.layer = layer;
    addComponent(decoration, sprite);
    return decoration;
}

bagel::Entity createShopCard(TowerKind towerKind, Vec2 buttonCenter)
{
    const bagel::Entity card =
        createDecoration(TextureId::TowerCards, buttonCenter + Vec2{0.0f, SHOP_ICON_OFFSET_Y}, SHOP_CARD_WIDTH,
                         SHOP_CARD_HEIGHT, DrawLayer::PanelCards, static_cast<int>(towerKind));
    component<Sprite>(card).visible = false;
    addComponent(card, ShopCard{towerKind});
    return card;
}

namespace {

bagel::Entity createDialogDim()
{
    return createDecoration(TextureId::DialogDim, DIALOG_DIM_POSITION, PANEL_LEFT, static_cast<float>(LOGICAL_HEIGHT),
                            DrawLayer::DialogDim);
}

} // namespace

void createRestartDialog()
{
    const bagel::Entity dim = createDialogDim();
    const bagel::Entity box = createDecoration(TextureId::DialogRestart, DIALOG_POSITION, DIALOG_WIDTH,
                                               DIALOG_HEIGHT, DrawLayer::DialogBox);
    const bagel::Entity confirm =
        createButton(ButtonAction::Restart, TowerKind::DartMonkey, DIALOG_CONFIRM_POSITION,
                     DIALOG_BUTTON_WIDTH, DIALOG_BUTTON_HEIGHT, TextureId::DialogConfirmButton,
                     DrawLayer::DialogButtons);
    const bagel::Entity cancel =
        createButton(ButtonAction::CloseDialog, TowerKind::DartMonkey, DIALOG_CANCEL_POSITION,
                     DIALOG_BUTTON_WIDTH, DIALOG_BUTTON_HEIGHT, TextureId::DialogCancelButton,
                     DrawLayer::DialogButtons);
    for (const bagel::Entity element : {dim, box, confirm, cancel}) {
        addTag<DialogElement>(element);
    }
}

void createInstructionsDialog(InstructionsPage page)
{
    const bool howToPlay = page == InstructionsPage::HowToPlay;
    const bagel::Entity dim = createDialogDim();
    const bagel::Entity box =
        createDecoration(howToPlay ? TextureId::DialogInstructions : TextureId::DialogBloons, INSTRUCTIONS_POSITION,
                         INSTRUCTIONS_WIDTH, INSTRUCTIONS_HEIGHT, DrawLayer::DialogBox);
    const bagel::Entity play =
        createButton(ButtonAction::CloseDialog, TowerKind::DartMonkey, INSTRUCTIONS_PLAY_POSITION, DIALOG_BUTTON_WIDTH,
                     DIALOG_BUTTON_HEIGHT, TextureId::DialogPlayButton, DrawLayer::DialogButtons);
    const bagel::Entity switchPage =
        createButton(howToPlay ? ButtonAction::ShowBloonInfo : ButtonAction::ShowHowToPlay, TowerKind::DartMonkey,
                     howToPlay ? INSTRUCTIONS_NEXT_POSITION : INSTRUCTIONS_BACK_POSITION,
                     INSTRUCTIONS_PAGE_BUTTON_WIDTH, INSTRUCTIONS_PAGE_BUTTON_HEIGHT,
                     howToPlay ? TextureId::DialogNextButton : TextureId::DialogBackButton, DrawLayer::DialogButtons);
    for (const bagel::Entity element : {dim, box, play, switchPage}) {
        addTag<DialogElement>(element);
    }
}

} // namespace bloons
