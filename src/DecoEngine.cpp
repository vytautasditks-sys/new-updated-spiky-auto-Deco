#include "DecoEngine.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <utility>

using namespace geode::prelude;

namespace {
	constexpr float G = 30.f; // one grid cell

	enum Chan { C_DARK = 0, C_BASE, C_MID, C_LIGHT, C_ACCENT, C_GLOW, C_DIM };

	constexpr ZLayer LB4 = ZLayer::B4;
	constexpr ZLayer LB3 = ZLayer::B3;
	constexpr ZLayer LB2 = ZLayer::B2;
	constexpr ZLayer LT1 = ZLayer::T1;
	constexpr ZLayer LT2 = ZLayer::T2;
	constexpr ZLayer LT3 = ZLayer::T3;

	// ---------------------------------------------------------------- themes
	struct Theme {
		const char* name;
		ccColor3B c[6]; // dark, base, mid, light, accent, glow
	};

	const Theme* themes() {
		static const Theme T[] = {
			{"Cyber Neon",      {ccc3(10, 8, 30),  ccc3(30, 25, 70),  ccc3(60, 50, 130),  ccc3(150, 140, 255), ccc3(0, 255, 245),   ccc3(0, 200, 255)}},
			{"Sunset",          {ccc3(35, 10, 40), ccc3(110, 30, 80), ccc3(200, 60, 70),  ccc3(255, 150, 70),  ccc3(255, 220, 120), ccc3(255, 110, 60)}},
			{"Toxic",           {ccc3(5, 25, 10),  ccc3(15, 70, 30),  ccc3(40, 140, 50),  ccc3(150, 255, 90),  ccc3(210, 255, 60),  ccc3(80, 255, 60)}},
			{"Deep Ocean",      {ccc3(3, 12, 35),  ccc3(10, 45, 100), ccc3(20, 100, 170), ccc3(110, 210, 255), ccc3(120, 255, 230), ccc3(40, 180, 255)}},
			{"Royal Gold",      {ccc3(25, 10, 45), ccc3(70, 30, 120), ccc3(130, 70, 190), ccc3(255, 215, 100), ccc3(255, 190, 40),  ccc3(255, 170, 50)}},
			{"Blood Moon",      {ccc3(20, 0, 5),   ccc3(70, 5, 20),   ccc3(140, 15, 35),  ccc3(255, 90, 90),   ccc3(255, 40, 60),   ccc3(255, 30, 50)}},
			{"Frostbite",       {ccc3(20, 35, 60), ccc3(60, 100, 150),ccc3(130, 180, 225),ccc3(235, 248, 255), ccc3(255, 255, 255), ccc3(160, 220, 255)}},
			{"Candy Pop",       {ccc3(60, 20, 70), ccc3(255, 110, 190),ccc3(255, 160, 215),ccc3(255, 240, 250),ccc3(120, 255, 220), ccc3(255, 120, 210)}},
			{"Midnight Purple", {ccc3(8, 5, 20),   ccc3(35, 15, 70),  ccc3(80, 40, 150),  ccc3(190, 130, 255), ccc3(255, 100, 255), ccc3(200, 80, 255)}},
			{"Lava",            {ccc3(15, 5, 0),   ccc3(60, 15, 5),   ccc3(150, 40, 10),  ccc3(255, 140, 30),  ccc3(255, 230, 50),  ccc3(255, 120, 20)}},
		};
		return T;
	}
	constexpr int THEME_COUNT = 10;

	// ---------------------------------------------------------------- helpers
	struct Piece {
		int id;
		float dx, dy;
		float sx, sy;
		float rot;
		ZLayer z;
		int zOrder;
		int channel;
	};

	struct Exposed { bool up, right, down, left; };

	struct Ctx {
		std::vector<Piece>& o;
		int first;
		int cx, cy;
		Exposed e;
		bool dur, dul, ddr, ddl; // diagonal neighbours present
		int minY, maxY;
	};

