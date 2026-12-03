#include <alphalaneous.editortab_api/API.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

#include "EditObjectPopup.hpp"

using namespace geode::prelude;

class $modify(EditObjVarEUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto editMode = alpha::editor_tabs::getMode(alpha::editor_tabs::Edit);
        auto editTab = editMode->getTab("edit");

        auto editSprite = CCSprite::createWithSpriteFrameName("editSprite.png"_spr);
        auto popupBtn = alpha::editor_tabs::createEditButton(editSprite, 1, [](auto* sender) {
            EditObjectPopup::create()->show();
        });

        editTab->getNode()->addItem(popupBtn);

        return true;
    }
};
