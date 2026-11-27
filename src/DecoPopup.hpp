#pragma once
#include <Geode/Geode.hpp>
#include <set>
#include <vector>

class DecoPopup : public geode::Popup {
protected:
	EditorUI* m_editor = nullptr;
	std::set<int> m_selected;
	std::vector<CCMenuItemToggler*> m_togglers;
	std::vector<cocos2d::CCLayerColor*> m_swatches;
	cocos2d::CCLabelBMFont* m_themeLabel = nullptr;
	int m_theme = 0;

	bool init(EditorUI* editor);
	void refreshTheme();
	void setSelection(std::set<int> const& s);
	void onToggle(cocos2d::CCObject* sender);
	void onTheme(cocos2d::CCObject* sender);
	void onPro(cocos2d::CCObject*);
	void onSurprise(cocos2d::CCObject*);
	void onAll(cocos2d::CCObject*);
	void onNone(cocos2d::CCObject*);
	void onApply(cocos2d::CCObject*);

public:
	static DecoPopup* create(EditorUI* editor);
};
