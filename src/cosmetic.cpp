// "Cosmetic" window.
#include "ui.hpp"
#include <Geode/modify/AnimatedGameObject.hpp>
#include <Geode/modify/CCCircleWave.hpp>
#include <Geode/modify/CCMotionStreak.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <random>

using namespace geode::prelude;
using namespace om;

#define W "Cosmetic"
static Reg r1{{.id = "accurate-percentage", .name = "Accurate Percentage", .window = W,
	.desc = "Allows for decimals in the level percentage",
	.options = [] { optInt("Decimals", "accurate-percentage.decimals", 2, 0, 6); }}};
static Reg r2{{.id = "ball-rotation-bug", .name = "Ball Rotation Bug", .window = W,
	.desc = "Brings back the ball rotation bug when entering a portal mid ball animation", .cheat = true}};
static Reg r3{{.id = "classic-particles", .name = "Classic Particles", .window = W,
	.desc = "Restores classic mini particles that followed the player", .cheat = true}};
static Reg r4{{.id = "classic-pulse", .name = "Classic Pulse", .window = W,
	.desc = "Pulse objects with the raw music level instead of 2.2's smoothed one"}};
static Reg r5{{.id = "classic-wave-trail", .name = "Classic Wave Trail", .window = W,
	.desc = "Thin, non-pulsing wave trail like 2.1"}};
static Reg r6{{.id = "coin-shower", .name = "Coin Shower", .window = W,
	.desc = "Rains coins when you complete a level"}};
static Reg r7{{.id = "frozen-animations", .name = "Frozen Animations", .window = W,
	.desc = "Stops animated objects from animating"}};
static Reg r8{{.id = "hide-pause-button", .name = "Hide Pause Button", .window = W,
	.desc = "Hides the pause button when the in-game cursor is enabled", .cheat = true}};
static Reg r9{{.id = "hide-pause-menu", .name = "Hide Pause Menu", .window = W,
	.desc = "Hides the pause menu, helpful for taking screenshots of levels", .cheat = true,
	.changed = [](bool v) {
		if (auto pl = PlayLayer::get())
			if (auto pause = pl->getParent()->getChildByType<PauseLayer>(0)) pause->setVisible(!v);
	}}};
static Reg r10{{.id = "hide-player", .name = "Hide Player", .window = W, .desc = "Hides the player", .cheat = true,
	.options = [] {
		optCheck("Player 1", "hide-player.p1", true);
		optCheck("Player 2", "hide-player.p2", true);
	}}};
static Reg r11{{.id = "icon-randomiser", .name = "Icon Randomiser", .window = "Icons",
	.desc = "Random icons and colours every attempt",
	.options = [] {
		optCheck("Icons", "icon-randomiser.icons", true);
		ImGui::Indent();
		for (auto m : {"Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"})
			optCheck(m, fmt::format("icon-randomiser.mode.{}", m), true);
		optCheck("Locked Icons", "icon-randomiser.locked", true);
		ImGui::Unindent();
		optCheck("Colours", "icon-randomiser.colours", true);
		optCheck("Same Dual Colour", "icon-randomiser.same-dual", false);
	}}};
static Reg r12{{.id = "no-camera", .name = "No Camera", .window = W, .desc = "Disables camera movement triggers", .cheat = true}};
static Reg r13{{.id = "no-camera-zoom", .name = "No Camera Zoom", .window = W, .desc = "Disables camera zoom triggers", .cheat = true}};
static Reg r14{{.id = "no-circle-effect", .name = "No Circle Effect", .window = W,
	.desc = "Removes effect circles from orb, portal & pad activations"}};
static Reg r15{{.id = "no-dash-fire", .name = "No Dash Fire", .window = W, .desc = "Removes the dash orb fire"}};
static Reg r16{{.id = "no-death-effect", .name = "No Death Effect", .window = W, .desc = "No visual effects on death", .cheat = true}};
static Reg r17{{.id = "no-do-not-flip", .name = "No Do Not Flip", .window = W,
	.desc = "Stops flipping attempt & level complete text", .cheat = true}};
