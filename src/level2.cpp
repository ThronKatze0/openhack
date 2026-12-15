// "Level" window, part 2: collision overrides, input remaps, practice/music helpers.
#include "game.hpp"
#include "ui.hpp"
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <windows.h>

using namespace geode::prelude;
using namespace om;

#define W "Level"
static Reg a1{{.id = "no-spikes", .name = "No Spikes", .window = W, .desc = "Ignores spike objects", .cheat = true}};
static Reg a2{{.id = "no-hitbox", .name = "No Hitbox", .window = W,
	.desc = "Disables all object hitboxes. Special objects are disabled", .cheat = true}};
static Reg a3{{.id = "no-solids", .name = "No Solids", .window = W,
	.desc = "Disables most solid hitboxes. Special objects still work", .cheat = true}};
static Reg a4{{.id = "force-block-type", .name = "Force Block Type", .window = W, .desc = "Treats all objects as if they were blocks", .cheat = true}};
static Reg a5{{.id = "everything-hurts", .name = "Everything Hurts", .window = W, .desc = "Owie", .cheat = true}};
static Reg a6{{.id = "freeze-player", .name = "Freeze Player", .window = W, .desc = "Freezes player movement", .cheat = true}};
static Reg a7{{.id = "ignore-esc", .name = "Ignore ESC", .window = W, .desc = "Stops the ESC key from exiting a level",
	.options = [] { optCheck("Block Menu Button", "ignore-esc.menu", false); }}};
static Reg a8{{.id = "corrective-music-sync", .name = "Corrective Music Sync", .window = W,
	.desc = "Syncs music to checked speed-portals, instead of only ones the player hit"}};
static Reg a9{{.id = "auto-ldm", .name = "Auto Low Detail Mode", .window = W,
	.desc = "Enabled low detail mode on by default for online levels"}};
static Reg a10{{.id = "auto-practice", .name = "Auto Practice Mode", .window = W, .desc = "Auto-enables practice mode"}};
static Reg a11{{.id = "void-click-fix", .name = "Void Click Bug Fix", .window = W,
	.desc = "Fixes clicks being voided after pausing during a click"}};
static Reg a12{{.id = "freeze-attempts", .name = "Freeze Attempts", .window = W, .desc = "Stops attempts from incrementing",
	.options = [] { optCheck("Freeze Session Attempts", "freeze-attempts.session", true); }}};
static Reg a13{{.id = "input-switch", .name = "P1/P2 Input Switch", .window = W, .desc = "Switches player 1 & 2's inputs"}};
static Reg a14{{.id = "input-mirror", .name = "P1/P2 Input Mirror", .window = W, .desc = "Players have identical inputs in 2 player mode"}};
static Reg a15{{.id = "checkpoint-lag-fix", .name = "Checkpoint Lag Fix", .window = W,
	.desc = "Fixes the lag spike after starting from a checkpoint/StartPos"}};
static Reg a16{{.id = "pause-countdown", .name = "Pause Countdown", .window = W, .desc = "Counts down after resuming",
	.options = [] {
		optFloat("Length", "pause-countdown.time", 3.f, 0.5f, 10.f, "%.1fs");
		optCheck("Click Buffering", "pause-countdown.buffer", true);
	}}};
static Reg a17{{.id = "high-fps-rotation-fix", .name = "High FPS Rotation Fix", .window = W,
	.desc = "Fixes ship/ufo/wave rotation on high fps, affects hitboxes", .cheat = true}};
static Reg a18{{.id = "auto-no-auto-retry", .name = "Auto No Auto-Retry", .window = W, .desc = "Disables auto retry after a certain %",
	.options = [] { optFloat("Disable At", "auto-no-auto-retry.at", 50.f, 0.f, 100.f, "%.0f%%"); }}};
static Reg a19{{.id = "reverse-inputs", .name = "Reverse Inputs", .window = W,
	.desc = "Treats clicks as releases and releases as clicks", .cheat = true}};
static Reg a20{{.id = "anti-crash-trigger", .name = "Anti Crash Trigger", .window = W,
	.desc = "Prevents certain types of crash triggers from crashing. Doesn't fix all crashes"}};
static Reg a21{{.id = "platformer-practice", .name = "Platformer Practice", .window = W, .desc = "Allows practice mode in platformer levels"}};
#undef W

static bool inLevel(GJBaseGameLayer* l) {
	return l && static_cast<GJBaseGameLayer*>(PlayLayer::get()) == l;
}

