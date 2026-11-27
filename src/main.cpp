#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "DecoPopup.hpp"

using namespace geode::prelude;

class $modify(SpikyEditorUI, EditorUI) {
	bool init(LevelEditorLayer* lel) {
		if (!EditorUI::init(lel)) return false;

		auto label = CCLabelBMFont::create("Deco", "bigFont.fnt");
		label->setScale(0.6f);
		auto spr = CircleButtonSprite::create(label, CircleBaseColor::Pink, CircleBaseSize::Small);
		auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(SpikyEditorUI::onSpikyDeco));
		btn->setID("spiky-deco-button"_spr);

		if (auto menu = typeinfo_cast<CCMenu*>(this->getChildByID("undo-menu"))) {
			menu->addChild(btn);
			menu->updateLayout();
		} else {
			// fallback if Node IDs isn't installed
			auto menu2 = CCMenu::create();
			menu2->addChild(btn);
			auto win = CCDirector::get()->getWinSize();
			menu2->setPosition({win.width - 30.f, win.height - 60.f});
			this->addChild(menu2, 10);
		}
		return true;
	}

	void onSpikyDeco(CCObject*) {
		if (auto p = DecoPopup::create(this)) p->show();
	}
};