static Reg r18{{.id = "no-end-shake", .name = "No End Shake", .window = W, .desc = "No camera shake on the end wall"}};
static Reg r19{{.id = "no-ghost-trail", .name = "No Ghost Trail", .window = W, .desc = "Disables player ghost trail triggers"}};
static Reg r20{{.id = "no-glow", .name = "No Glow", .window = W, .desc = "Disables objects glow"}};
static Reg r21{{.id = "no-mirror", .name = "No Mirror", .window = W, .desc = "Disables mirror portals", .cheat = true}};
static Reg r22{{.id = "no-new-best-popup", .name = "No New Best Popup", .window = W, .desc = "Disable the new best popup"}};
static Reg r23{{.id = "no-orb-ring", .name = "No Orb Ring", .window = W, .desc = "Disables orb ring effect when touching it"}};
static Reg r24{{.id = "no-particles", .name = "No Particles", .window = W, .desc = "Disables the particle system (mostly)", .cheat = true,
	.options = [] { optCheck("Only in levels", "no-particles.levels", false); }}};
static Reg r25{{.id = "no-particles-classic", .name = "No Particles Classic", .window = W,
	.desc = "Stops particles from being emitted at all", .cheat = true}};
static Reg r26{{.id = "no-portal-circle", .name = "No Portal Circle", .window = W, .desc = "Removes the circle when entering portals"}};
static Reg r27{{.id = "no-portal-lightning", .name = "No Portal Lightning", .window = W,
	.desc = "Disables portal lightning from size-changing portals", .cheat = true}};
static Reg r28{{.id = "no-pulse", .name = "No Pulse", .window = W, .desc = "Disables pulsing on objects", .cheat = true}};
static Reg r29{{.id = "no-respawn-flash", .name = "No Respawn Flash", .window = W,
	.desc = "Disables the respawn flash & circle effect.", .cheat = true}};
static Reg r30{{.id = "no-robot-fire", .name = "No Robot Fire", .window = W, .desc = "Hides robot boost fire"}};
static Reg r31{{.id = "no-shaders", .name = "No Shaders", .window = W, .desc = "Disables in-level shaders", .cheat = true}};
static Reg r32{{.id = "no-shake", .name = "No Shake", .window = W, .desc = "Disables shake triggers", .cheat = true}};
static Reg r33{{.id = "no-spider-dash", .name = "No Spider Dash", .window = W, .desc = "Disables spider dash trail when teleporting"}};
static Reg r34{{.id = "no-swing-fire", .name = "No Swing Fire", .window = W, .desc = "Hides the swing's fire"}};
static Reg r35{{.id = "no-trail", .name = "No Trail", .window = W, .desc = "Sets the trail to always off", .cheat = true}};
static Reg r36{{.id = "no-wave-pulse", .name = "No Wave Pulse", .window = W, .desc = "Disables wave pulsing", .cheat = true}};
static Reg r37{{.id = "no-wave-trail", .name = "No Wave Trail", .window = W,
	.desc = "Disables the hard wave trail, standard trail remains", .cheat = true}};
static Reg r38{{.id = "no-trail-behind-wave", .name = "No Trail Behind Wave", .window = W,
	.desc = "Disables default player trail behind the wave trail", .cheat = true}};
static Reg r39{{.id = "player1-on-top", .name = "Player 1 on Top", .window = W, .desc = "Draws player 1 above player 2"}};
static Reg r40{{.id = "player-on-top", .name = "Player on Top", .window = W, .desc = "Draws the players above every object"}};
static Reg r41{{.id = "show-total-attempts", .name = "Show Total Attempts", .window = W,
	.desc = "Replaces in-level attempt counter with total attempts"}};
static Reg r42{{.id = "solid-wave-trail", .name = "Solid Wave Trail", .window = W,
	.desc = "No blending on the wave trail, like the black & white trail", .cheat = true}};
static Reg r43{{.id = "startpos-reset-camera", .name = "StartPos Reset Camera", .window = W,
	.desc = "Force resets each StartPosition's camera", .cheat = true}};
static Reg r44{{.id = "stop-triggers-on-death", .name = "Stop Triggers on Death", .window = W,
	.desc = "Stops move/rotation triggers on death so you can see what killed you"}};
