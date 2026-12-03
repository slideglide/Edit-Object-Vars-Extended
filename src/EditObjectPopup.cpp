#include "EditObjectPopup.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Layout.hpp>

#include <algorithm>

using namespace geode::prelude;

struct InputField {
    Ref<CCNode> node = nullptr;
    Ref<TextInput> input = nullptr;
};

static InputField makeInputField(VarEntry& var, GameObject* object) {
    auto node = CCNode::create();
    node->setContentSize({120.f, 52.f});

    auto title = std::string(var.title);

    auto label = Label::create(title, "goldFont.fnt");
    label->setScale(0.55f);
    label->setAnchorPoint({0.5f, 0.5f});
    label->setPosition(60.f, 38.f);

    auto input = TextInput::create(110.f, title, "bigFont.fnt");
    input->setAnchorPoint({0.5f, 0.5f});
    input->setPosition(60.f, 16.f);
    input->setCommonFilter(var.filter);
    if (object) {
        input->setString(var.read(object));
    }

    node->addChildren(label, input);
    return {node, input};
}

void EditObjectPopup::createInputs() {
    if (m_grid) {
        m_grid->removeFromParent();
    }
    m_inputs.clear();

    auto grid = CCNode::create();
    grid->setContentSize({370.f, 120.f});
    grid->setLayout(
        RowLayout::create()
            ->setGrowCrossAxis(true)
            ->setAxisAlignment(AxisAlignment::Center)
            ->setGap(8.f)
    );
    m_grid = grid;

    auto object = m_selectedObject.lock();
    for (auto* var : m_pages.varsForPage(m_page)) {
        auto field = makeInputField(*var, object.data());
        m_inputs.push_back(field.input);
        grid->addChild(field.node);
    }

    auto cs = m_mainLayer->getContentSize();
    grid->setAnchorPoint({0.5f, 0.5f});
    grid->setPosition(cs.width / 2, cs.height / 2 + 25.f);
    grid->updateLayout();

    m_mainLayer->addChild(grid);
}

void EditObjectPopup::applyInputs() {
    auto vars = m_pages.varsForPage(m_page);
    auto object = m_selectedObject.lock();
    if (!object || vars.size() != m_inputs.size()) {
        return;
    }

    for (auto const& input : m_inputs) {
        if (input->getString().empty()) {
            FLAlertLayer::create("Error", "Some of the fields are empty or null.", "OK")->show();
            return;
        }
    }

    for (size_t i = 0; i < vars.size(); ++i) {
        if (!vars[i]->write(object.data(), m_inputs[i]->getString())) {
            FLAlertLayer::create("Error", fmt::format("\"{}\" is not a valid value.", vars[i]->title), "OK")->show();
            return;
        }
    }
}

void EditObjectPopup::setPage(int page) {
    page = std::clamp(page, 0, m_lastPage);
    if (page == m_page) {
        return;
    }

    m_page = page;
    this->createInputs();
}

bool EditObjectPopup::init() {
    if (!Popup::init(399.f, 230.f)) {
        return false;
    }
    m_noElasticity = true;

    if (auto editor = LevelEditorLayer::get()) {
        m_selectedObject = editor->m_editorUI->m_selectedObject;
    }
    m_lastPage = PageRegistry::pageCount() - 1;

    m_pages.add(VarPage::Transform, "X Pos", &GameObject::getPositionX, &GameObject::setPositionX);
    m_pages.add(VarPage::Transform, "Y Pos", &GameObject::getPositionY, &GameObject::setPositionY);
    m_pages.add(VarPage::Transform, "Scale X", &GameObject::getScaleX, &GameObject::updateCustomScaleX);
    m_pages.add(VarPage::Transform, "Scale Y", &GameObject::getScaleY, &GameObject::updateCustomScaleY);
    m_pages.add(VarPage::Transform, "Rotation", &GameObject::getRotation, &GameObject::setRotation);
    m_pages.add(VarPage::Transform, "Z Order", &GameObject::m_zOrder, CommonFilter::Int);

    m_pages.add(VarPage::RelativeScale, "R Scale X", &GameObject::getRScaleX, &GameObject::setRScaleX);
    m_pages.add(VarPage::RelativeScale, "R Scale Y", &GameObject::getRScaleY, &GameObject::setRScaleY);
    m_pages.add(VarPage::RelativeScale, "Skew X", &GameObject::getSkewX, &GameObject::setSkewX);
    m_pages.add(VarPage::RelativeScale, "Skew Y", &GameObject::getSkewY, &GameObject::setSkewY);

    m_pages.add(
        VarPage::ObjectString, "Object String", CommonFilter::None,
        [](GameObject* object) {
            return object->getSaveString(GameManager::sharedState()->getEditorLayer());
        },
        [](GameObject*, std::string text) {
            GameManager::sharedState()->getEditorLayer()->createObjectsFromString(std::move(text), true, true);
            return true;
        }
    );

    auto cs = m_mainLayer->getContentSize();
    auto cx = cs.width / 2;
    auto cy = cs.height / 2;

    this->setTitle("Edit Object Variables", "goldFont.fnt");

    auto versionLabel = 
        Label::create(Mod::get()->getVersion().toVString(), "bigFont.fnt");
    versionLabel->setScale(0.25f);
    versionLabel->setOpacity(220);
    versionLabel->setPosition(cx, cy + 83.5f);

    m_applyButton = Button::createWithNode(ButtonSprite::create("Apply"), [this](Button*) {
        this->applyInputs();
    });

    m_left = Button::createWithSpriteFrameName("GJ_arrow_03_001.png", [this](Button*) {
        this->setPage(m_page - 1);
    });

    m_right = Button::createWithSpriteFrameName("GJ_arrow_03_001.png", [this](Button*) {
        this->setPage(m_page + 1);
    });

    m_applyButton->setPosition(cx, cy - 80.f);
    m_left->setPosition(cx - 125.f, cy - 80.f);
    m_right->setPosition(cx + 125.f, cy - 80.f);
    m_right->getDisplayNode()->setScaleX(this->getScaleX() * -1.f);

    m_mainLayer->addChildren(versionLabel, m_applyButton, m_right, m_left);

    this->createInputs();
    return true;
}

EditObjectPopup* EditObjectPopup::create() {
    auto ret = new EditObjectPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