	float hashRnd(int x, int y, int salt) {
		uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)salt * 2246822519u;
		h = (h ^ (h >> 13)) * 1274126177u;
		h ^= (h >> 16);
		return (float)(h & 0xFFFFFFu) / 16777216.f;
	}
	float R(Ctx const& c, int salt) { return hashRnd(c.cx, c.cy, salt); }

	void add(Ctx& c, int id, float dx, float dy, float sx, float sy, float rot, ZLayer z, int zo, int chan) {
		c.o.push_back({id, dx, dy, sx, sy, rot, z, zo, c.first + chan});
	}

	bool ex(Exposed const& e, int side) {
		return side == 0 ? e.up : side == 1 ? e.right : side == 2 ? e.down : e.left;
	}

	// Bar along one side, between `inner` and `outer` distance from the cell center.
	void bar(Ctx& c, int side, float inner, float outer, int chan, ZLayer z, int zo) {
		float t = outer - inner;
		float mid = (inner + outer) * 0.5f;
		float len = 1.f + 2.f * std::max(0.f, outer - 15.f) / G;
		switch (side) {
			case 0: add(c, 1, 0.f, mid, len, t / G, 0.f, z, zo, chan); break;
			case 1: add(c, 1, mid, 0.f, t / G, len, 0.f, z, zo, chan); break;
			case 2: add(c, 1, 0.f, -mid, len, t / G, 0.f, z, zo, chan); break;
			default: add(c, 1, -mid, 0.f, t / G, len, 0.f, z, zo, chan); break;
		}
	}

	// ---------------------------------------------------------------- styles
	void genSimple(Ctx& c) {
		for (int s = 0; s < 4; ++s) {
			if (!ex(c.e, s)) continue;
			bar(c, s, 12.f, 15.f, C_LIGHT, LT2, 2);
			bar(c, s, 9.5f, 12.f, C_DARK, LT1, 2);
		}
	}

	// tile with 3D bevel: light top/left, dark bottom/right
	void genBevel(Ctx& c) {
		add(c, 1, 0.f, 0.f, 0.84f, 0.84f, 0.f, LT1, 1, C_BASE);
		add(c, 1, 0.f, 13.5f, 1.0f, 0.1f, 0.f, LT2, 3, C_LIGHT);
		add(c, 1, -13.5f, 0.f, 0.1f, 1.0f, 0.f, LT2, 3, C_MID);
		add(c, 1, 0.f, -13.5f, 1.0f, 0.1f, 0.f, LT2, 3, C_DARK);
		add(c, 1, 13.5f, 0.f, 0.1f, 1.0f, 0.f, LT2, 3, C_DARK);
	}

	// metal plates with grout lines, rivets and a center light
	void genPanels(Ctx& c) {
		for (int s = 0; s < 4; ++s) bar(c, s, 13.f, 15.f, C_DARK, LT1, 4);
		add(c, 1, 0.f, 0.f, 0.82f, 0.82f, 0.f, LT1, 2, C_MID);
		add(c, 1, 0.f, 11.f, 0.78f, 0.06f, 0.f, LT1, 3, C_LIGHT);
		for (float sx : {-1.f, 1.f}) {
			for (float sy : {-1.f, 1.f}) {
				add(c, 1, sx * 9.f, sy * 9.f, 0.17f, 0.17f, 0.f, LT2, 5, C_DARK);
				add(c, 1, sx * 9.f, sy * 9.f, 0.08f, 0.08f, 0.f, LT2, 6, C_LIGHT);
			}
		}
		add(c, 1, 0.f, 0.f, 0.22f, 0.22f, 45.f, LT2, 5, C_DARK);
		add(c, 1, 0.f, 0.f, 0.12f, 0.12f, 45.f, LT2, 6, C_ACCENT);
	}

	// smooth-ish vertical gradient across the whole selected structure
	void genGradient(Ctx& c) {
		float H = (float)std::max(1, c.maxY - c.minY + 1);
		for (int half = 0; half < 2; ++half) {
			float yc = half == 0 ? 0.25f : -0.25f;
			float tt = ((float)(c.cy - c.minY) + 0.5f + yc) / H;
			tt = std::clamp(tt, 0.f, 1.f);
			int idx = (int)std::lround(tt * 3.f); // 0 dark .. 3 light
			add(c, 1, 0.f, yc * G, 1.0f, 0.52f, 0.f, LT1, 1, idx);
		}
	}

	void genNeon(Ctx& c) {
		for (int s = 0; s < 4; ++s) {
			if (!ex(c.e, s)) continue;
			bar(c, s, 11.6f, 13.2f, C_ACCENT, LT3, 6);   // crisp core
			bar(c, s, 6.f, 7.f, C_DIM, LT2, 3);          // second inner line
			bar(c, s, 7.f, 11.6f, C_DIM, LT2, 4);        // inner glow
			bar(c, s, 15.f, 17.5f, C_GLOW, LB2, -2);     // outer halo, hot to faded
			bar(c, s, 17.5f, 21.f, C_DIM, LB2, -3);
			bar(c, s, 21.f, 26.f, C_DIM, LB3, -4);
		}
	}

	void genGlow(Ctx& c) {
		for (int s = 0; s < 4; ++s) {
			if (!ex(c.e, s)) continue;
			bar(c, s, 12.f, 15.f, C_GLOW, LT2, 3);
			bar(c, s, 7.f, 12.f, C_DIM, LT2, 2);
			bar(c, s, 15.f, 17.5f, C_GLOW, LB2, -2);
			bar(c, s, 17.5f, 21.f, C_GLOW, LB2, -3);
			bar(c, s, 21.f, 26.f, C_DIM, LB3, -4);
			bar(c, s, 26.f, 33.f, C_DIM, LB4, -5);
		}
	}

	// depth silhouettes stacked behind the blocks, getting darker with depth
	void genParallax(Ctx& c) {
		add(c, 1, 4.5f, -4.5f, 1.f, 1.f, 0.f, LB2, 3, C_MID);
		add(c, 1, 9.f, -9.f, 1.f, 1.f, 0.f, LB3, 2, C_BASE);
		add(c, 1, 13.5f, -13.5f, 1.f, 1.f, 0.f, LB4, 1, C_DARK);
		add(c, 1, 18.f, -18.f, 1.f, 1.f, 0.f, LB4, 0, C_DARK);
	}

	void genCorners(Ctx& c) {
		auto stud = [&](float sx, float sy) {
			add(c, 1, sx * 10.5f, sy * 10.5f, 0.36f, 0.36f, 0.f, LT2, 7, C_DARK);
			add(c, 1, sx * 10.5f, sy * 10.5f, 0.22f, 0.22f, 0.f, LT2, 8, C_LIGHT);
			add(c, 1, sx * 10.5f, sy * 10.5f, 0.10f, 0.10f, 0.f, LT3, 9, C_ACCENT);
		};
		auto notch = [&](float sx, float sy) {
			add(c, 1, sx * 15.f, sy * 15.f, 0.30f, 0.30f, 45.f, LT3, 8, C_DARK);
			add(c, 1, sx * 15.f, sy * 15.f, 0.17f, 0.17f, 45.f, LT3, 9, C_ACCENT);
		};
		Exposed const& e = c.e;
		if (e.up && e.right) stud(1, 1);
		if (e.up && e.left) stud(-1, 1);
		if (e.down && e.right) stud(1, -1);
		if (e.down && e.left) stud(-1, -1);
		if (!e.up && !e.right && !c.dur) notch(1, 1);
		if (!e.up && !e.left && !c.dul) notch(-1, 1);
		if (!e.down && !e.right && !c.ddr) notch(1, -1);
		if (!e.down && !e.left && !c.ddl) notch(-1, -1);
	}

	// decorative spikes (no hitbox) with a dark backing for an outlined look
	void genSpiky(Ctx& c) {
		for (int s = 0; s < 4; ++s) {
			if (!ex(c.e, s)) continue;
			float rot = s * 90.f;
			for (float along : {-10.f, 0.f, 10.f}) {
				float sc = (along == 0.f) ? 0.58f : 0.45f;
				float n = 15.f + 7.5f * sc - 1.f;
				float dx = 0, dy = 0;
				if (s == 0) { dx = along; dy = n; }
				if (s == 1) { dx = n; dy = -along; }
				if (s == 2) { dx = -along; dy = -n; }
				if (s == 3) { dx = -n; dy = along; }
				add(c, 39, dx, dy, sc + 0.12f, sc + 0.12f, rot, LB2, 4, C_DARK);
				add(c, 39, dx, dy, sc, sc, rot, LT1, 5, C_ACCENT);
			}
		}
	}

	void genChecker(Ctx& c) {
		bool flip = ((c.cx + c.cy) & 1) != 0;
		int a = flip ? C_MID : C_DARK;
		int b = flip ? C_DARK : C_MID;
		add(c, 1, -7.5f, 7.5f, 0.5f, 0.5f, 0.f, LT1, 2, a);
		add(c, 1, 7.5f, 7.5f, 0.5f, 0.5f, 0.f, LT1, 2, b);
		add(c, 1, -7.5f, -7.5f, 0.5f, 0.5f, 0.f, LT1, 2, b);
		add(c, 1, 7.5f, -7.5f, 0.5f, 0.5f, 0.f, LT1, 2, a);
	}

	// diagonal hazard stripes
	void genStripes(Ctx& c) {
		for (float d : {-10.f, 0.f, 10.f}) {
			float chord = (42.4f - 2.f * std::abs(d) - 6.f) / G;
			float ox = d * 0.7071f;
			float oy = d * 0.7071f;
			add(c, 1, ox, oy, chord, 0.27f, 45.f, LT1, 1, C_DARK);
			add(c, 1, ox, oy, chord - 0.04f, 0.15f, 45.f, LT1, 2, C_ACCENT);
		}
	}

	// random circuit traces ending in glowing nodes
	void genCircuit(Ctx& c) {
		for (int k = 0; k < 2; ++k) {
			int b = 10 + k * 7;
			if (R(c, b) > (k == 0 ? 0.75f : 0.35f)) continue;
			float dirx = R(c, b + 1) < 0.5f ? -1.f : 1.f;
			float x0 = -dirx * 12.f;
			float len = 6.f + R(c, b + 2) * 12.f;
			float x1 = x0 + dirx * len;
			float y0 = (R(c, b + 3) - 0.5f) * 18.f;
			float diry = R(c, b + 4) < 0.5f ? -1.f : 1.f;
			float y1 = std::clamp(y0 + diry * (4.f + R(c, b + 5) * 8.f), -12.f, 12.f);
			int chan = R(c, b + 6) < 0.5f ? C_ACCENT : C_MID;
			add(c, 1, (x0 + x1) * 0.5f, y0, len / G + 0.03f, 0.07f, 0.f, LT2, 5, chan);
			add(c, 1, x1, (y0 + y1) * 0.5f, 0.07f, std::abs(y1 - y0) / G + 0.03f, 0.f, LT2, 5, chan);
			add(c, 1, x1, y1, 0.24f, 0.24f, 0.f, LT2, 6, C_DARK);
			add(c, 1, x1, y1, 0.13f, 0.13f, 0.f, LT3, 7, C_LIGHT);
		}
	}

	// 4-point stars with a soft additive halo
	void genSparkle(Ctx& c) {
		if (R(c, 40) > 0.4f) return;
		float x = (R(c, 41) - 0.5f) * 18.f;
		float y = (R(c, 42) - 0.5f) * 18.f;
		float s = 0.18f + R(c, 43) * 0.14f;
		add(c, 1, x, y, s * 2.6f, s * 2.6f, 45.f, LT3, 6, C_DIM);
		add(c, 1, x, y, s * 1.6f, s * 1.6f, 45.f, LT3, 6, C_GLOW);
		add(c, 1, x, y, s, s, 45.f, LT3, 8, C_LIGHT);
		add(c, 1, x, y, s * 3.4f, 0.035f, 0.f, LT3, 7, C_LIGHT);
		add(c, 1, x, y, 0.035f, s * 3.4f, 0.f, LT3, 7, C_LIGHT);
	}

	// glowing LED lights
	void genLights(Ctx& c) {
		if (R(c, 50) > 0.3f) return;
		float x = (R(c, 51) < 0.5f ? -1.f : 1.f) * 8.f;
		float y = (R(c, 52) < 0.5f ? -1.f : 1.f) * 8.f;
		add(c, 1, x, y, 0.34f, 0.34f, 0.f, LT2, 5, C_DARK);
		add(c, 1, x, y, 0.2f, 0.2f, 0.f, LT2, 6, C_ACCENT);
		add(c, 1, x, y, 0.62f, 0.62f, 0.f, LT3, 3, C_DIM);
		add(c, 1, x, y, 0.38f, 0.38f, 0.f, LT3, 4, C_GLOW);
	}

	// floating pixels / diamonds drifting behind the blocks
	void genDust(Ctx& c) {
		for (int k = 0; k < 3; ++k) {
			int b = 60 + k * 5;
			float dx = (R(c, b) - 0.5f) * 80.f;
			float dy = (R(c, b + 1) - 0.5f) * 80.f;
			float rs = R(c, b + 2);
			float s = 0.06f + rs * rs * 0.28f;
			float rr = R(c, b + 3);
			float rc = R(c, b + 4);
			int chan = rc < 0.35f ? C_LIGHT : rc < 0.65f ? C_ACCENT : rc < 0.85f ? C_MID : C_DIM;
			ZLayer z = s > 0.18f ? LB4 : LB3;
			add(c, 1, dx, dy, s, s, rr < 0.5f ? 45.f : 0.f, z, 5, chan);
		}
	}

	// ---------------------------------------------------------------- theme colors
	void setupChannels(LevelEditorLayer* lel, DecoSettings const& cfg) {
		auto em = lel->m_effectManager;
		if (!em) return;
		for (int i = 0; i < 7; ++i) {
			auto act = em->getColorAction(cfg.firstChannel + i);
			if (!act) continue;
			act->m_color = themeColor(cfg.theme, i);
			act->m_blending = (i >= C_GLOW); // glow channels are additive
		}
	}
}