static Reg r45{{.id = "trail-always-on", .name = "Trail Always On", .window = W, .desc = "Sets the trail to always on"}};
static Reg r46{{.id = "trail-cutting", .name = "Trail Cutting", .window = W, .desc = "Brings back the trail cutting bug", .cheat = true}};
static Reg r47{{.id = "wave-pulse-size", .name = "Wave Pulse Size", .window = W,
	.desc = "Changes the wave pulse size multiplier", .cheat = true,
	.options = [] { optFloat("Size", "wave-pulse-size.value", 1.f, 0.f, 5.f, "%.2fx"); }}};
static Reg r48{{.id = "wave-trail-on-death", .name = "Wave Trail on Death", .window = W, .desc = "Keeps wave trail visible on death"}};
#undef W

static bool inLevel(PlayerObject* p) {
	auto pl = PlayLayer::get();
	return pl && p->m_gameLayer == pl;
}

// ---- player visuals, applied every physics step ----------------------------------------------

class $modify(CosPlayer, PlayerObject) {
	void update(float dt) {
		PlayerObject::update(dt);
		if (!m_gameLayer || m_gameLayer != PlayLayer::get()) return;
		static bool& noDashFire = on("no-dash-fire");
		static bool& noRobotFire = on("no-robot-fire");
		static bool& noSwingFire = on("no-swing-fire");
		static bool& noTrail = on("no-trail");
		static bool& trailOn = on("trail-always-on");
		static bool& noWaveTrail = on("no-wave-trail");
		static bool& noBehind = on("no-trail-behind-wave");
		static bool& solid = on("solid-wave-trail");
		static bool& classicParticles = on("classic-particles");

		if (noDashFire && m_dashFireSprite) m_dashFireSprite->setVisible(false);
		if (noRobotFire && m_robotFire) m_robotFire->setVisible(false);
		if (noSwingFire)
			for (auto f : {m_swingFireMiddle, m_swingFireBottom, m_swingFireTop})
				if (f) f->setVisible(false);
		if (m_regularTrail) {
			if (noTrail || (noBehind && m_isDart)) m_regularTrail->setVisible(false);
			else if (trailOn) {
				m_alwaysShowStreak = true;
				m_regularTrail->setVisible(true);
			}
		}
		if (m_waveTrail) {
			if (noWaveTrail) m_waveTrail->setVisible(false);
			if (solid) m_waveTrail->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
		}
		if (classicParticles && m_trailingParticles && !m_isDead) {
			m_trailingParticles->setVisible(true);
			if (!m_trailingParticles->isActive()) m_trailingParticles->resetSystem();
		}
	}

	void playDeathEffect() {
		if (!on("no-death-effect") || !inLevel(this)) PlayerObject::playDeathEffect();
	}
	void playSpawnEffect() {
		if (!on("no-respawn-flash") || !inLevel(this)) PlayerObject::playSpawnEffect();
	}
	void playSpiderDashEffect(CCPoint from, CCPoint to) {
		if (!on("no-spider-dash")) PlayerObject::playSpiderDashEffect(from, to);
	}
	void spawnPortalCircle(ccColor3B color, float radius) {
		if (!on("no-portal-circle")) PlayerObject::spawnPortalCircle(color, radius);
	}
	void toggleGhostEffect(GhostType type) {
		PlayerObject::toggleGhostEffect(on("no-ghost-trail") ? GhostType::Disabled : type);
	}

	// Ball rotation bug: leaving ball mode mid-roll keeps the rolled angle.
	void switchedToMode(GameObjectType type) {
		float const rot = getRotation();
		bool const wasBall = m_isBall;
		PlayerObject::switchedToMode(type);
		if (on("ball-rotation-bug") && wasBall && !m_isBall) setRotation(rot);
	}

	void playerDestroyed(bool noEffects) {
		PlayerObject::playerDestroyed(noEffects);
		if (on("wave-trail-on-death") && m_waveTrail && m_isDart) {
			m_waveTrail->stopAllActions();
			m_waveTrail->setOpacity(255);
			m_waveTrail->setVisible(true);
		}
	}
};

