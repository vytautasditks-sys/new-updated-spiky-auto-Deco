#pragma once
#include <Geode/Geode.hpp>
#include <vector>

enum class DecoStyle {
	Simple, Bevel, Panels, Gradient, Neon, Glow, Parallax, Corners,
	Spiky, Checker, Stripes, Circuit, Sparkle, Lights, Dust
};

struct StyleInfo {
	DecoStyle id;
	const char* name;
};

std::vector<StyleInfo> const& allStyles();

int themeCount();
const char* themeName(int theme);
// idx: 0 dark, 1 base, 2 mid, 3 light, 4 accent, 5 glow, 6 dim glow
cocos2d::ccColor3B themeColor(int theme, int idx);

struct DecoSettings {
	int firstChannel = 901; // uses firstChannel .. firstChannel + 6
	int theme = 0;
};

// Decorates the currently selected solid blocks. Returns how many objects were created.
int applyDeco(EditorUI* editor, std::vector<DecoStyle> const& styles, DecoSettings const& cfg);