// -------------------------------------------------------------------- public API
std::vector<StyleInfo> const& allStyles() {
	static const std::vector<StyleInfo> s = {
		{DecoStyle::Simple, "Simple"},
		{DecoStyle::Bevel, "Bevel"},
		{DecoStyle::Panels, "Panels"},
		{DecoStyle::Gradient, "Gradient"},
		{DecoStyle::Neon, "Neon"},
		{DecoStyle::Glow, "Glow"},
		{DecoStyle::Parallax, "Parallax"},
		{DecoStyle::Corners, "Corners"},
		{DecoStyle::Spiky, "Spiky"},
		{DecoStyle::Checker, "Checker"},
		{DecoStyle::Stripes, "Stripes"},
		{DecoStyle::Circuit, "Circuit"},
		{DecoStyle::Sparkle, "Sparkle"},
		{DecoStyle::Lights, "Lights"},
		{DecoStyle::Dust, "Dust"},
	};
	return s;
}

int themeCount() { return THEME_COUNT; }

const char* themeName(int theme) {
	return themes()[std::clamp(theme, 0, THEME_COUNT - 1)].name;
}

ccColor3B themeColor(int theme, int idx) {
	auto const& t = themes()[std::clamp(theme, 0, THEME_COUNT - 1)];
	if (idx < 6) return t.c[std::clamp(idx, 0, 5)];
	auto g = t.c[5];
	return ccc3((GLubyte)(g.r * 0.4f), (GLubyte)(g.g * 0.4f), (GLubyte)(g.b * 0.4f));
}