class $modify(HardStreak) {
	void updateStroke(float dt) {
		if (on("no-wave-pulse") || on("classic-wave-trail")) m_pulseSize = 1.f;
		else if (on("wave-pulse-size")) m_pulseSize *= opt<float>("wave-pulse-size.value", 1.f);
		HardStreak::updateStroke(dt);
	}
};

class $modify(CCMotionStreak) {
	// Trail cutting: the streak only samples at 60Hz, so fast turns cut corners like pre-2.2.
	void update(float dt) {
		if (!on("trail-cutting") || !PlayLayer::get()) return CCMotionStreak::update(dt);
		auto f = static_cast<CCMotionStreak*>(this);
		static std::unordered_map<CCMotionStreak*, float> acc;
		float& a = acc[f];
		a += dt;
		if (a < 1.f / 60.f) return;
		CCMotionStreak::update(a);
		a = 0;
	}
};

// ---- particles / circles -----------------------------------------------------------------

class $modify(CCParticleSystemQuad) {
	void draw() {
		if (on("no-particles") && (!opt<bool>("no-particles.levels", false) || PlayLayer::get())) return;
		CCParticleSystemQuad::draw();
	}
};

class $modify(CCParticleSystem) {
	bool addParticle() {
		if (on("no-particles-classic")) return false;
		return CCParticleSystem::addParticle();
	}
};

class $modify(CCCircleWave) {
	void draw() {
		if (on("no-circle-effect") && PlayLayer::get()) return;
		CCCircleWave::draw();
	}
};

class $modify(AnimatedGameObject) {
	void playAnimation(int type) {
		if (!on("frozen-animations")) AnimatedGameObject::playAnimation(type);
	}
	void updateObjectAnimation() {
		if (!on("frozen-animations")) AnimatedGameObject::updateObjectAnimation();
	}
};

// ---- game layer ------------------------------------------------------------------------------

class $modify(CosGameLayer, GJBaseGameLayer) {
	void shakeCamera(float duration, float strength, float interval) {
		if (on("no-shake")) return;
		if (on("no-end-shake") && m_levelEndAnimationStarted) return;
		GJBaseGameLayer::shakeCamera(duration, strength, interval);
	}
	void lightningFlash(CCPoint from, CCPoint to, ccColor3B color, float lineWidth, float duration, int displacement, bool flash, float opacity) {
		if (!on("no-portal-lightning"))
			GJBaseGameLayer::lightningFlash(from, to, color, lineWidth, duration, displacement, flash, opacity);
	}
	void toggleFlipped(bool flip, bool noEffects) {
		GJBaseGameLayer::toggleFlipped(on("no-mirror") ? false : flip, noEffects);
	}
	void updateZoom(float zoom, float duration, int easing, float rate, int uniqueID, int controlID) {
		if (!on("no-camera-zoom")) GJBaseGameLayer::updateZoom(zoom, duration, easing, rate, uniqueID, controlID);
	}
	void updateCameraOffsetX(float offset, float duration, int easing, float rate, int uniqueID, int controlID) {
		if (!on("no-camera")) GJBaseGameLayer::updateCameraOffsetX(offset, duration, easing, rate, uniqueID, controlID);
	}
	void updateCameraOffsetY(float offset, float duration, int easing, float rate, int uniqueID, int controlID) {
		if (!on("no-camera")) GJBaseGameLayer::updateCameraOffsetY(offset, duration, easing, rate, uniqueID, controlID);
	}
	void updateStaticCameraPos(CCPoint pos, bool staticX, bool staticY, bool smooth, float time, int easing, float rate) {
		if (!on("no-camera")) GJBaseGameLayer::updateStaticCameraPos(pos, staticX, staticY, smooth, time, easing, rate);
	}
	void triggerShaderCommand(ShaderGameObject* obj) {
		if (!on("no-shaders")) GJBaseGameLayer::triggerShaderCommand(obj);
	}

