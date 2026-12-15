// "Level" window.
#include "game.hpp"
#include "ui.hpp"
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/utils/Keyboard.hpp>
#include <map>
#include <random>
#include <windows.h>

using namespace geode::prelude;
using namespace om;

Session& om::session() {
	static Session s;
	return s;
}

void om::recordClick() {
	auto& s = session();
	double const t = now();
	while (!s.clicks.empty() && t - s.clicks.front() > 1.0) s.clicks.pop_front();
	s.clicks.push_back(t);
	s.totalClicks++;
	s.maxCps = std::max<int>(s.maxCps, int(s.clicks.size()));
}

void hitboxOptions(); // hitboxes.cpp

#define W "Level"
static Reg l1{{.id = "zero-practice-complete", .name = "0% Practice Complete", .window = W,
	.desc = "Completes a level if you beat it in 1 practice attempt", .cheat = true}};
static Reg l2{{.id = "pause-buffering", .name = "Allow Pause Buffering", .window = W,
	.desc = "A click held while unpausing counts as a press"}};
static Reg l3{{.id = "all-modes-platformer", .name = "All Modes Platformer", .window = W,
	.desc = "Enabled all modes in platformer levels", .cheat = true}};
static Reg l4{{.id = "auto-clicker", .name = "Auto Clicker", .window = W, .desc = "Automates clicking in fixed intervals", .cheat = true,
	.options = [] {
		optInt("Click length (ticks)", "auto-clicker.hold", 2, 1, 240);
		optInt("Release length (ticks)", "auto-clicker.release", 2, 1, 240);
		optCheck("Player 1", "auto-clicker.p1", true);
		optCheck("Player 2", "auto-clicker.p2", false);
	}}};
static Reg l5{{.id = "auto-deafen", .name = "Auto Deafen", .window = W, .desc = "Deafens user in Discord after a certain %", .cheat = true,
	.options = [] {
		ui::keyRow("deafkey", "Deafen keybind: ", opt<int>("auto-deafen.key", 0), ImGui::GetFontSize() * 12);
		optFloat("Deafen at", "auto-deafen.at", 50.f, 0.f, 100.f, "%.0f%%");
		optFloat("Undeafen at", "auto-deafen.until", 100.f, 0.f, 100.f, "%.0f%%");
		optCheck("Undeafen on death", "auto-deafen.undeafen-death", true);
		optCheck("Undeafen on pause", "auto-deafen.undeafen-pause", false);
		optCheck("Deafen in practice", "auto-deafen.practice", false);
		optCheck("Deafen with StartPos", "auto-deafen.startpos", false);
	}}};
static Reg l6{{.id = "auto-kill", .name = "Auto Kill", .window = W, .desc = "Kills the player", .cheat = true,
	.options = [] { optFloat("Kill At", "auto-kill.at", 50.f, 0.f, 100.f, "%.2f%%"); }}};
static Reg l7{{.id = "auto-music-sync", .name = "Auto Music Sync", .window = W,
	.desc = "Corrects music after a desync, only supports single-song and linear levels", .cheat = true,
	.options = [] {
		optInt("Desync Threshold (ms)", "auto-music-sync.ms", 50, 5, 1000);
		optCheck("Always use 2.2 Sync", "auto-music-sync.v22", false);
	}}};
static Reg l8{{.id = "auto-pickup-coins", .name = "Auto Pickup Coins", .window = W,
	.desc = "Automatically collects user & gold coins!", .cheat = true,
	.options = [] {
		optCheck("Coin 1", "auto-pickup-coins.1", true);
		optCheck("Coin 2", "auto-pickup-coins.2", true);
		optCheck("Coin 3", "auto-pickup-coins.3", true);
	}}};
static Reg l9{{.id = "auto-song-download", .name = "Auto Song Download", .window = W,
	.desc = "Automatically starts downloading songs when you open the level page", .cheat = true}};
static Reg l10{{.id = "click-between-frames", .name = "Click Between Frames", .window = W,
	.desc = "Inputs land at the exact time they happened instead of the next frame"}};
static Reg l11{{.id = "click-between-steps", .name = "Click Between Steps", .window = W,
	.desc = "Forces GD's click-between-steps input mode"}};
static Reg l12{{.id = "click-on-steps", .name = "Click on Steps", .window = W, .desc = "Forces GD's click-on-steps input mode"}};
static Reg l13{{.id = "checkpoint-limit-bypass", .name = "Checkpoint Limit Bypass", .window = W,
	.desc = "Bypasses 50 checkpoint limit", .cheat = true}};
static Reg l14{{.id = "collect-coins-in-practice", .name = "Collect Coins In Practice", .window = W,
	.desc = "Allows for coins & user-coins to be picked up in practice mode", .cheat = true}};
static Reg l15{{.id = "confirm-exit", .name = "Confirm Exit", .window = W, .desc = "Requires confirmation when exiting a level"}};
static Reg l16{{.id = "confirm-full-reset", .name = "Confirm Full Reset", .window = W, .desc = "Requires confirmation before fully resetting the level"}};
static Reg l17{{.id = "confirm-normal", .name = "Confirm Normal", .window = W, .desc = "Requires confirmation before exiting practice mode"}};
static Reg l18{{.id = "confirm-practice", .name = "Confirm Practice", .window = W, .desc = "Requires confirmation before entering practice mode"}};
static Reg l19{{.id = "confirm-reset", .name = "Confirm Reset", .window = W, .desc = "Requires confirmation before resetting the level"}};
static Reg l20{{.id = "force-ice", .name = "Force Ice", .window = W, .desc = "Every surface is ice", .cheat = true}};
static Reg l21{{.id = "force-platformer", .name = "Force Platformer", .window = W, .desc = "Enables platformer mode on all levels", .cheat = true}};
static Reg l22{{.id = "frame-stepper", .name = "Frame Stepper", .window = W,
	.desc = "Allows forwards and backwards stepping frame-by-frame", .cheat = true,
	.options = [] {
		float const w = ImGui::GetFontSize() * 12;
		ui::keyRow("adv", "Advance keybind: ", opt<int>("frame-stepper.advance", KEY_C), w);
		ui::keyRow("back", "Retreat keybind: ", opt<int>("frame-stepper.retreat", KEY_X), w);
		ui::keyRow("tog", "Toggle keybind: ", opt<int>("frame-stepper.toggle", KEY_F), w);
	}}};
