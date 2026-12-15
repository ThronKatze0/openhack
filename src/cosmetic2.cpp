// "Cosmetic" window, part 2: trail/wave fixes, object visibility overrides, pulse tweaks.
#include "ui.hpp"
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <cmath>

using namespace geode::prelude;
using namespace om;

#define W "Cosmetic"
static Reg d1{{.id = "inversed-trail", .name = "Inversed Trail", .window = W, .desc = "Inverses the trail state", .cheat = true}};
static Reg d2{{.id = "hide-attempts", .name = "Hide Attempts", .window = W, .desc = "Hides the attempt count in-game",
	.options = [] { optCheck("Practice Only", "hide-attempts.practice", false); }}};
static Reg d3{{.id = "mini-cube-icon", .name = "Mini Cube Icon", .window = W, .desc = "Forces use of the mini cube icon"}};
static Reg d4{{.id = "trail-bug-fix", .name = "Trail Bug Fix", .window = W, .desc = "Fixes trail cutting on high refresh rates"}};
static Reg d5{{.id = "coins-show-uncollected", .name = "Coins Show Uncollected", .window = W,
	.desc = "Forces coins & user-coins show as uncollected"}};
static Reg d6{{.id = "no-force-player-glow", .name = "No Force Player Glow", .window = W,
	.desc = "Doesn't force a white glow when using black secondary colour"}};
static Reg d7{{.id = "practice-pulse", .name = "Practice Pulse", .window = W, .desc = "Pulses orbs & wave in practice mode"}};
static Reg d8{{.id = "no-background-flash", .name = "No Background Flash", .window = W, .desc = "Disables size portal background flash"}};
static Reg d9{{.id = "no-hide-trigger", .name = "No Hide Trigger", .window = W, .desc = "Disables hide player triggers", .cheat = true}};
static Reg d10{{.id = "wave-trail-bug-fix", .name = "Wave Trail Bug Fix", .window = W,
	.desc = "Fixes wave trail not being visible until you click after a checkpoint/startpos"}};
static Reg d11{{.id = "force-dont-fade", .name = "Force Don't Fade", .window = W,
	.desc = "Disables effects when objects leave the viewable play area", .cheat = true}};
static Reg d12{{.id = "force-dont-enter", .name = "Force Don't Enter", .window = W,
	.desc = "Disables effects when objects enter the viewable play area", .cheat = true}};
static Reg d13{{.id = "stable-pulse", .name = "Stable Pulse", .window = W, .desc = "60hz pulse on higher refresh rates"}};
static Reg d14{{.id = "spider-bug-fix", .name = "Spider Bug Fix", .window = W,
	.desc = "Fixes Spider texture being the wrong way after entering size portals"}};
static Reg d15{{.id = "no-dash-trail", .name = "No Dash Trail", .window = W, .desc = "Removes dash orb animation"}};
static Reg d16{{.id = "dash-orb-colour-split", .name = "Dash Orb Colour Split", .window = W,
	.desc = "Differentiates dash trail colours for each type of dash orb"}};
static Reg d17{{.id = "force-objects-invisible", .name = "Force Objects Invisible", .window = W,
	.desc = "Makes all objects act as invisible ones", .cheat = true}};
static Reg d18{{.id = "no-complete-animation", .name = "No Complete Animation", .window = W, .desc = "Skips the end wall animation"}};
static Reg d19{{.id = "wave-trail-fix", .name = "Wave Trail Fix", .window = W, .desc = "Fixes the snapping of the wave trail"}};
#undef W

static bool levelPlayer(PlayerObject* p) {
	auto pl = PlayLayer::get();
	return pl && p->m_gameLayer == pl;
}

class $modify(C2Player, PlayerObject) {
	struct Fields {
		bool inverted = false;
	};
	void update(float dt) {
		auto f = m_fields.self();
		bool const lvl = levelPlayer(this);
		// undo last frame's inversion so GD computes its own state
		if (f->inverted && m_regularTrail) m_regularTrail->setVisible(!m_regularTrail->isVisible());
		f->inverted = false;
		PlayerObject::update(dt);
		if (!lvl) return;
		if (on("inversed-trail") && m_regularTrail) {
			m_regularTrail->setVisible(!m_regularTrail->isVisible());
			f->inverted = true;
		}
		if (on("trail-bug-fix") && m_regularTrail) m_regularTrail->m_fMinSeg = 0.1f;
		if (on("no-hide-trigger") && !on("hide-player") && !m_isDead) setVisible(true);
		if (on("no-dash-trail") && m_dashSpritesContainer) m_dashSpritesContainer->setVisible(false);
		if (on("wave-trail-fix") && m_isDart && m_waveTrail && !m_isDead) m_waveTrail->addPoint(getPosition());
	}