	bool frozen() { return on("stop-triggers-on-death") && m_player1 && m_player1->m_isDead; }
	void processMoveActionsStep(float dt, bool visible) {
		if (!frozen()) GJBaseGameLayer::processMoveActionsStep(dt, visible);
	}
	void processRotationActions() {
		if (!frozen()) GJBaseGameLayer::processRotationActions();
	}
	void processTransformActions(bool visible) {
		if (!frozen()) GJBaseGameLayer::processTransformActions(visible);
	}
	void processAreaActions(float dt, bool visible) {
		if (!frozen()) GJBaseGameLayer::processAreaActions(dt, visible);
	}
	void processFollowActions() {
		if (!frozen()) GJBaseGameLayer::processFollowActions();
	}
	void processPlayerFollowActions(float dt) {
		if (!frozen()) GJBaseGameLayer::processPlayerFollowActions(dt);
	}
	void processAdvancedFollowActions(float dt) {
		if (!frozen()) GJBaseGameLayer::processAdvancedFollowActions(dt);
	}

	void loadStartPosObject(StartPosObject* sp) {
		if (on("startpos-reset-camera") && sp && sp->m_startSettings) sp->m_startSettings->m_resetCamera = true;
		GJBaseGameLayer::loadStartPosObject(sp);
	}

	void update(float dt) {
		static bool& noPulse = on("no-pulse");
		static bool& classicPulse = on("classic-pulse");
		auto fmod = FMODAudioEngine::get();
		if (noPulse) fmod->m_pulse1 = fmod->m_pulse2 = fmod->m_pulse3 = 0.f;
		else if (classicPulse) fmod->m_pulse2 = fmod->m_pulse3 = fmod->m_pulse1;
		GJBaseGameLayer::update(dt);
	}
};

// ---- play layer --------------------------------------------------------------------------

static ccColor3B randomColor(std::mt19937& rng) {
	auto gm = GameManager::get();
	return gm->colorForIdx(std::uniform_int_distribution<int>(0, 106)(rng));
}

class $modify(CosPlayLayer, PlayLayer) {
	struct Fields {
		bool hidP1 = false, hidP2 = false, hidPause = false;
		bool showered = false;
	};

	void updateProgressbar() {
		PlayLayer::updateProgressbar();
		if (on("accurate-percentage") && !m_isPlatformer && m_percentageLabel) {
			int const d = opt<int>("accurate-percentage.decimals", 2);
			m_percentageLabel->setString(fmt::format("{:.{}f}%", getCurrentPercent(), d).c_str());
		}
	}