static Reg l23{{.id = "hitbox-multiplier", .name = "Hitbox Multiplier", .window = W, .desc = "Changes the size of hitboxes", .cheat = true,
	.options = [] {
		optFloat("Solids", "hitbox-multiplier.solids", 1.f, 0.f, 5.f, "%.2fx");
		optFloat("Hazards", "hitbox-multiplier.hazards", 1.f, 0.f, 5.f, "%.2fx");
		optFloat("Saws", "hitbox-multiplier.saws", 1.f, 0.f, 5.f, "%.2fx");
		optFloat("Specials", "hitbox-multiplier.specials", 1.f, 0.f, 5.f, "%.2fx");
	}}};
static Reg l24{{.id = "instant-complete", .name = "Instant Complete", .window = W, .desc = "Teleports the player to the end of a level", .cheat = true}};
static Reg l25{{.id = "jumpscare", .name = "Jumpscare", .window = W, .desc = "Boo", .cheat = true,
	.options = [] {
		optFloat("Probability", "jumpscare.chance", 10.f, 0.f, 100.f, "%.0f%%");
		optFloat("Jumpscare after", "jumpscare.after", 50.f, 0.f, 100.f, "%.0f%%");
		optCheck("Only from 0%", "jumpscare.zero", true);
		ImGui::TextDisabled("Custom image: <save dir>/jumpscare.png");
	}}};
static Reg l26{{.id = "jump-hack", .name = "Jump Hack", .window = W, .desc = "Allows for jumping in mid-air", .cheat = true}};
static Reg l27{{.id = "noclip", .name = "Noclip", .window = W, .desc = "Makes the player invincible.", .cheat = true,
	.options = [] {
		optCheck("Player 1", "noclip.p1", true);
		optCheck("Player 2", "noclip.p2", true);
		optCheck("Safe Mode", "noclip.safe", false);
		optCheck("Tint on death", "noclip.tint", false);
		optColor("Tint colour", "noclip.tint-color", {255, 0, 0});
	}}};
static Reg l28{{.id = "noclip-limits", .name = "Noclip Limits", .window = W,
	.desc = "Kills the player after certain accuracy thresholds, requires Noclip", .cheat = true,
	.options = [] {
		optCheck("Accuracy limit", "noclip-limits.acc", true);
		optFloat("Accuracy", "noclip-limits.acc-value", 90.f, 0.f, 100.f, "%.2f%%");
		optCheck("Death limit", "noclip-limits.deaths", false);
		optInt("Deaths", "noclip-limits.deaths-value", 10, 1, 10000);
	}}};
static Reg l29{{.id = "no-collision", .name = "No Collision", .window = W, .desc = "The player passes through every object", .cheat = true}};
static Reg l30{{.id = "pause-during-complete", .name = "Pause During Complete", .window = W,
	.desc = "Lets you pause during the level complete animation"}};
static Reg l31{{.id = "practice-bug-fix", .name = "Practice Bug Fix", .window = W,
	.desc = "Saves & restores player velocity in practice mode",
	.options = [] {
		optCheck("Mirror Fix", "practice-bug-fix.mirror", true);
		optCheck("Noclip Accuracy", "practice-bug-fix.noclip", true);
	}}};
static Reg l32{{.id = "practice-music", .name = "Practice Music", .window = W,
	.desc = "Unlocks the practice music sync settings", .cheat = true}};
static Reg l33{{.id = "random-seed", .name = "Random Seed", .window = W,
	.desc = "Makes random triggers consistent across attempts (including practice)", .cheat = true,
	.options = [] { optInt("Seed", "random-seed.value", 1, 0, INT_MAX); }}};
static Reg l34{{.id = "replay-last-checkpoint", .name = "Replay Last Checkpoint", .window = W,
	.desc = "Respawn from your last practice mode checkpoint after completing a level"}};
static Reg l35{{.id = "respawn-time", .name = "Respawn Time", .window = W, .desc = "Changes player respawn time", .cheat = true,
	.options = [] { optFloat("Respawn Time", "respawn-time.value", 1.f, 0.f, 5.f, "%.2fs"); }}};
static Reg l36{{.id = "shipcopter", .name = "Shipcopter", .window = W, .desc = "The ship spins like a rotor", .cheat = true}};
static Reg l37{{.id = "show-hitboxes", .name = "Show Hitboxes", .window = W, .desc = "Visualises level hitboxes", .cheat = true,
	.options = [] { hitboxOptions(); }}};
static Reg l38{{.id = "show-hitboxes-on-death", .name = "Show Hitboxes on Death", .window = W,
	.desc = "Visualises level hitboxes, only on death", .cheat = true}};
static Reg l39{{.id = "show-hitboxes-trail", .name = "Show Hitboxes Trail", .window = W,
	.desc = "Shows a trail of where your player hitbox went during an attempt", .cheat = true,
	.options = [] {
		optInt("Trail length (steps)", "show-hitboxes-trail.len", 240, 1, 100000);
		optCheck("Uncapped length in Editor", "show-hitboxes-trail.editor", false);
	}}};
static Reg l40{{.id = "show-layout", .name = "Show Layout", .window = W, .desc = "Removes all decoration and colour from levels", .cheat = true}};
static Reg l41{{.id = "show-trajectory", .name = "Show Trajectory", .window = W,
	.desc = "Predicts the future path of the player, not 100% accurate", .cheat = true,
	.options = [] {
		optInt("Draw length (steps)", "show-trajectory.len", 240, 10, 2000);
		optCheck("Performance mode", "show-trajectory.perf", false);
	}}};
static Reg l42{{.id = "show-triggers", .name = "Show Triggers", .window = W, .desc = "Shows triggers in level", .cheat = true}};
static Reg l43{{.id = "smart-startpos", .name = "Smart StartPos", .window = W,
	.desc = "Automatically sets gamemode, speed, size & border for a StartPos", .cheat = true,
	.options = [] {
		optCheck("Gamemode", "smart-startpos.mode", true);
		optCheck("Speed", "smart-startpos.speed", true);
		optCheck("Size", "smart-startpos.size", true);
		optCheck("Mirror Portals", "smart-startpos.mirror", true);
		optCheck("Gravity", "smart-startpos.gravity", true);
		optCheck("Dual", "smart-startpos.dual", true);
	}}};