	void updatePlayerGlow() {
		PlayerObject::updatePlayerGlow();
		if (on("no-force-player-glow") && levelPlayer(this) && !GameManager::get()->m_playerGlow) {
			if (m_iconGlow) m_iconGlow->setVisible(false);
			if (m_vehicleGlow) m_vehicleGlow->setVisible(false);
		}
	}

	void togglePlayerScale(bool mini, bool noEffects) {
		PlayerObject::togglePlayerScale(mini, noEffects);
		if (on("spider-bug-fix") && m_isSpider && levelPlayer(this)) flipGravity(m_isUpsideDown, true);
	}

	void startDashing(DashRingObject* ring) {
		PlayerObject::startDashing(ring);
		if (!on("dash-orb-colour-split") || !ring || !m_dashFireSprite) return;
		// 1704 green dash orb, 1751 pink dash orb
		m_dashFireSprite->setColor(ring->m_objectID == 1751 ? ccColor3B{255, 70, 200} : ccColor3B{80, 255, 80});
	}
};

class $modify(C2Game, GJBaseGameLayer) {
	void lightningFlash(CCPoint from, CCPoint to, ccColor3B color, float lineWidth, float duration, int displacement, bool flash, float opacity) {
		GJBaseGameLayer::lightningFlash(from, to, color, lineWidth, duration, displacement, flash && !on("no-background-flash"), opacity);
	}
};

class $modify(C2Play, PlayLayer) {
	void addObject(GameObject* obj) {
		if (on("force-dont-fade")) obj->m_isDontFade = true;
		if (on("force-dont-enter")) obj->m_isDontEnter = true;
		if (on("force-objects-invisible")) obj->m_isInvisible = true;
		PlayLayer::addObject(obj);
	}
	void postUpdate(float dt) {
		PlayLayer::postUpdate(dt);
		static bool hid = false;
		bool const hide = on("hide-attempts") && (!opt<bool>("hide-attempts.practice", false) || m_isPracticeMode);
		if (m_attemptLabel && hide) m_attemptLabel->setVisible(false), hid = true;
		else if (m_attemptLabel && std::exchange(hid, false)) m_attemptLabel->setVisible(true);
		if (on("practice-pulse") && m_isPracticeMode) fakePulse();
	}
	// Practice music has no level audio to meter, so drive the pulse at a steady beat.
	void fakePulse() {
		auto fmod = FMODAudioEngine::get();
		if (fmod->m_pulse1 > 0.05f) return;
		float const v = 0.5f + 0.5f * float(std::sin(now() * 2 * 3.14159265 * 2.0));
		fmod->m_pulse1 = fmod->m_pulse2 = fmod->m_pulse3 = v;
	}
	void resetLevel() {
		PlayLayer::resetLevel();
		fixWaveTrail();
	}
	void loadFromCheckpoint(CheckpointObject* cp) {
		PlayLayer::loadFromCheckpoint(cp);
		fixWaveTrail();
	}
	void fixWaveTrail() {
		if (!on("wave-trail-bug-fix")) return;
		for (auto p : {m_player1, m_player2})
			if (p && p->m_isDart && p->m_waveTrail) {
				p->m_waveTrail->reset();
				p->m_waveTrail->setVisible(true);
				p->activateStreak();
			}
	}
	void playEndAnimationToPos(CCPoint pos) {
		if (on("no-complete-animation")) return PlayLayer::levelComplete();
		PlayLayer::playEndAnimationToPos(pos);
	}
	void playPlatformerEndAnimationToPos(CCPoint pos, bool instant) {
		PlayLayer::playPlatformerEndAnimationToPos(pos, instant || on("no-complete-animation"));
	}
};

class $modify(GameStatsManager) {
	bool hasSecretCoin(char const* key) {
		if (on("coins-show-uncollected") && PlayLayer::get()) return false;
		return GameStatsManager::hasSecretCoin(key);
	}
	bool hasUserCoin(char const* key) {
		if (on("coins-show-uncollected") && PlayLayer::get()) return false;
		return GameStatsManager::hasUserCoin(key);
	}
};

class $modify(GameManager) {
	bool getGameVariable(char const* key) {
		// "0060": use the dedicated mini icon for the mini cube
		if (on("mini-cube-icon") && std::string_view(key) == "0060") return true;
		return GameManager::getGameVariable(key);
	}
};

// Stable Pulse: keep the metered pulse values for 1/60 s at a time.
class $modify(FMODAudioEngine) {
	void update(float dt) {
		static double last = 0;
		float const p1 = m_pulse1, p2 = m_pulse2, p3 = m_pulse3;
		FMODAudioEngine::update(dt);
		if (!on("stable-pulse")) return;
		double const t = now();
		if (t - last < 1.0 / 60.0) {
			m_pulse1 = p1;
			m_pulse2 = p2;
			m_pulse3 = p3;
		} else {
			last = t;
		}
	}
};