int applyDeco(EditorUI* editor, std::vector<DecoStyle> const& styles, DecoSettings const& cfg) {
	auto lel = editor->m_editorLayer;
	auto selected = editor->getSelectedObjects();
	if (!lel || !selected) return 0;

	struct Block { CCPoint pos; int cx, cy; };
	std::vector<Block> blocks;
	std::set<std::pair<int, int>> cells;
	int minY = 1 << 30, maxY = -(1 << 30);
	for (auto obj : CCArrayExt<GameObject*>(selected)) {
		if (!obj || obj->m_objectType != GameObjectType::Solid) continue;
		auto p = obj->getPosition();
		int cx = (int)std::floor(p.x / G + 0.5f);
		int cy = (int)std::floor(p.y / G + 0.5f);
		blocks.push_back({p, cx, cy});
		cells.insert({cx, cy});
		minY = std::min(minY, cy);
		maxY = std::max(maxY, cy);
	}
	if (blocks.empty()) return 0;

	setupChannels(lel, cfg);

	auto has = [&](DecoStyle s) { return std::find(styles.begin(), styles.end(), s) != styles.end(); };
	constexpr int MAX_OBJECTS = 60000;

	int created = 0;
	for (auto const& b : blocks) {
		if (created >= MAX_OBJECTS) break;
		auto occ = [&](int dx, int dy) { return cells.count({b.cx + dx, b.cy + dy}) > 0; };
		Exposed e{!occ(0, 1), !occ(1, 0), !occ(0, -1), !occ(-1, 0)};

		std::vector<Piece> pieces;
		Ctx c{pieces, cfg.firstChannel, b.cx, b.cy, e,
			occ(1, 1), occ(-1, 1), occ(1, -1), occ(-1, -1), minY, maxY};

		if (has(DecoStyle::Parallax)) genParallax(c);
		if (has(DecoStyle::Dust)) genDust(c);
		if (has(DecoStyle::Gradient)) genGradient(c);
		if (has(DecoStyle::Bevel)) genBevel(c);
		if (has(DecoStyle::Panels)) genPanels(c);
		if (has(DecoStyle::Checker)) genChecker(c);
		if (has(DecoStyle::Stripes)) genStripes(c);
		if (has(DecoStyle::Simple)) genSimple(c);
		if (has(DecoStyle::Glow)) genGlow(c);
		if (has(DecoStyle::Neon)) genNeon(c);
		if (has(DecoStyle::Spiky)) genSpiky(c);
		if (has(DecoStyle::Circuit)) genCircuit(c);
		if (has(DecoStyle::Corners)) genCorners(c);
		if (has(DecoStyle::Lights)) genLights(c);
		if (has(DecoStyle::Sparkle)) genSparkle(c);

		for (auto const& p : pieces) {
			auto obj = lel->createObject(p.id, b.pos + ccp(p.dx, p.dy), false);
			if (!obj) continue;
			obj->updateCustomScaleX(p.sx);
			obj->updateCustomScaleY(p.sy);
			if (p.rot != 0.f) obj->setRotation(p.rot);
			obj->m_zLayer = p.z;
			obj->m_zOrder = p.zOrder;
			if (obj->m_baseColor) obj->m_baseColor->m_colorID = p.channel;
			obj->m_isNoTouch = true; // pure decoration: no hitbox
			++created;
		}
	}
	return created;
}
