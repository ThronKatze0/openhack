// Show Hitboxes styling. GD's debug draw passes one fixed colour per category (read from the
// 2.2091 binary: solids {0,.25,1}, hazards {1,0,0}, specials {0,1,0}, passable {0,1,1}); the
// draw node calls are recoloured / filled / thickened on their way in.
#include "ui.hpp"
#include <Geode/modify/CCDrawNode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace om;

namespace {

enum Cat { Solid, Hazard, Special, Passable, Player, Trail, None };
struct CatDef {
	char const* name;
	char const* key;
	ccColor3B def;
};
CatDef const CATS[] = {
	{"Solids", "solids", {0, 64, 255}},   {"Hazards", "hazards", {255, 0, 0}}, {"Specials", "specials", {0, 255, 0}},
	{"Passable", "passable", {0, 255, 255}}, {"Player", "player", {255, 0, 0}}, {"Player Trail", "trail", {255, 0, 0}},
};
std::string key(Cat c, char const* what) { return fmt::format("hitboxes.{}.{}", CATS[c].key, what); }

GJBaseGameLayer* s_layer = nullptr; // inside updateDebugDraw
bool s_trail = false;               // inside drawHitboxTrail

bool approx(float a, float b) { return std::abs(a - b) < 0.02f; }

Cat classify(CCPoint center, ccColor4F const& c) {
	if (s_trail) return Trail;
	for (auto p : {s_layer->m_player1, s_layer->m_player2})
		if (p && p->isVisible() && center.getDistance(p->getPosition()) < 0.5f) return Player;
	if (approx(c.r, 1) && approx(c.g, 0) && approx(c.b, 0)) return Hazard;
	if (approx(c.r, 0) && approx(c.g, 1) && approx(c.b, 0)) return Special;
	if (approx(c.r, 0) && approx(c.g, 1) && approx(c.b, 1)) return Passable;
	if ((approx(c.g, 0.25f) && approx(c.b, 1)) || (approx(c.r, 1) && approx(c.g, 0) && approx(c.b, 1))) return Solid; // incl. GD's magenta slopes
	return None;
}

// Applies the user's style. false: skip this shape.
bool style(Cat cat, ccColor4F& fill, float& width, ccColor4F& border) {
	if (cat == None) return true;
	if (!opt<bool>(key(cat, "show"), true)) return false;
	if (opt<bool>(key(cat, "custom"), false)) {
		auto c = optColorValue(key(cat, "color"), CATS[cat].def);
		border = {c.r / 255.f, c.g / 255.f, c.b / 255.f, border.a};
	}
	width *= opt<float>("hitboxes.stroke", 1.f);
	if (opt<bool>("hitboxes.fill", false)) fill = {border.r, border.g, border.b, opt<float>("hitboxes.opacity", 0.25f)};
	return true;
}

} // namespace

void hitboxOptions() {
	for (int i = 0; i < int(std::size(CATS)); ++i) {
		auto const c = Cat(i);
		ImGui::PushID(i);
		optCheck(CATS[i].name, key(c, "show"), true);
		ImGui::SameLine(ImGui::GetFontSize() * 9);
		if (optColor("##col", key(c, "color"), CATS[i].def)) opt<bool>(key(c, "custom"), false) = true;
		ImGui::PopID();
	}
	if (ImGui::SmallButton("Reset colours"))
		for (int i = 0; i < int(std::size(CATS)); ++i) {
			opt<bool>(key(Cat(i), "custom"), false) = false;
			opt<int>(key(Cat(i), "color"), 0) = int(CATS[i].def.r) << 16 | CATS[i].def.g << 8 | CATS[i].def.b;
		}
	optCheck("Fill hitboxes", "hitboxes.fill", false);
	optFloat("Opacity", "hitboxes.opacity", 0.25f, 0.f, 1.f);
	optFloat("Stroke Size", "hitboxes.stroke", 1.f, 0.f, 5.f, "%.2fx");
	optCheck("Background", "hitboxes.bg", false);
	ImGui::SameLine();
	optColor("##bgcol", "hitboxes.bg-color", {20, 20, 20});
	optCheck("Ground", "hitboxes.ground", false);
	ImGui::SameLine();
	optColor("##gcol", "hitboxes.ground-color", {40, 40, 40});
}

class $modify(GJBaseGameLayer) {
	void updateDebugDraw() {
		s_layer = this;
		GJBaseGameLayer::updateDebugDraw();
		s_layer = nullptr;
	}
	void drawHitboxTrail(std::vector<PlayerTrailState>& trail, int offset, CCRect const& cull, float width) {
		s_trail = true;
		GJBaseGameLayer::drawHitboxTrail(trail, offset, cull, width);
		s_trail = false;
	}
};

class $modify(CCDrawNode) {
	bool drawPolygon(CCPoint* verts, unsigned int count, ccColor4F const& fill, float width, ccColor4F const& border, BorderAlignment align) {
		if (!s_layer || !count) return CCDrawNode::drawPolygon(verts, count, fill, width, border, align);
		CCPoint c{};
		for (unsigned i = 0; i < count; ++i) c += verts[i];
		c = c / float(count);
		ccColor4F f = fill, b = border;
		if (!style(classify(c, border), f, width, b)) return true;
		return CCDrawNode::drawPolygon(verts, count, f, width, b, align);
	}
	bool drawCircle(CCPoint const& pos, float radius, ccColor4F const& fill, float width, ccColor4F const& border, unsigned int segments) {
		if (!s_layer) return CCDrawNode::drawCircle(pos, radius, fill, width, border, segments);
		ccColor4F f = fill, b = border;
		if (!style(classify(pos, border), f, width, b)) return true;
		return CCDrawNode::drawCircle(pos, radius, f, width, b, segments);
	}
};

class $modify(PlayLayer) {
	void updateColor(ccColor3B& color, float fade, int id, bool blending, float opacity, ccHSVValue& hsv, int pulseID, bool hasPulse,
		EffectGameObject* obj, int unk, int unk2) {
		if (on("show-hitboxes")) {
			if (id == 1000 && opt<bool>("hitboxes.bg", false)) color = optColorValue("hitboxes.bg-color", {20, 20, 20});
			if ((id == 1001 || id == 1009) && opt<bool>("hitboxes.ground", false)) color = optColorValue("hitboxes.ground-color", {40, 40, 40});
		}
		PlayLayer::updateColor(color, fade, id, blending, opacity, hsv, pulseID, hasPulse, obj, unk, unk2);
	}
};

class $modify(LevelEditorLayer) {
	int getHitboxTrailMax() {
		if (on("show-hitboxes-trail") && opt<bool>("show-hitboxes-trail.editor", false)) return 100000; // ponytail: "uncapped" = the option's own max; GD may size its trail buffer from this
		return LevelEditorLayer::getHitboxTrailMax();
	}
};