static Reg l45{{.id = "show-level-password", .name = "Show Level Password", .window = W, .desc = "Shows the level password on the level page"}};
static Reg l44{{.id = "startpos-switcher", .name = "StartPos Switcher", .window = W,
	.desc = "Lets you switch between multiple start positions in-level", .cheat = true,
	.options = [] {
		float const w = ImGui::GetFontSize() * 12;
		ui::keyRow("spl", "Previous StartPos: ", opt<int>("startpos-switcher.prev", KEY_Left), w);
		ui::keyRow("spr", "Next StartPos: ", opt<int>("startpos-switcher.next", KEY_Right), w);
		optCheck("Use A/D Keybinds", "startpos-switcher.ad", false);
		optCheck("Show Percentages", "startpos-switcher.pct", false);
		optCheck("Hide interface", "startpos-switcher.hide", false);
		optCheck("Don't ignore disabled", "startpos-switcher.disabled", false);
		optCheck("Switch after death", "startpos-switcher.after-death", false);
	}}};
#undef W

// ---- helpers -------------------------------------------------------------------------------

static bool s_forceKill = false;   // let destroyPlayer through noclip once
static bool s_storingCp = false;   // inside storeCheckpoint
static bool s_simulating = false;  // trajectory simulation running; block side effects
static int s_stepRequests = 0;     // frame stepper: +1 advance
static bool s_stepRetreat = false;
static bool s_stepPaused = true;

bool om::stepperPaused() { return on("frame-stepper") && s_stepPaused; }

static void sendKeyCombo(int encoded) {
	if (!encoded) return;
	int const mods = encoded >> 16, key = encoded & 0xffff;
	std::vector<INPUT> in;
	auto push = [&](WORD vk, bool up) {
		INPUT i{};
		i.type = INPUT_KEYBOARD;
		i.ki.wVk = vk;
		i.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
		in.push_back(i);
	};
	if (mods & KeyboardModifier::Control) push(VK_CONTROL, false);
	if (mods & KeyboardModifier::Shift) push(VK_SHIFT, false);
	if (mods & KeyboardModifier::Alt) push(VK_MENU, false);
	push(WORD(key), false);
	push(WORD(key), true);
	if (mods & KeyboardModifier::Alt) push(VK_MENU, true);
	if (mods & KeyboardModifier::Shift) push(VK_SHIFT, true);
	if (mods & KeyboardModifier::Control) push(VK_CONTROL, true);
	SendInput(UINT(in.size()), in.data(), sizeof(INPUT));
}

static bool s_deafened = false;
static void setDeafen(bool v) {
	if (v == s_deafened) return;
	s_deafened = v;
	sendKeyCombo(opt<int>("auto-deafen.key", 0)); // Discord's deafen bind toggles
}

// Portal ids for Smart StartPos.
enum class Portal { Mode, Speed, Size, Mirror, Gravity, Dual };
static std::optional<std::pair<Portal, int>> portalKind(int id) {
	switch (id) {
		case 12: return std::pair{Portal::Mode, 0};    // cube
		case 13: return std::pair{Portal::Mode, 1};    // ship
		case 47: return std::pair{Portal::Mode, 2};    // ball
		case 111: return std::pair{Portal::Mode, 3};   // ufo
		case 660: return std::pair{Portal::Mode, 4};   // wave
		case 745: return std::pair{Portal::Mode, 5};   // robot
		case 1331: return std::pair{Portal::Mode, 6};  // spider
		case 1933: return std::pair{Portal::Mode, 7};  // swing
		case 200: return std::pair{Portal::Speed, 0};  // 0.5x
		case 201: return std::pair{Portal::Speed, 1};  // 1x
		case 202: return std::pair{Portal::Speed, 2};  // 2x
		case 203: return std::pair{Portal::Speed, 3};  // 3x
		case 1334: return std::pair{Portal::Speed, 4}; // 4x
		case 99: return std::pair{Portal::Size, 0};
		case 101: return std::pair{Portal::Size, 1};
		case 45: return std::pair{Portal::Mirror, 1};
		case 46: return std::pair{Portal::Mirror, 0};
		case 10: return std::pair{Portal::Gravity, 0};
		case 11: return std::pair{Portal::Gravity, 1};
		case 286: return std::pair{Portal::Dual, 1};
		case 287: return std::pair{Portal::Dual, 0};
		default: return std::nullopt;
	}
}

// ---- GJBaseGameLayer (shared by play layer & editor playtest) -------------------------------

class $modify(LvlGame, GJBaseGameLayer) {
	struct Fields {
		int clickerTick = 0;
		bool clickerDown = false;
	};

	void handleButton(bool down, int button, bool p1) {
		if (s_simulating || replayOnButton(this, down, button, p1)) return;
		if (down && !botInput() && button == 1) recordClick();
		if (down && on("jump-hack"))
			for (auto p : {m_player1, m_player2})
				if (p) p->m_isOnGround = true;
		GJBaseGameLayer::handleButton(down, button, p1);
	}

	void processCommands(float dt, bool isHalfTick, bool isLastTick) {
		if (!s_simulating) {
			replayOnStep(this);
			if (on("auto-clicker") && m_started && !m_player1->m_isDead) autoClick();
		}
		GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
		if (!s_simulating) session().frame++;
	}

	void autoClick() {
		auto f = m_fields.self();
		int const len = f->clickerDown ? opt<int>("auto-clicker.hold", 2) : opt<int>("auto-clicker.release", 2);
		if (++f->clickerTick < len) return;
		f->clickerTick = 0;
		f->clickerDown = !f->clickerDown;
		botInput() = true;
		if (opt<bool>("auto-clicker.p1", true)) GJBaseGameLayer::handleButton(f->clickerDown, 1, true);
		if (opt<bool>("auto-clicker.p2", false)) GJBaseGameLayer::handleButton(f->clickerDown, 1, false);
		botInput() = false;
	}

	void loadLevelSettings() {
		GJBaseGameLayer::loadLevelSettings();
		if (on("force-platformer") && static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this) {
			m_isPlatformer = true;
			m_levelSettings->m_platformerMode = true;
		}
	}

	int checkCollisions(PlayerObject* p, float dt, bool ignoreDamage) {
		if (on("no-collision") && !s_simulating) return 0;
		return GJBaseGameLayer::checkCollisions(p, dt, ignoreDamage || s_simulating);
	}