static void syncMusicToPlayer(PlayLayer* pl) {
	if (!pl->m_player1) return;
	float const t = pl->timeForPos(pl->m_player1->getPosition(), 0, 0, false, 0);
	auto fmod = FMODAudioEngine::get();
	if (fmod->isMusicPlaying(0)) fmod->setMusicTimeMS(unsigned(std::max(0.f, (t + pl->m_levelSettings->m_songOffset) * 1000.f)), true, 0);
}

static bool heldInput() {
	return (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_SPACE) | GetAsyncKeyState(VK_UP) | GetAsyncKeyState('W')) & 0x8000;
}

static int s_spawnDepth = 0;
static bool s_lagFix = false;
static double s_countdownEnd = 0;

class $modify(L2Game, GJBaseGameLayer) {
	// ---- collision overrides ----
	void collisionCheckObjects(PlayerObject* p, std::vector<GameObject*>* objs, int count, float dt) {
		if (!inLevel(this) || !objs) return GJBaseGameLayer::collisionCheckObjects(p, objs, count, dt);
		bool const noSolids = on("no-solids"), block = on("force-block-type"), hurts = on("everything-hurts");
		if (on("no-hitbox")) return;
		if (!noSolids && !block && !hurts) return GJBaseGameLayer::collisionCheckObjects(p, objs, count, dt);
		std::vector<GameObject*> list;
		std::vector<std::pair<GameObject*, GameObjectType>> changed;
		list.reserve(count);
		for (int i = 0; i < count && i < int(objs->size()); ++i) {
			auto o = (*objs)[i];
			if (!o) continue;
			auto const t = o->m_objectType;
			bool const solid = t == GameObjectType::Solid || t == GameObjectType::Slope;
			bool const hazard = t == GameObjectType::Hazard || t == GameObjectType::AnimatedHazard;
			if (noSolids && solid) continue;
			if (block && hazard) {
				changed.emplace_back(o, t);
				o->m_objectType = GameObjectType::Solid;
			} else if (hurts && solid) {
				changed.emplace_back(o, t);
				o->m_objectType = GameObjectType::Hazard;
			}
			list.push_back(o);
		}
		GJBaseGameLayer::collisionCheckObjects(p, &list, int(list.size()), dt);
		for (auto& [o, t] : changed) o->m_objectType = t;
	}

	// ---- inputs ----
	void handleButton(bool down, int button, bool p1) {
		if (!inLevel(this) || botInput()) return GJBaseGameLayer::handleButton(down, button, p1);
		if (on("reverse-inputs")) down = !down;
		if (on("input-switch")) p1 = !p1;
		GJBaseGameLayer::handleButton(down, button, p1);
		if (on("input-mirror") && m_gameState.m_isDualMode) GJBaseGameLayer::handleButton(down, button, !p1);
	}

	// ---- crash triggers: endless 0-delay spawn loops recurse until the stack overflows ----
	void spawnGroup(int g, bool ordered, double delay, std::vector<int> const& remap, int trig, int ctrl) {
		if (on("anti-crash-trigger") && s_spawnDepth > 200) return;
		++s_spawnDepth;
		GJBaseGameLayer::spawnGroup(g, ordered, delay, remap, trig, ctrl);
		--s_spawnDepth;
	}

	void update(float dt) {
		if (inLevel(this)) {
			if (std::exchange(s_lagFix, false) && on("checkpoint-lag-fix")) dt = std::min(dt, 1.f / 60.f);
			if (s_countdownEnd > now()) return; // pause countdown
		}
		GJBaseGameLayer::update(dt);
	}
};

class $modify(L2Player, PlayerObject) {
	struct Fields {
		float rotAcc = 0;
	};
	void update(float dt) {
		if (on("freeze-player") && m_gameLayer && inLevel(m_gameLayer)) return;
		PlayerObject::update(dt);
	}
	// At physics rates above 240/s GD's rotation easing runs too often; batch it into 240/s steps.
	void updateRotation(float dt) {
		if (!on("high-fps-rotation-fix") || !m_gameLayer || !inLevel(m_gameLayer)) return PlayerObject::updateRotation(dt);
		float& acc = m_fields->rotAcc;
		acc += dt;
		constexpr float STEP = 60.f / 240.f; // dt is in 60fps units
		if (acc < STEP) return;
		PlayerObject::updateRotation(acc);
		acc = 0;
	}
};

class $modify(L2Play, PlayLayer) {
	struct Fields {
		Ref<CCLabelBMFont> countdown;
	};

	bool init(GJGameLevel* level, bool useReplay) {
		if (!PlayLayer::init(level, useReplay)) return false;
		if (on("auto-practice") && !m_isPracticeMode) togglePracticeMode(true);
		return true;
	}