	void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
		if (!on("no-new-best-popup")) PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
	}

	void updateAttempts() {
		PlayLayer::updateAttempts();
		if (on("show-total-attempts") && m_attemptLabel)
			m_attemptLabel->setString(fmt::format("Attempt {}", m_level->m_attempts.value()).c_str());
	}

	void resetLevel() {
		PlayLayer::resetLevel();
		m_fields->showered = false;
		if (on("show-total-attempts") && m_attemptLabel)
			m_attemptLabel->setString(fmt::format("Attempt {}", m_level->m_attempts.value()).c_str());
		if (on("icon-randomiser")) randomiseIcons();
	}

	void randomiseIcons() {
		static std::mt19937 rng{std::random_device{}()};
		auto rnd = [](int n) { return std::uniform_int_distribution<int>(1, n)(rng); };
		auto gm = GameManager::get();
		for (auto p : {m_player1, m_player2}) {
			if (!p) continue;
			if (opt<bool>("icon-randomiser.icons", true)) {
				// random icon of a type, optionally only from unlocked ones; 0 = leave as is
				auto pick = [&](IconType t, char const* mode) {
					if (!opt<bool>(fmt::format("icon-randomiser.mode.{}", mode), true)) return 0;
					int const n = gm->countForType(t);
					bool const locked = opt<bool>("icon-randomiser.locked", true);
					for (int tries = 0; tries < 64; ++tries) {
						int const id = rnd(n);
						if (locked || gm->isIconUnlocked(id, t)) return id;
					}
					return 0;
				};
				if (int i = pick(IconType::Cube, "Cube")) p->updatePlayerFrame(i);
				if (p->m_isShip) if (int i = pick(IconType::Ship, "Ship")) p->updatePlayerShipFrame(i);
				if (p->m_isBall) if (int i = pick(IconType::Ball, "Ball")) p->updatePlayerRollFrame(i);
				if (p->m_isBird) if (int i = pick(IconType::Ufo, "UFO")) p->updatePlayerBirdFrame(i);
				if (p->m_isDart) if (int i = pick(IconType::Wave, "Wave")) p->updatePlayerDartFrame(i);
				if (p->m_isRobot) if (int i = pick(IconType::Robot, "Robot")) p->updatePlayerRobotFrame(i);
				if (p->m_isSpider) if (int i = pick(IconType::Spider, "Spider")) p->updatePlayerSpiderFrame(i);
				if (p->m_isSwing) if (int i = pick(IconType::Swing, "Swing")) p->updatePlayerSwingFrame(i);
			}
			if (opt<bool>("icon-randomiser.colours", true)) {
				static ccColor3B c1, c2;
				if (p == m_player1 || !opt<bool>("icon-randomiser.same-dual", false)) {
					c1 = randomColor(rng);
					c2 = randomColor(rng);
				}
				p->setColor(c1);
				p->setSecondColor(c2);
			}
		}
	}

	void flipArt(bool flip) {
		PlayLayer::flipArt(flip);
		if (on("no-do-not-flip") && m_attemptLabel) m_attemptLabel->setScaleX(std::abs(m_attemptLabel->getScaleX()));
	}

	void showCompleteText() {
		PlayLayer::showCompleteText();
		if (on("coin-shower") && !m_fields->showered) {
			m_fields->showered = true;
			coinShower();
		}
	}

	void coinShower() {
		auto win = CCDirector::get()->getWinSize();
		static std::mt19937 rng{std::random_device{}()};
		std::uniform_real_distribution<float> x(0, win.width), d(1.2f, 2.6f), r(-720, 720);
		for (int i = 0; i < 60; ++i) {
			auto coin = CCSprite::createWithSpriteFrameName(i % 3 ? "GJ_coinsIcon2_001.png" : "GJ_coinsIcon_001.png");
			if (!coin) continue;
			coin->setPosition({x(rng), win.height + 20 + i * 6.f});
			coin->setZOrder(1000);
			float const t = d(rng);
			coin->runAction(CCSequence::create(CCSpawn::create(CCEaseIn::create(CCMoveBy::create(t, {0, -win.height - 80 - i * 6.f}), 1.6f),
				CCRotateBy::create(t, r(rng)), nullptr), CCRemoveSelf::create(), nullptr));
			this->getParent()->addChild(coin, 1000);
		}
	}

	void postUpdate(float dt) {
		PlayLayer::postUpdate(dt);
		auto f = m_fields.self();
		bool const hide = on("hide-player");
		auto apply = [](PlayerObject* p, bool want, bool& hid, bool restore) {
			if (!p) return;
			if (want) p->setVisible(false);
			else if (hid) p->setVisible(restore);
			hid = want;
		};
		apply(m_player1, hide && opt<bool>("hide-player.p1", true), f->hidP1, true);
		apply(m_player2, hide && opt<bool>("hide-player.p2", true), f->hidP2, m_gameState.m_isDualMode);
		if (m_uiLayer && m_uiLayer->m_pauseBtn) {
			bool const h = on("hide-pause-button");
			if (h) m_uiLayer->m_pauseBtn->setVisible(false);
			else if (f->hidPause) m_uiLayer->m_pauseBtn->setVisible(true);
			f->hidPause = h;
		}
		if (on("player-on-top")) {
			for (auto p : {m_player1, m_player2})
				if (p && p->getZOrder() < 5000) p->setZOrder(p == m_player1 && on("player1-on-top") ? 5001 : 5000);
		} else if (on("player1-on-top") && m_player1 && m_player2 && m_player1->getZOrder() <= m_player2->getZOrder()) {
			m_player1->setZOrder(m_player2->getZOrder() + 1);
		}
	}

	void addObject(GameObject* obj) {
		PlayLayer::addObject(obj);
		if (on("no-glow") && obj->m_glowSprite) obj->m_glowSprite->setVisible(false);
	}
};

class $modify(PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();
		if (on("hide-pause-menu")) setVisible(false);
	}
};