	void collisionCheckObjects(PlayerObject* p, std::vector<GameObject*>* objs, int count, float dt) {
		bool const prev = m_isPracticeMode;
		if (on("collect-coins-in-practice") && !s_simulating) m_isPracticeMode = false;
		// saws collide by radius, not by their rect: scale it for the duration of the check
		float const saws = on("hitbox-multiplier") && objs ? opt<float>("hitbox-multiplier.saws", 1.f) : 1.f;
		std::vector<std::pair<GameObject*, float>> radii;
		if (saws != 1.f)
			for (int i = 0; i < count && i < int(objs->size()); ++i)
				if (auto o = (*objs)[i]; o && o->m_objectRadius > 0.f) {
					radii.emplace_back(o, o->m_objectRadius);
					o->m_objectRadius *= saws;
				}
		GJBaseGameLayer::collisionCheckObjects(p, objs, count, dt);
		for (auto& [o, r] : radii) o->m_objectRadius = r;
		m_isPracticeMode = prev;
	}

	// Frame stepper: gameplay only advances on request.
	void update(float dt) {
		auto pl = PlayLayer::get();
		if (pl != static_cast<GJBaseGameLayer*>(this) || !on("frame-stepper") || !s_stepPaused || pl->m_isPaused) return GJBaseGameLayer::update(dt);
		if (s_stepRetreat) {
			s_stepRetreat = false;
			retreat();
		}
		while (s_stepRequests > 0) {
			--s_stepRequests;
			pushHistory();
			GJBaseGameLayer::update(1.f / 240.f);
		}
	}

	void pushHistory();
	void retreat();
};

// Retreat history: one checkpoint per stepped frame.
static std::deque<Ref<CheckpointObject>> s_history;
void LvlGame::pushHistory() {
	if (auto pl = PlayLayer::get()) {
		if (auto cp = pl->createCheckpoint()) s_history.push_back(cp);
		if (s_history.size() > 600) s_history.pop_front();
	}
}
void LvlGame::retreat() {
	auto pl = PlayLayer::get();
	if (!pl || s_history.empty()) return;
	pl->loadFromCheckpoint(s_history.back());
	s_history.pop_back();
}

// While the trajectory ghost is simulated, nothing it touches may affect the real level.
class $modify(GJBaseGameLayer) {
	void toggleDualMode(GameObject* o, bool d, PlayerObject* p, bool n) { if (!s_simulating) GJBaseGameLayer::toggleDualMode(o, d, p, n); }
	void toggleFlipped(bool f, bool n) { if (!s_simulating) GJBaseGameLayer::toggleFlipped(f, n); }
	void teleportPlayer(TeleportPortalObject* o, PlayerObject* p) { if (!s_simulating) GJBaseGameLayer::teleportPlayer(o, p); }
	void pickupItem(EffectGameObject* o) { if (!s_simulating) GJBaseGameLayer::pickupItem(o); }
	void destroyObject(GameObject* o) { if (!s_simulating) GJBaseGameLayer::destroyObject(o); }
	void playerTouchedTrigger(PlayerObject* p, EffectGameObject* o) { if (!s_simulating) GJBaseGameLayer::playerTouchedTrigger(p, o); }
	void activateSFXTrigger(SFXTriggerGameObject* o) { if (!s_simulating) GJBaseGameLayer::activateSFXTrigger(o); }
	void gameEventTriggered(GJGameEvent e, int m, int id) { if (!s_simulating) GJBaseGameLayer::gameEventTriggered(e, m, id); }
	void spawnGroup(int g, bool o, double d, std::vector<int> const& r, int t, int c) {
		if (!s_simulating) GJBaseGameLayer::spawnGroup(g, o, d, r, t, c);
	}
	// orbs/pads: apply to the ghost only, without marking the object as used
	void playerTouchedRing(PlayerObject* p, RingObject* o) {
		if (!s_simulating) return GJBaseGameLayer::playerTouchedRing(p, o);
		if (p->m_jumpBuffered) p->ringJump(o, true);
	}
	void bumpPlayer(PlayerObject* p, EffectGameObject* o) {
		if (!s_simulating) return GJBaseGameLayer::bumpPlayer(p, o);
		p->bumpPlayer(1.f, int(o->m_objectType), true, o);
	}
};

// ---- hitbox multiplier ------------------------------------------------------------------------

class $modify(GameObject) {
	CCRect const& getObjectRect() {
		auto& r = GameObject::getObjectRect();
		if (!on("hitbox-multiplier") || !PlayLayer::get() || typeinfo_cast<PlayerObject*>(this)) return r;
		float m = 1.f;
		switch (m_objectType) {
			case GameObjectType::Solid:
			case GameObjectType::Slope: m = opt<float>("hitbox-multiplier.solids", 1.f); break;
			case GameObjectType::Hazard:
			case GameObjectType::AnimatedHazard:
				m = opt<float>(m_objectRadius > 0.f ? "hitbox-multiplier.saws" : "hitbox-multiplier.hazards", 1.f);
				break;
			case GameObjectType::Decoration: return r;
			default: m = opt<float>("hitbox-multiplier.specials", 1.f); break;
		}
		if (m == 1.f) return r;
		static CCRect ring[8];
		static int slot = 0;
		auto& scaled = ring[slot++ & 7];
		scaled = CCRect(r.getMidX() - r.size.width * m / 2, r.getMidY() - r.size.height * m / 2, r.size.width * m, r.size.height * m);
		return scaled;
	}
};

// ---- PlayerObject ------------------------------------------------------------------------------

class $modify(LvlPlayer, PlayerObject) {
	void updateMove(float dt) {
		if (on("force-ice") && PlayLayer::get()) m_isOnIce = true;
		PlayerObject::updateMove(dt);
	}
	void switchedToMode(GameObjectType type) {
		PlayerObject::switchedToMode(type);
		if (on("all-modes-platformer") && m_gameLayer && m_gameLayer->m_isPlatformer) m_isPlatformer = true;
	}
	void update(float dt) {
		PlayerObject::update(dt);
		if (on("shipcopter") && m_isShip && PlayLayer::get()) setRotation(getRotation() + dt * 60.f * 25.f);
	}
};

// ---- PlayLayer -------------------------------------------------------------------------------

struct CpState {
	double yVel[2], xVel[2];
	float rot[2];
	bool flipped;
	float cameraFlip;
	int noclipFrames, noclipDeathFrames, noclipDeaths;
};

