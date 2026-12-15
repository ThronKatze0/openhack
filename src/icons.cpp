// "Icons" window: Icon Effects (the randomiser lives in cosmetic.cpp and registers here too).
#include "ui.hpp"
#include <Geode/modify/PlayerObject.hpp>
#include <cmath>

using namespace geode::prelude;
using namespace om;

static char const* const PARTS[] = {"Colour 1", "Colour 2", "Trail", "Glow", "Particles"};

#define W "Icons"
static Reg i1{{.id = "icon-effects", .name = "Icon Effects", .window = W, .desc = "Cycles player colours through the rainbow",
	.options = [] {
		for (auto pl : {"Player 1", "Player 2"}) {
			ImGui::TextDisabled("%s", pl);
			ImGui::PushID(pl);
			for (auto part : PARTS) optCheck(part, fmt::format("icon-effects.{}.{}", pl, part), true);
			ImGui::PopID();
		}
		optCheck("Same Dual Colour", "icon-effects.same-dual", false);
	}}};
static Reg i2{{.kind = Kind::Custom, .id = "icon-effects.speed", .name = "Cycle Speed", .window = W, .draw = [] {
	ui::dragRow("##cycle", "Cycle Speed: %.2fx", opt<float>("icon-effects.speed", 1.f), 0.01f, 0.01f, 20.f);
}}};
#undef W

static ccColor3B hsv(float h) {
	h = std::fmod(h, 1.f) * 6.f;
	float const x = 1.f - std::abs(std::fmod(h, 2.f) - 1.f);
	float r = 0, g = 0, b = 0;
	switch (int(h)) {
		case 0: r = 1, g = x; break;
		case 1: r = x, g = 1; break;
		case 2: g = 1, b = x; break;
		case 3: g = x, b = 1; break;
		case 4: r = x, b = 1; break;
		default: r = 1, b = x; break;
	}
	return {GLubyte(r * 255), GLubyte(g * 255), GLubyte(b * 255)};
}

class $modify(PlayerObject) {
	void update(float dt) {
		PlayerObject::update(dt);
		if (!on("icon-effects") || !PlayLayer::get() || m_gameLayer != PlayLayer::get()) return;
		bool const p2 = this == m_gameLayer->m_player2 && !opt<bool>("icon-effects.same-dual", false);
		char const* const pl = p2 ? "Player 2" : "Player 1";
		auto part = [&](char const* n) { return opt<bool>(fmt::format("icon-effects.{}.{}", pl, n), true); };
		float const t = float(now()) * 0.25f * opt<float>("icon-effects.speed", 1.f) + (p2 ? 0.5f : 0.f);
		auto const c1 = hsv(t), c2 = hsv(t + 0.5f);
		if (part("Colour 1")) setColor(c1);
		if (part("Colour 2")) setSecondColor(c2);
		if (part("Trail")) {
			if (m_regularTrail) m_regularTrail->setColor(c1);
			if (m_waveTrail) m_waveTrail->setColor(c1);
		}
		if (part("Glow")) enableCustomGlowColor(c2);
		if (part("Particles"))
			for (auto ps : {m_playerGroundParticles, m_trailingParticles, m_shipClickParticles})
				if (ps) {
					ps->setStartColor({c1.r / 255.f, c1.g / 255.f, c1.b / 255.f, 1.f});
					ps->setEndColor({c1.r / 255.f, c1.g / 255.f, c1.b / 255.f, 0.f});
				}
	}
};
