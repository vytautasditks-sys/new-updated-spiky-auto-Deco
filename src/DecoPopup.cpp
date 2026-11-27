#include "DecoPopup.hpp"
#include "DecoEngine.hpp"
#include <algorithm>
#include <random>

using namespace geode::prelude;

DecoPopup* DecoPopup::create(EditorUI* editor) {
	auto ret = new DecoPopup();
	if (ret->init(editor)) {
		ret->autorelease();
		return ret;
	}
	delete ret;
	return nullptr;
}

bool DecoPopup::init(EditorUI* editor) {
	if (!Popup::init(420.f, 360.f)) return false;
	m_editor = editor;
	this->setTitle("Spiky Deco");

	m_theme = std::clamp((int)Mod::get()->getSavedValue<int64_t>("theme", 0), 0, themeCount() - 1);

	float cx = m_size.width / 2.f;
	float top = m_size.height;

	// theme selector: < name >
	auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
	leftSpr->setScale(0.7f);
	auto leftBtn = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(DecoPopup::onTheme));
	leftBtn->setTag(-1);
	leftBtn->setPosition({cx - 120.f, top - 52.f});
	m_buttonMenu->addChild(leftBtn);

	auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
	rightSpr->setScale(0.7f);
	rightSpr->setFlipX(true);
	auto rightBtn = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(DecoPopup::onTheme));
	rightBtn->setTag(1);
	rightBtn->setPosition({cx + 120.f, top - 52.f});
	m_buttonMenu->addChild(rightBtn);

	m_themeLabel = CCLabelBMFont::create("", "goldFont.fnt");
	m_themeLabel->setScale(0.7f);
	m_themeLabel->setPosition({cx, top - 52.f});
	m_mainLayer->addChild(m_themeLabel);

	// color preview swatches
	float startX = cx - 103.f;
	for (int i = 0; i < 7; ++i) {
		auto sw = CCLayerColor::create(ccc4(0, 0, 0, 255), 26.f, 14.f);
		sw->setPosition({startX + i * 30.f, top - 87.f});
		m_mainLayer->addChild(sw);
		m_swatches.push_back(sw);
	}
	this->refreshTheme();

	// style toggles: 3 columns
	auto& styles = allStyles();
	float colCenters[3] = {80.f, 210.f, 340.f};
	for (size_t i = 0; i < styles.size(); ++i) {
		float colCenter = colCenters[i % 3];
		float y = top - 122.f - (float)(i / 3) * 38.f;

		auto toggler = CCMenuItemToggler::createWithStandardSprites(
			this, menu_selector(DecoPopup::onToggle), 0.65f
		);
		toggler->setTag((int)i);
		toggler->setPosition({colCenter - 55.f, y});
		m_buttonMenu->addChild(toggler);
		m_togglers.push_back(toggler);

		auto label = CCLabelBMFont::create(styles[i].name, "bigFont.fnt");
		label->setScale(0.45f);
		label->setAnchorPoint({0.f, 0.5f});
		label->setPosition({colCenter - 38.f, y});
		m_mainLayer->addChild(label);
	}

	auto mkBtn = [&](const char* text, float scale, SEL_MenuHandler cb, float x, const char* bg) {
		auto btn = CCMenuItemSpriteExtra::create(
			ButtonSprite::create(text, "goldFont.fnt", bg, scale), this, cb
		);
		btn->setPosition({x, 34.f});
		m_buttonMenu->addChild(btn);
	};
	mkBtn("Pro", 0.55f, menu_selector(DecoPopup::onPro), 45.f, "GJ_button_02.png");
	mkBtn("Surprise", 0.55f, menu_selector(DecoPopup::onSurprise), 125.f, "GJ_button_02.png");
	mkBtn("All", 0.55f, menu_selector(DecoPopup::onAll), 205.f, "GJ_button_04.png");
	mkBtn("Clear", 0.55f, menu_selector(DecoPopup::onNone), 265.f, "GJ_button_04.png");
	mkBtn("Apply", 0.75f, menu_selector(DecoPopup::onApply), 355.f, "GJ_button_01.png");

	return true;
}

void DecoPopup::refreshTheme() {
	if (m_themeLabel) m_themeLabel->setString(themeName(m_theme));
	for (size_t i = 0; i < m_swatches.size(); ++i) {
		m_swatches[i]->setColor(themeColor(m_theme, (int)i));
	}
}

void DecoPopup::setSelection(std::set<int> const& s) {
	m_selected = s;
	for (size_t i = 0; i < m_togglers.size(); ++i) {
		m_togglers[i]->toggle(s.count((int)i) > 0);
	}
}

void DecoPopup::onToggle(CCObject* sender) {
	auto t = static_cast<CCMenuItemToggler*>(sender);
	int idx = t->getTag();
	// isToggled() still reports the state from BEFORE this click
	if (!t->isToggled()) m_selected.insert(idx);
	else m_selected.erase(idx);
}

void DecoPopup::onTheme(CCObject* sender) {
	int dir = static_cast<CCNode*>(sender)->getTag();
	int n = themeCount();
	m_theme = ((m_theme + dir) % n + n) % n;
	this->refreshTheme();
}

void DecoPopup::onPro(CCObject*) {
	static const std::set<DecoStyle> pro = {
		DecoStyle::Bevel, DecoStyle::Neon, DecoStyle::Glow, DecoStyle::Parallax,
		DecoStyle::Corners, DecoStyle::Circuit, DecoStyle::Sparkle, DecoStyle::Dust,
	};
	auto& styles = allStyles();
	std::set<int> sel;
	for (size_t i = 0; i < styles.size(); ++i) {
		if (pro.count(styles[i].id)) sel.insert((int)i);
	}
	this->setSelection(sel);
}

void DecoPopup::onSurprise(CCObject*) {
	static std::mt19937 rng{std::random_device{}()};
	m_theme = (int)(rng() % (unsigned)themeCount());
	this->refreshTheme();
	std::set<int> sel;
	int n = (int)allStyles().size();
	for (int i = 0; i < n; ++i) {
		if (rng() % 100 < 45) sel.insert(i);
	}
	while (sel.size() < 3) sel.insert((int)(rng() % (unsigned)n));
	this->setSelection(sel);
}

void DecoPopup::onAll(CCObject*) {
	std::set<int> sel;
	for (size_t i = 0; i < m_togglers.size(); ++i) sel.insert((int)i);
	this->setSelection(sel);
}

void DecoPopup::onNone(CCObject*) {
	this->setSelection({});
}

void DecoPopup::onApply(CCObject*) {
	if (m_selected.empty()) {
		Notification::create("Pick at least one style", NotificationIcon::Warning)->show();
		return;
	}

	auto& styles = allStyles();
	std::vector<DecoStyle> chosen;
	for (int i : m_selected) chosen.push_back(styles[i].id);

	DecoSettings cfg;
	cfg.firstChannel = (int)Mod::get()->getSettingValue<int64_t>("first-channel");
	cfg.theme = m_theme;
	Mod::get()->setSavedValue<int64_t>("theme", (int64_t)m_theme);

	int n = applyDeco(m_editor, chosen, cfg);
	if (n == 0) {
		Notification::create("Select some solid blocks first", NotificationIcon::Warning)->show();
		return;
	}
	Notification::create(
		fmt::format("Created {} objects (colors on channels {}-{})", n, cfg.firstChannel, cfg.firstChannel + 6),
		NotificationIcon::Success
	)->show();
	this->onClose(nullptr);
}