class $modify(LvlPlay, PlayLayer) {
	struct Fields {
		std::vector<Ref<StartPosObject>> startPositions;
		std::vector<Ref<EffectGameObject>> coins;
		std::vector<std::tuple<float, Portal, int>> portals;
		std::vector<Ref<GameObject>> hiddenDeco;
		std::map<CheckpointObject*, CpState> cpStates;
		Ref<CCLayerColor> tint;
		Ref<CCLabelBMFont> spLabel;
		Ref<CCDrawNode> trajectory;
		Ref<PlayerObject> ghost;
		bool completed = false, cleanPractice = false, startedAtZero = true, pendingSwitch = false;
		StartPosObject* bestSpawn = nullptr; // spawn the best run was set from
		int pendingDir = 0;
	};

	bool init(GJGameLevel* level, bool useReplay) {
		auto& s = session();
		s = Session();
		s_history.clear();
		s_stepPaused = true;
		if (!PlayLayer::init(level, useReplay)) return false;
		return true;
	}

	void withSafeMode(auto&& fn) {
		bool const prev = m_isTestMode;
		if (safeMode() || (on("noclip") && opt<bool>("noclip.safe", false))) m_isTestMode = true;
		fn();
		m_isTestMode = prev;
	}

	void addObject(GameObject* obj) {
		PlayLayer::addObject(obj);
		auto f = m_fields.self();
		if (obj->m_objectID == 31) f->startPositions.push_back(static_cast<StartPosObject*>(obj));
		if (obj->m_objectType == GameObjectType::SecretCoin || obj->m_objectType == GameObjectType::UserCoin)
			f->coins.push_back(static_cast<EffectGameObject*>(obj));
		if (auto k = portalKind(obj->m_objectID)) f->portals.emplace_back(obj->getPositionX(), k->first, k->second);
		if (on("show-layout") && obj->m_objectType == GameObjectType::Decoration && !obj->isTrigger()) {
			obj->setVisible(false);
			f->hiddenDeco.push_back(obj);
		}
		if (on("show-triggers") && obj->isTrigger()) {
			obj->m_isHide = false;
			obj->setVisible(true);
		}
	}

	float opacityForObject(GameObject* obj) {
		if (on("show-triggers") && obj->isTrigger()) return 255.f;
		return PlayLayer::opacityForObject(obj);
	}

	void updateColor(ccColor3B& color, float fade, int id, bool blending, float opacity, ccHSVValue& hsv, int pulseID, bool hasPulse, EffectGameObject* obj, int unk, int unk2) {
		if (on("show-layout")) {
			if (id == 1000) color = {40, 125, 255};
			else if (id == 1001 || id == 1009) color = {0, 102, 255};
			else color = {255, 255, 255};
		}
		PlayLayer::updateColor(color, fade, id, blending, opacity, hsv, pulseID, hasPulse, obj, unk, unk2);
	}

	// GD's own debug-draw switches.
	bool shouldDrawDebugHitboxes() {
		if (on("show-hitboxes") || (on("show-hitboxes-on-death") && m_player1 && m_player1->m_isDead)) return true;
		return PlayLayer::shouldDrawDebugHitboxes();
	}
	bool shouldDrawHitboxTrail() {
		return on("show-hitboxes-trail") || PlayLayer::shouldDrawHitboxTrail();
	}
	bool shouldRecordHitboxTrail() {
		return on("show-hitboxes-trail") || PlayLayer::shouldRecordHitboxTrail();
	}
	int getHitboxTrailMax() {
		return on("show-hitboxes-trail") ? opt<int>("show-hitboxes-trail.len", 240) : PlayLayer::getHitboxTrailMax();
	}

	void updateGameSettings() {
		PlayLayer::updateGameSettings();
		if (on("click-between-frames") || on("click-between-steps")) m_clickBetweenSteps = true;
		if (on("click-on-steps")) m_clickOnSteps = true;
		if (on("click-between-frames")) m_clickOnSteps = false;
	}

	void destroyPlayer(PlayerObject* p, GameObject* obj) {
		if (s_simulating) return;
		auto& s = session();
		bool const isP2 = p == m_player2;
		if (on("noclip") && !s_forceKill && obj != m_anticheatSpike &&
			opt<bool>(isP2 ? "noclip.p2" : "noclip.p1", true)) {
			s.diedThisFrame = true;
			return;
		}
		s_forceKill = false;
		bool const wasDead = p->m_isDead;
		withSafeMode([&] { PlayLayer::destroyPlayer(p, obj); });
		if (!p->m_isDead || wasDead) return;

		auto f = m_fields.self();
		s.dead = true;
		f->cleanPractice = false;
		float const pct = getCurrentPercent();
		if (std::exchange(f->bestSpawn, m_startPosObject) != m_startPosObject && opt<bool>("status-best-run.spawn", false))
			s.bestFrom = s.bestTo = 0; // new spawn: start the best run over
		bool const countRun = !m_isPracticeMode || opt<bool>("status-best-run.practice", false);
		if (countRun && pct - s.runStart > s.bestTo - s.bestFrom) {
			s.bestFrom = s.runStart;
			s.bestTo = pct;
		}
		if (on("respawn-time"))
			if (auto a = getActionByTag(16)) {
				stopAction(a);
				auto seq = CCSequence::create(CCDelayTime::create(opt<float>("respawn-time.value", 1.f)),
					CCCallFunc::create(this, callfunc_selector(PlayLayer::delayedResetLevel)), nullptr);
				seq->setTag(16);
				runAction(seq);
			}
		if (on("auto-deafen") && opt<bool>("auto-deafen.undeafen-death", true)) setDeafen(false);
		if (on("jumpscare")) jumpscare(pct);
	}

	void jumpscare(float pct) {
		if (opt<bool>("jumpscare.zero", true) && session().runStart > 0.f) return;
		if (pct < opt<float>("jumpscare.after", 50.f)) return;
		static std::mt19937 rng{std::random_device{}()};
		if (std::uniform_real_distribution<float>(0, 100)(rng) >= opt<float>("jumpscare.chance", 10.f)) return;
		auto custom = Mod::get()->getSaveDir() / "jumpscare.png";
		CCSprite* spr = std::filesystem::exists(custom.string()) ? CCSprite::create(custom.string().c_str())
														: CCSprite::createWithSpriteFrameName("diffIcon_10_btn_001.png");
		if (!spr) return;
		auto win = CCDirector::get()->getWinSize();
		spr->setPosition(win / 2);
		spr->setScale(std::max(win.width / spr->getContentWidth(), win.height / spr->getContentHeight()));
		spr->runAction(CCSequence::create(CCDelayTime::create(0.6f), CCFadeOut::create(0.3f), CCRemoveSelf::create(), nullptr));
		CCScene::get()->addChild(spr, 10000);
		FMODAudioEngine::get()->playEffect("explode_11.ogg", 1.f, 0.f, 2.f);
	}