	void resetLevel() {
		int const attempts = m_attempts;
		int const levelAttempts = m_level ? m_level->m_attempts.value() : 0;
		PlayLayer::resetLevel();
		if (on("freeze-attempts")) {
			if (opt<bool>("freeze-attempts.session", true)) m_attempts = attempts;
			if (m_level) m_level->m_attempts = levelAttempts;
		}
		s_lagFix = m_startPosObject || (m_isPracticeMode && m_checkpointArray && m_checkpointArray->count());
		if (on("corrective-music-sync") && (m_startPosObject || m_isPracticeMode)) syncMusicToPlayer(this);
	}

	void loadFromCheckpoint(CheckpointObject* cp) {
		PlayLayer::loadFromCheckpoint(cp);
		s_lagFix = true;
	}

	void destroyPlayer(PlayerObject* p, GameObject* obj) {
		// No Spikes: hazards don't kill (the anticheat spike still does)
		if (on("no-spikes") && obj && obj != m_anticheatSpike && obj->m_objectType == GameObjectType::Hazard) return;
		if (!on("auto-no-auto-retry") || getCurrentPercent() < opt<float>("auto-no-auto-retry.at", 50.f))
			return PlayLayer::destroyPlayer(p, obj);
		auto gm = GameManager::get();
		bool const retry = gm->getGameVariable("0026");
		gm->setGameVariable("0026", false);
		PlayLayer::destroyPlayer(p, obj);
		gm->setGameVariable("0026", retry);
	}

	void resume() {
		PlayLayer::resume();
		if (on("corrective-music-sync")) syncMusicToPlayer(this);
		// a release that happened while paused never reached the game; deliver it now
		if (on("void-click-fix")) {
			if (!heldInput())
				for (bool p1 : {true, false}) {
					auto pl = p1 ? m_player1 : m_player2;
					if (pl && pl->m_holdingButtons[1]) handleButton(false, 1, p1);
				}
		}
		if (on("pause-countdown") && m_started && !m_player1->m_isDead) startCountdown();
	}

	void startCountdown() {
		float const secs = opt<float>("pause-countdown.time", 3.f);
		s_countdownEnd = now() + secs;
		FMODAudioEngine::get()->pauseAllMusic(true);
		auto f = m_fields.self();
		if (!f->countdown) {
			f->countdown = CCLabelBMFont::create("", "bigFont.fnt");
			f->countdown->setPosition(CCDirector::get()->getWinSize() / 2);
			m_uiLayer->addChild(f->countdown, 1000);
		}
		f->countdown->setVisible(true);
		schedule(schedule_selector(L2Play::tickCountdown), 0.f);
	}
	void tickCountdown(float) {
		auto f = m_fields.self();
		double const left = s_countdownEnd - now();
		if (m_isPaused) { // paused again: stop, resume() starts a new one
			s_countdownEnd = 0;
			f->countdown->setVisible(false);
			unschedule(schedule_selector(L2Play::tickCountdown));
			return;
		}
		if (left <= 0) {
			f->countdown->setVisible(false);
			unschedule(schedule_selector(L2Play::tickCountdown));
			FMODAudioEngine::get()->resumeAllMusic();
			// a click held through the countdown lands as a press
			if (opt<bool>("pause-countdown.buffer", true) && heldInput()) handleButton(true, 1, true);
			return;
		}
		f->countdown->setString(std::to_string(int(std::ceil(left))).c_str());
	}
};

class $modify(PauseLayer) {
	void keyBackClicked() {
		if (on("ignore-esc")) return;
		PauseLayer::keyBackClicked();
	}
	void onQuit(CCObject* s) {
		if (on("ignore-esc") && opt<bool>("ignore-esc.menu", false)) return;
		PauseLayer::onQuit(s);
	}
	// GD hides the practice button in platformer levels
	void customSetup() {
		auto pl = PlayLayer::get();
		if (!on("platformer-practice") || !pl || !pl->m_isPlatformer) return PauseLayer::customSetup();
		pl->m_isPlatformer = false;
		auto const len = pl->m_level->m_levelLength;
		pl->m_level->m_levelLength = 0;
		PauseLayer::customSetup();
		pl->m_level->m_levelLength = len;
		pl->m_isPlatformer = true;
	}
};

class $modify(LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (on("auto-ldm") && level && level->m_lowDetailMode) level->m_lowDetailModeToggled = true;
		return LevelInfoLayer::init(level, challenge);
	}
};