	void resetLevel() {
		auto f = m_fields.self();
		auto& s = session();
		if (std::exchange(f->pendingSwitch, false)) {
			selectStartPos(f->pendingDir);
			if (m_isPracticeMode) removeAllCheckpoints();
		}
		if (on("smart-startpos") && m_startPosObject) applySmartStartPos(m_startPosObject);
		s.noclipFrames = s.noclipDeathFrames = s.noclipDeaths = 0;
		s.wasDying = s.diedThisFrame = s.dead = false;
		s.frame = 0;
		f->completed = false;
		bool const fromCp = m_isPracticeMode && m_checkpointArray && m_checkpointArray->count() > 0;
		PlayLayer::resetLevel();
		s.runStart = getCurrentPercent();
		f->cleanPractice = m_isPracticeMode && !fromCp && !m_startPosObject;
		if (on("random-seed")) {
			uint64_t const seed = uint64_t(opt<int>("random-seed.value", 1));
			m_randomSeed = seed;
			GameToolbox::fast_srand(seed);
		}
		if (on("auto-pickup-coins")) pickupCoins();
		if (on("auto-deafen")) setDeafen(false);
		replayOnReset(this);
	}

	void onQuit() {
		setDeafen(false);
		s_history.clear();
		PlayLayer::onQuit();
	}

	void pickupCoins() {
		auto f = m_fields.self();
		auto coins = f->coins;
		std::ranges::sort(coins, {}, [](auto& c) { return c->getPositionX(); });
		for (size_t i = 0; i < coins.size() && i < 3; ++i) {
			if (!opt<bool>(fmt::format("auto-pickup-coins.{}", i + 1), true)) continue;
			if (!coins[i]->isVisible()) continue;
			destroyObject(coins[i]);
			pickupItem(coins[i]);
		}
	}

	void applySmartStartPos(StartPosObject* sp) {
		auto st = sp->m_startSettings;
		if (!st) return;
		float const x = sp->getPositionX();
		std::map<Portal, int> last;
		auto sorted = m_fields->portals;
		std::ranges::sort(sorted, {}, [](auto& t) { return std::get<0>(t); });
		for (auto& [px, kind, v] : sorted)
			if (px < x) last[kind] = v;
		if (opt<bool>("smart-startpos.mode", true) && last.contains(Portal::Mode)) st->m_startMode = last[Portal::Mode];
		if (opt<bool>("smart-startpos.speed", true) && last.contains(Portal::Speed)) {
			static Speed const speeds[] = {Speed::Slow, Speed::Normal, Speed::Fast, Speed::Faster, Speed::Fastest};
			st->m_startSpeed = speeds[last[Portal::Speed]];
		}
		if (opt<bool>("smart-startpos.size", true) && last.contains(Portal::Size)) st->m_startMini = last[Portal::Size];
		if (opt<bool>("smart-startpos.mirror", true) && last.contains(Portal::Mirror)) st->m_mirrorMode = last[Portal::Mirror];
		if (opt<bool>("smart-startpos.gravity", true) && last.contains(Portal::Gravity)) st->m_isFlipped = last[Portal::Gravity];
		if (opt<bool>("smart-startpos.dual", true) && last.contains(Portal::Dual)) st->m_startDual = last[Portal::Dual];
	}

	void levelComplete() {
		auto f = m_fields.self();
		if (on("replay-last-checkpoint") && m_isPracticeMode && m_checkpointArray && m_checkpointArray->count()) {
			PlayLayer::resetLevel();
			return;
		}
		if (on("auto-deafen")) setDeafen(false);
		bool const zeroPractice = on("zero-practice-complete") && m_isPracticeMode && f->cleanPractice && !safeMode();
		if (zeroPractice) m_isPracticeMode = false;
		withSafeMode([&] { PlayLayer::levelComplete(); });
		if (zeroPractice) m_isPracticeMode = true;
	}

	void pauseGame(bool unfocused) {
		if (on("pause-during-complete") && (m_levelEndAnimationStarted || m_hasCompletedLevel)) {
			bool const a = m_levelEndAnimationStarted, b = m_hasCompletedLevel;
			m_levelEndAnimationStarted = m_hasCompletedLevel = false;
			PlayLayer::pauseGame(unfocused);
			m_levelEndAnimationStarted = a;
			m_hasCompletedLevel = b;
		} else {
			PlayLayer::pauseGame(unfocused);
		}
		if (on("auto-deafen") && opt<bool>("auto-deafen.undeafen-pause", false)) setDeafen(false);
	}

	void resume() {
		PlayLayer::resume();
		if (!on("pause-buffering")) return;
		bool const held = (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_SPACE) | GetAsyncKeyState(VK_UP) | GetAsyncKeyState('W')) & 0x8000;
		if (held) handleButton(true, 1, true);
	}

	void storeCheckpoint(CheckpointObject* cp) {
		s_storingCp = true;
		PlayLayer::storeCheckpoint(cp);
		s_storingCp = false;
		if (!on("practice-bug-fix") || !cp) return;
		CpState st{};
		PlayerObject* ps[2] = {m_player1, m_player2};
		for (int i = 0; i < 2; ++i)
			if (ps[i]) {
				st.yVel[i] = ps[i]->m_yVelocity;
				st.xVel[i] = ps[i]->m_platformerXVelocity;
				st.rot[i] = ps[i]->getRotation();
			}
		st.flipped = m_gameState.m_isFlipped;
		st.cameraFlip = m_cameraFlip;
		auto& s = session();
		st.noclipFrames = s.noclipFrames, st.noclipDeathFrames = s.noclipDeathFrames, st.noclipDeaths = s.noclipDeaths;
		m_fields->cpStates[cp] = st;
	}

	void removeCheckpoint(bool first) {
		if (s_storingCp && first && on("checkpoint-limit-bypass")) return;
		PlayLayer::removeCheckpoint(first);
	}

	void loadFromCheckpoint(CheckpointObject* cp) {
		PlayLayer::loadFromCheckpoint(cp);
		m_fields->cleanPractice = false;
		if (!on("practice-bug-fix")) return;
		auto it = m_fields->cpStates.find(cp);
		if (it == m_fields->cpStates.end()) return;
		PlayerObject* ps[2] = {m_player1, m_player2};
		for (int i = 0; i < 2; ++i)
			if (ps[i]) {
				ps[i]->m_yVelocity = it->second.yVel[i];
				ps[i]->m_platformerXVelocity = it->second.xVel[i];
				ps[i]->setRotation(it->second.rot[i]);
			}
		// ponytail: restores the flip state only, not a mirror transition still animating at the checkpoint
		if (opt<bool>("practice-bug-fix.mirror", true)) {
			m_gameState.m_isFlipped = it->second.flipped;
			m_cameraFlip = it->second.cameraFlip;
		}
		if (opt<bool>("practice-bug-fix.noclip", true)) {
			auto& s = session();
			s.noclipFrames = it->second.noclipFrames, s.noclipDeathFrames = it->second.noclipDeathFrames, s.noclipDeaths = it->second.noclipDeaths;
		}
	}

	void postUpdate(float dt) {
		PlayLayer::postUpdate(dt);
		auto f = m_fields.self();
		auto& s = session();

		if (on("noclip")) {
			++s.noclipFrames;
			if (s.diedThisFrame) {
				++s.noclipDeathFrames;
				if (!s.wasDying) ++s.noclipDeaths;
			}
			if (on("noclip-limits") && s.noclipFrames > 0) {
				float const acc = 100.f * (1.f - float(s.noclipDeathFrames) / s.noclipFrames);
				bool kill = (opt<bool>("noclip-limits.acc", true) && acc < opt<float>("noclip-limits.acc-value", 90.f)) ||
					(opt<bool>("noclip-limits.deaths", false) && s.noclipDeaths >= opt<int>("noclip-limits.deaths-value", 10));
				if (kill && !m_player1->m_isDead) {
					s_forceKill = true;
					PlayLayer::destroyPlayer(m_player1, nullptr);
				}
			}
			noclipTint(s.diedThisFrame);
		}
		s.wasDying = s.diedThisFrame;
		s.diedThisFrame = false;

		if (on("instant-complete") && !f->completed && m_started && !m_hasCompletedLevel && !m_levelEndAnimationStarted) {
			f->completed = true;
			if (m_isPlatformer) PlayLayer::levelComplete();
			else playEndAnimationToPos(getEndPosition());
		}
		if (on("auto-kill") && !m_player1->m_isDead && m_started && getCurrentPercent() >= opt<float>("auto-kill.at", 50.f)) {
			s_forceKill = true;
			PlayLayer::destroyPlayer(m_player1, nullptr);
		}
		if (on("auto-deafen") && !m_player1->m_isDead && (!m_isPracticeMode || opt<bool>("auto-deafen.practice", false)) &&
			(!m_startPosObject || opt<bool>("auto-deafen.startpos", false)) && getCurrentPercent() >= opt<float>("auto-deafen.at", 50.f)) {
			float const until = opt<float>("auto-deafen.until", 100.f);
			setDeafen(until >= 100.f || getCurrentPercent() < until);
		}
		if (on("auto-music-sync") && m_started && !m_isPaused && !m_player1->m_isDead && !m_isPracticeMode) musicSync();
		// Performance mode: re-simulate every 4th frame only
		if (on("show-trajectory")) {
			if (!opt<bool>("show-trajectory.perf", false) || s.frame % 4 == 0) drawTrajectory();
		} else if (f->trajectory) f->trajectory->clear();
		updateSwitcherLabel();
	}

	void noclipTint(bool dying) {
		auto f = m_fields.self();
		if (!opt<bool>("noclip.tint", false)) return;
		if (!f->tint) {
			auto c = optColorValue("noclip.tint-color", {255, 0, 0});
			f->tint = CCLayerColor::create({c.r, c.g, c.b, 0});
			getParent()->addChild(f->tint, 999);
		}
		if (dying) f->tint->setOpacity(90);
		else f->tint->setOpacity(std::max(0, int(f->tint->getOpacity()) - 8));
	}

	void musicSync() {
		auto fmod = FMODAudioEngine::get();
		if (!fmod->isMusicPlaying(0)) return;
		// levels saved before 2.2 have no timestamp and sync by position (legacy)
		bool const legacy = !opt<bool>("auto-music-sync.v22", false) && m_level && m_level->m_timestamp == 0;
		double const t = legacy ? timeForPos(m_player1->getPosition(), 0, 0, false, 0) : m_gameState.m_levelTime;
		double const expected = (t + m_levelSettings->m_songOffset) * 1000.0;
		double const actual = fmod->getMusicTimeMS(0);
		if (std::abs(expected - actual) > opt<int>("auto-music-sync.ms", 50)) fmod->setMusicTimeMS(unsigned(std::max(0.0, expected)), true, 0);
	}

	// Simulate a copy of player 1 for both "hold" and "release", collisions without damage.
	void drawTrajectory() {
		auto f = m_fields.self();
		if (!f->trajectory) {
			f->trajectory = CCDrawNode::create();
			m_objectLayer->addChild(f->trajectory, 9999);
		}
		f->trajectory->clear();
		if (!m_player1 || m_player1->m_isDead) return;
		if (!f->ghost) {
			f->ghost = PlayerObject::create(1, 1, this, m_objectLayer, false);
			f->ghost->setVisible(false);
			m_objectLayer->addChild(f->ghost);
		}
		auto g = f->ghost.data();
		int const len = opt<int>("show-trajectory.len", 240);
		s_simulating = true;
		for (bool hold : {true, false}) {
			g->copyAttributes(m_player1);
			g->setPosition(m_player1->getPosition());
			g->m_isDead = false;
			if (hold) g->pushButton(PlayerButton::Jump);
			else g->releaseButton(PlayerButton::Jump);
			CCPoint prev = g->getPosition();
			ccColor4F const col = hold ? ccColor4F{0.3f, 1.f, 0.3f, 1.f} : ccColor4F{1.f, 0.4f, 0.4f, 1.f};
			for (int i = 0; i < len; ++i) {
				float const step = 1.f / 240.f;
				g->update(step * 60.f);
				checkCollisions(g, step * 60.f, true);
				g->updateRotation(step * 60.f);
				CCPoint const cur = g->getPosition();
				f->trajectory->drawSegment(prev, cur, 0.6f, col);
				prev = cur;
				if (g->m_isDead) break;
			}
		}
		s_simulating = false;
	}

	// ---- startpos switcher ----
	std::vector<StartPosObject*> usableStartPositions() {
		std::vector<StartPosObject*> v;
		for (auto& sp : m_fields->startPositions)
			if (opt<bool>("startpos-switcher.disabled", false) || !sp->m_startSettings || !sp->m_startSettings->m_disableStartPos)
				v.push_back(sp);
		std::ranges::sort(v, {}, [](auto sp) { return sp->getPositionX(); });
		return v;
	}

	void switchStartPos(int dir) {
		selectStartPos(dir);
		if (m_isPracticeMode) removeAllCheckpoints();
		PlayLayer::resetLevel();
		if (!m_isPaused) startMusic();
	}

	void selectStartPos(int dir) {
		auto v = usableStartPositions();
		if (v.empty()) return;
		int const n = int(v.size());
		auto it = std::ranges::find(v, m_startPosObject);
		int idx = it == v.end() ? -1 : int(it - v.begin());
		idx += dir;
		if (idx < -1) idx = n - 1;
		if (idx >= n) idx = -1;
		StartPosObject* next = idx < 0 ? nullptr : v[idx];
		if (on("smart-startpos") && next) applySmartStartPos(next);
		m_startPosObject = next; // kept alive by Fields::startPositions
		m_isTestMode = next != nullptr;
	}

	void requestSwitch(int dir) {
		if (opt<bool>("startpos-switcher.after-death", false) && !m_player1->m_isDead) {
			m_fields->pendingSwitch = true;
			m_fields->pendingDir = dir;
			return;
		}
		switchStartPos(dir);
	}

	void updateSwitcherLabel() {
		auto f = m_fields.self();
		bool const show = on("startpos-switcher") && !opt<bool>("startpos-switcher.hide", false) && !f->startPositions.empty();
		if (!show) {
			if (f->spLabel) f->spLabel->setVisible(false);
			return;
		}
		if (!f->spLabel) {
			f->spLabel = CCLabelBMFont::create("", "bigFont.fnt");
			f->spLabel->setScale(0.5f);
			f->spLabel->setOpacity(160);
			f->spLabel->setPosition({CCDirector::get()->getWinSize().width / 2, 20});
			m_uiLayer->addChild(f->spLabel, 100);
		}
		auto v = usableStartPositions();
		auto it = std::ranges::find(v, m_startPosObject);
		int const idx = it == v.end() ? 0 : int(it - v.begin()) + 1;
		f->spLabel->setVisible(true);
		std::string text = fmt::format("{}/{}", idx, v.size());
		if (opt<bool>("startpos-switcher.pct", false) && m_levelLength > 0.f)
			text += fmt::format(" ({:.0f}%)", idx ? std::clamp(v[idx - 1]->getPositionX() / m_levelLength * 100.f, 0.f, 100.f) : 0.f);
		f->spLabel->setString(("< " + text + " >").c_str());
	}
};

// Frame stepper + startpos keys.
$execute {
	KeyboardInputEvent().listen(+[](KeyboardInputData& e) {
		if (e.action != KeyboardInputData::Action::Press || menuOpen()) return false;
		auto pl = PlayLayer::get();
		if (!pl || pl->m_isPaused) return false;
		int const k = int(e.key) | int(e.modifiers.value & 7) << 16;
		if (on("frame-stepper")) {
			if (k == opt<int>("frame-stepper.toggle", KEY_F)) {
				s_stepPaused = !s_stepPaused;
				return true;
			}
			if (s_stepPaused && k == opt<int>("frame-stepper.advance", KEY_C)) {
				++s_stepRequests;
				return true;
			}
			if (s_stepPaused && k == opt<int>("frame-stepper.retreat", KEY_X)) {
				s_stepRetreat = true;
				return true;
			}
		}
		if (on("startpos-switcher") && !pl->m_isPlatformer) {
			bool const ad = opt<bool>("startpos-switcher.ad", false);
			int const left = ad ? int(KEY_A) : opt<int>("startpos-switcher.prev", KEY_Left);
			int const right = ad ? int(KEY_D) : opt<int>("startpos-switcher.next", KEY_Right);
			if (k == left || k == right) {
				static_cast<LvlPlay*>(pl)->requestSwitch(k == right ? 1 : -1);
				return true;
			}
		}
		return false;
	}).leak();
}

// ---- pause menu confirmations -----------------------------------------------------------------

class $modify(ConfirmPause, PauseLayer) {
	struct Fields {
		bool bypass = false;
	};
	using Action = void (PauseLayer::*)(CCObject*);

	bool ask(char const* id, char const* text, Action fn, CCObject* s) {
		if (!on(id) || std::exchange(m_fields->bypass, false)) return false;
		Ref<PauseLayer> self = this;
		createQuickPopup("Confirm", text, "Cancel", "Yes", [self, fn, s](auto, bool yes) {
			if (!yes) return;
			static_cast<ConfirmPause*>(self.data())->m_fields->bypass = true;
			(self.data()->*fn)(s);
		});
		return true;
	}
	void onRestart(CCObject* s) {
		if (!ask("confirm-reset", "Restart the level?", &PauseLayer::onRestart, s)) PauseLayer::onRestart(s);
	}
	void onRestartFull(CCObject* s) {
		if (!ask("confirm-full-reset", "Fully restart the level?", &PauseLayer::onRestartFull, s)) PauseLayer::onRestartFull(s);
	}
	void onPracticeMode(CCObject* s) {
		if (!ask("confirm-practice", "Enter practice mode?", &PauseLayer::onPracticeMode, s)) PauseLayer::onPracticeMode(s);
	}
	void onNormalMode(CCObject* s) {
		if (!ask("confirm-normal", "Leave practice mode?", &PauseLayer::onNormalMode, s)) PauseLayer::onNormalMode(s);
	}
	void onQuit(CCObject* s) {
		if (!ask("confirm-exit", "Leave the level?", &PauseLayer::onQuit, s)) PauseLayer::onQuit(s);
	}
};

class $modify(LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;
		if (on("auto-song-download") && m_songWidget && m_songWidget->m_downloadBtn && m_songWidget->m_downloadBtn->isVisible())
			m_songWidget->onDownload(nullptr);
		return true;
	}
};
