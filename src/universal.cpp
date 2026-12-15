// "Universal", "Cheat Safety" and "Interface" windows.
#include "game.hpp"
#include "ui.hpp"
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CCTransitionFade.hpp>
#include <Geode/modify/CCTransitionScene.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GJListLayer.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/MenuGameLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/RewardUnlockLayer.hpp>
#include <windows.h>

using namespace geode::prelude;
using namespace om;

static void applyThreadPriority();
static void applyPitch();

#define W "Universal"
static Reg u1{{.id = "allow-low-volume", .name = "Allow Low Volume", .window = W,
	.desc = "Removes snapping to 0% when setting volume to 3% or below"}};
static Reg u2{{.id = "compact-lists", .name = "Compact Lists", .window = W, .desc = "Uses the compact layout for level lists"}};
static Reg u3{{.kind = Kind::Custom, .id = "custom-background", .name = "Custom Background", .window = W,
	.desc = "Recolours the menu background",
	.action = [] { setOn("custom-background", !on("custom-background")); },
	.draw = [] {
		float const w = ImGui::GetContentRegionAvail().x, h = ui::rowHeight();
		bool& v = on("custom-background");
		if (ui::row("Custom Background", ui::ToggleBar | (v ? ui::Active : 0), w - h - 4) == ui::Left) setOn("custom-background", !v);
		ImGui::SameLine(0, 4);
		auto c = optColorValue("custom-background.color", {255, 255, 255});
		float f[3] = {c.r / 255.f, c.g / 255.f, c.b / 255.f};
		if (ImGui::ColorEdit3("##bgcol", f, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel))
			opt<int>("custom-background.color", 0xffffff) = int(f[0] * 255) << 16 | int(f[1] * 255) << 8 | int(f[2] * 255);
	}}};
static Reg u4{{.id = "fast-chests", .name = "Fast Chests", .window = W, .desc = "Speeds up the chest animation"}};
static Reg u5{{.id = "load-audio-to-memory", .name = "Load Audio to Memory", .window = W,
	.desc = "Loads whole songs into RAM instead of streaming them from disk"}};
static Reg u6{{.id = "lock-cursor", .name = "Lock Cursor", .window = W, .desc = "Locks Cursor to window while playing/editing"}};
static Reg u7{{.id = "main-menu-play", .name = "Main Menu Play", .window = W, .desc = "Take control of gameplay in the main menu"}};
static Reg u8{{.id = "no-music-fade-out", .name = "No Music Fade Out", .window = W, .desc = "Music no longer fades out"}};
static Reg u9{{.id = "no-transition", .name = "No Transition", .window = W, .desc = "Shortens scene transition time to 0s"}};
static Reg u10{{.id = "pitch-shifter", .name = "Pitch Shifter", .window = W, .desc = "Shifts the pitch of background music",
	.options = [] {
		if (optFloat("Octave Change", "pitch-shifter.octaves", 0.f, -1.f, 1.f, "%.2f")) applyPitch();
	},
	.changed = [](bool) { applyPitch(); }}};
static Reg u11{{.id = "thread-priority", .name = "Thread Priority", .window = W,
	.desc = "Affects how much CPU time GD gets, can improve performance",
	.options = [] {
		if (optCombo("Priority", "thread-priority.value", 3, {"Lowest", "Low", "Normal", "High", "Highest"})) applyThreadPriority();
	},
	.changed = [](bool) { applyThreadPriority(); }}};
static Reg u12{{.id = "transition-customiser", .name = "Transition Customiser", .window = W, .desc = "Lets you change the page transition",
	.options = [] {
		optCombo("Transition", "transition-customiser.type", 0,
			{"Fade", "Cross Fade", "Fade Black/White", "Flip X", "Flip Y", "Zoom Flip", "Rotozoom", "Jump Zoom", "Slide Left",
				"Slide Right", "Slide Up", "Slide Down", "Shrink Grow", "Turn Off Tiles", "Split Columns", "Split Rows", "Fade TR",
				"Fade BL", "Page Turn"});
		optFloat("Duration", "transition-customiser.time", 0.5f, 0.f, 3.f, "%.2fs");
	}}};
static Reg u13{{.id = "transparent-lists", .name = "Transparent Lists", .window = W, .desc = "Makes the menu lists transparent"}};
#undef W

// ---- Cheat Safety ---------------------------------------------------------------------------

#define W "Cheat Safety"
static Reg c1{{.kind = Kind::Custom, .id = "ruleset-label", .name = "Ruleset", .window = W, .draw = [] {
	std::string label = std::string("Ruleset: ") + (opt<int>("ruleset", 0) == 1 ? "Custom" : "Default");
	if (ui::row(label.c_str(), ui::HasOpts) != ui::None) ImGui::OpenPopup("##rs");
	if (ImGui::BeginPopup("##rs")) {
		if (auto it = findItem("rulesets"); it && it->options) it->options();
		ImGui::EndPopup();
	}
}}};
static Reg c2{{.kind = Kind::Button, .id = "disable-cheats", .name = "Disable Cheats", .window = W,
	.desc = "Turns off every active cheat", .action = [] {
		int n = 0;
		for (auto& it : items())
			if (isCheat(it) && on(it.id)) {
				setOn(it.id, false);
				++n;
			}
		if (on("speedhack")) {
			setOn("speedhack", false);
			++n;
		}
		notify(fmt::format("Disabled {} cheat{}", n, n == 1 ? "" : "s"));
	}}};
static Reg c3{{.id = "auto-safe-mode", .name = "Auto Safe Mode", .window = W, .desc = "Enables Safe Mode only when cheats are enabled", .def = true}};
static Reg c4{{.id = "safe-mode", .name = "Safe Mode", .window = W, .desc = "Disables progress, completion & verification of levels"}};
static Reg c5{{.id = "safe-mode-popup", .name = "Safe Mode Popup", .window = W, .desc = "Warns before entering a level if cheats are enabled"}};
#undef W

// ---- Interface --------------------------------------------------------------------------------

#define W "Interface"
static Reg i1{{.id = "hide-endscreen-cheats", .name = "Hide Endscreen Cheats", .window = W,
	.desc = "Don't list active cheats on the level complete screen"}};
static Reg i2{{.id = "hide-endscreen-extras", .name = "Hide Endscreen Extras", .window = W,
	.desc = "Don't show attempts, time, jumps & noclip accuracy on the level complete screen"}};
static Reg i3{{.id = "hide-menu-snow", .name = "Hide Menu Snow", .window = W, .desc = "Hides the snow in the main menu"}};
static Reg i4{{.id = "hide-iconic-on-pause", .name = "Hide Iconic on Pause", .window = W, .desc = "Hides the Iconic mod's button in the pause menu"}};
static Reg i5{{.id = "hide-robsvault-shortcut", .name = "Hide RobsVault Shortcut", .window = W, .desc = "Hides the RobsVault mod's menu button"}};
#undef W

// ---- implementations ------------------------------------------------------------------------

static void applyThreadPriority() {
	static int const levels[] = {THREAD_PRIORITY_LOWEST, THREAD_PRIORITY_BELOW_NORMAL, THREAD_PRIORITY_NORMAL,
		THREAD_PRIORITY_ABOVE_NORMAL, THREAD_PRIORITY_HIGHEST};
	int const i = on("thread-priority") ? std::clamp(opt<int>("thread-priority.value", 3), 0, 4) : 2;
	SetThreadPriority(GetCurrentThread(), levels[i]);
}

static FMOD::DSP* s_pitchDsp = nullptr;
static void applyPitch() {
	auto fmod = FMODAudioEngine::get();
	if (!fmod->m_system || !fmod->m_backgroundMusicChannel) return;
	if (!s_pitchDsp) {
		if (fmod->m_system->createDSPByType(FMOD_DSP_TYPE_PITCHSHIFT, &s_pitchDsp) != FMOD_OK) return;
		fmod->m_backgroundMusicChannel->addDSP(0, s_pitchDsp);
	}
	float const pitch = on("pitch-shifter") ? std::pow(2.f, opt<float>("pitch-shifter.octaves", 0.f)) : 1.f;
	s_pitchDsp->setParameterFloat(FMOD_DSP_PITCHSHIFT_PITCH, pitch);
	s_pitchDsp->setBypass(!on("pitch-shifter"));
}

$on_mod(Loaded) {
	applyThreadPriority();
}

// Low volume: GD snaps <= 3% to 0 after reading the slider; re-apply the real value.
static float sliderValue(CCObject* sender) {
	auto thumb = typeinfo_cast<SliderThumb*>(sender);
	return thumb ? thumb->getValue() : -1.f;
}
class $modify(OptionsLayer) {
	void musicSliderChanged(CCObject* s) {
		OptionsLayer::musicSliderChanged(s);
		float const v = sliderValue(s);
		if (on("allow-low-volume") && v > 0.f && v <= 0.03f) FMODAudioEngine::get()->setBackgroundMusicVolume(v);
	}
};
class $modify(PauseLayer) {
	void musicSliderChanged(CCObject* s) {
		PauseLayer::musicSliderChanged(s);
		float const v = sliderValue(s);
		if (on("allow-low-volume") && v > 0.f && v <= 0.03f) FMODAudioEngine::get()->setBackgroundMusicVolume(v);
	}
	void sfxSliderChanged(CCObject* s) {
		PauseLayer::sfxSliderChanged(s);
		float const v = sliderValue(s);
		if (on("allow-low-volume") && v > 0.f && v <= 0.03f) FMODAudioEngine::get()->setEffectsVolume(v);
	}
	void customSetup() {
		PauseLayer::customSetup();
		if (on("hide-iconic-on-pause")) hideByIdPart(this, "iconic");
		// Mods add their buttons after us; check again next frame.
		Loader::get()->queueInMainThread([self = Ref(this)] {
			if (on("hide-iconic-on-pause")) hideByIdPart(self, "iconic");
		});
	}
	static void hideByIdPart(CCNode* n, std::string_view part) {
		for (auto c : CCArrayExt<CCNode*>(n->getChildren())) {
			if (c->getID().find(part) != std::string::npos) c->setVisible(false);
			hideByIdPart(c, part);
		}
	}
};

class $modify(MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;
		Loader::get()->queueInMainThread([self = Ref(this)] {
			if (on("hide-robsvault-shortcut"))
				for (auto part : {"robsvault", "robs-vault", "rob-vault"}) hideIds(self, part);
			if (on("hide-menu-snow")) hideSnow(self);
		});
		return true;
	}
	static void hideIds(CCNode* n, std::string_view part) {
		for (auto c : CCArrayExt<CCNode*>(n->getChildren())) {
			std::string id(c->getID());
			std::ranges::transform(id, id.begin(), ::tolower);
			if (id.find(part) != std::string::npos) c->setVisible(false);
			hideIds(c, part);
		}
	}
	static void hideSnow(CCNode* n) {
		for (auto c : CCArrayExt<CCNode*>(n->getChildren())) {
			std::string id(c->getID());
			if (typeinfo_cast<CCParticleSystem*>(c) || id.find("snow") != std::string::npos) c->setVisible(false);
			if (typeinfo_cast<MenuGameLayer*>(c) == nullptr) hideSnow(c);
		}
	}
};

class $modify(LevelCell) {
	void loadFromLevel(GJGameLevel* level) {
		if (on("compact-lists")) m_compactView = true;
		LevelCell::loadFromLevel(level);
	}
};

class $modify(GJListLayer) {
	bool init(BoomListView* list, char const* title, ccColor4B color, float w, float h, int type) {
		if (on("transparent-lists")) color.a = 0;
		return GJListLayer::init(list, title, color, w, h, type);
	}
};

// Fast chests: run the whole scheduler faster while the chest popup is open.
class FastChestGuard : public CCNode {
public:
	void onExit() override {
		CCDirector::get()->getScheduler()->setTimeScale(1.f);
		CCNode::onExit();
	}
};
class $modify(RewardUnlockLayer) {
	bool init(int type, RewardsPage* page) {
		if (!RewardUnlockLayer::init(type, page)) return false;
		if (on("fast-chests")) {
			CCDirector::get()->getScheduler()->setTimeScale(4.f);
			auto g = new FastChestGuard();
			g->autorelease();
			addChild(g);
		}
		return true;
	}
};

class $modify(MenuGameLayerHook, MenuGameLayer) {
	void tryJump(float dt) {
		if (!on("main-menu-play")) MenuGameLayer::tryJump(dt);
	}
	bool ccTouchBegan(CCTouch* t, CCEvent* e) {
		if (on("main-menu-play") && m_playerObject && !m_playerObject->m_isDead) {
			m_playerObject->pushButton(PlayerButton::Jump);
			auto p = Ref(m_playerObject);
			// release when the mouse goes up (polled; touch-ended is inlined in GD)
			schedule(schedule_selector(MenuGameLayerHook::pollRelease));
			return true;
		}
		return MenuGameLayer::ccTouchBegan(t, e);
	}
	void pollRelease(float) {
		if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) return;
		if (m_playerObject) m_playerObject->releaseButton(PlayerButton::Jump);
		unschedule(schedule_selector(MenuGameLayerHook::pollRelease));
	}
};

class $modify(FMODAudioEngine) {
	void fadeOutMusic(float duration, int channel) {
		if (!on("no-music-fade-out")) FMODAudioEngine::fadeOutMusic(duration, channel);
	}
	void playMusic(std::string path, bool loop, float fadeIn, int channel) {
		FMODAudioEngine::playMusic(path, loop, fadeIn, channel);
		if (on("pitch-shifter")) applyPitch();
	}
};

// Load Audio to Memory: songs are opened with createStream; turn that into createSound.
static FMOD_RESULT createStreamHook(FMOD::System* sys, char const* name, FMOD_MODE mode, FMOD_CREATESOUNDEXINFO* info, FMOD::Sound** out) {
	if (on("load-audio-to-memory")) return sys->createSound(name, (mode & ~FMOD_CREATESTREAM) | FMOD_CREATESAMPLE, info, out);
	return sys->createStream(name, mode, info, out);
}
$execute {
	if (auto fmod = GetModuleHandleA("fmod.dll"))
		if (auto addr = GetProcAddress(fmod, "?createStream@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEBDIPEAUFMOD_CREATESOUNDEXINFO@@PEAPEAVSound@2@@Z"))
			(void)Mod::get()->hook(reinterpret_cast<void*>(addr), &createStreamHook, "FMOD::System::createStream",
				tulip::hook::TulipConvention::Thiscall);
}

// Transitions
static CCScene* customTransition(float t, CCScene* s) {
	switch (opt<int>("transition-customiser.type", 0)) {
		case 1: return CCTransitionCrossFade::create(t, s);
		case 2: return CCTransitionFade::create(t, s, {255, 255, 255});
		case 3: return CCTransitionFlipX::create(t, s);
		case 4: return CCTransitionFlipY::create(t, s);
		case 5: return CCTransitionZoomFlipX::create(t, s);
		case 6: return CCTransitionRotoZoom::create(t, s);
		case 7: return CCTransitionJumpZoom::create(t, s);
		case 8: return CCTransitionSlideInL::create(t, s);
		case 9: return CCTransitionSlideInR::create(t, s);
		case 10: return CCTransitionSlideInT::create(t, s);
		case 11: return CCTransitionSlideInB::create(t, s);
		case 12: return CCTransitionShrinkGrow::create(t, s);
		case 13: return CCTransitionTurnOffTiles::create(t, s);
		case 14: return CCTransitionSplitCols::create(t, s);
		case 15: return CCTransitionSplitRows::create(t, s);
		case 16: return CCTransitionFadeTR::create(t, s);
		case 17: return CCTransitionFadeBL::create(t, s);
		case 18: return CCTransitionPageTurn::create(t, s, false);
		default: return nullptr;
	}
}
class $modify(CCTransitionFade) {
	static CCTransitionFade* create(float duration, CCScene* scene) {
		if (on("no-transition")) duration = 0.f;
		else if (on("transition-customiser")) {
			float const t = opt<float>("transition-customiser.time", 0.5f);
			if (auto tr = customTransition(t, scene)) return static_cast<CCTransitionFade*>(tr);
			duration = t;
		}
		return CCTransitionFade::create(duration, scene);
	}
};

// Custom background colour on every menu that uses GD's gradient background.
static void tintBackgrounds(CCNode* n, CCTexture2D* tex, ccColor3B c, int depth) {
	if (!n || depth > 3) return;
	for (auto ch : CCArrayExt<CCNode*>(n->getChildren())) {
		if (auto spr = typeinfo_cast<CCSprite*>(ch); spr && spr->getTexture() == tex) spr->setColor(c);
		tintBackgrounds(ch, tex, c, depth + 1);
	}
}
static void tintScene(CCScene* scene) {
	bool const custom = on("custom-background");
	if ((!custom && !on("transparent-bg")) || !scene || typeinfo_cast<CCTransitionScene*>(scene)) return;
	if (auto tex = CCTextureCache::get()->textureForKey("GJ_gradientBG.png"))
		tintBackgrounds(scene, tex, custom ? optColorValue("custom-background.color", {255, 255, 255}) : ccColor3B{255, 255, 255}, 0);
}
// GD hands most scenes over inside a transition, which keeps the new scene outside its children.
class $modify(CCTransitionScene) {
	bool initWithDuration(float t, CCScene* scene) {
		tintScene(scene);
		return CCTransitionScene::initWithDuration(t, scene);
	}
};
class $modify(CCDirector) {
	bool replaceScene(CCScene* scene) {
		tintScene(scene);
		return CCDirector::replaceScene(scene);
	}
};

// Lock cursor to the window while playing / editing.
class $modify(CCScheduler) {
	void update(float dt) {
		CCScheduler::update(dt);
		static bool clipped = false;
		bool want = false;
		if (on("lock-cursor") && !menuOpen()) {
			auto pl = PlayLayer::get();
			want = (pl && !pl->m_isPaused) || LevelEditorLayer::get();
		}
		HWND wnd = GetForegroundWindow();
		DWORD pid = 0;
		GetWindowThreadProcessId(wnd, &pid);
		want = want && pid == GetCurrentProcessId();
		if (want) {
			RECT r;
			GetClientRect(wnd, &r);
			MapWindowPoints(wnd, nullptr, reinterpret_cast<POINT*>(&r), 2);
			ClipCursor(&r);
			clipped = true;
		} else if (clipped) {
			ClipCursor(nullptr);
			clipped = false;
		}
	}
};

// Safe mode popup before playing with cheats on.
class $modify(SafePopupInfo, LevelInfoLayer) {
	struct Fields {
		bool confirmed = false;
	};
	void onPlay(CCObject* s) {
		auto cheats = activeCheats();
		if (!on("safe-mode-popup") || cheats.empty() || std::exchange(m_fields->confirmed, false)) return LevelInfoLayer::onPlay(s);
		std::string list;
		for (auto& c : cheats) list += c + ", ";
		list.resize(list.size() - 2);
		Ref<LevelInfoLayer> self = this;
		createQuickPopup("Cheats enabled", fmt::format("<cr>{}</c>\n{}", list, safeMode() ? "Safe mode is on." : "Progress <cr>will</c> be saved!"),
			"Cancel", "Play", [self, s](auto, bool yes) {
				if (!yes) return;
				static_cast<SafePopupInfo*>(self.data())->m_fields->confirmed = true;
				self->onPlay(s);
			});
	}
};

// End screen: cheats + extras.
class $modify(EndLevelLayer) {
	void customSetup() {
		EndLevelLayer::customSetup();
		auto pl = PlayLayer::get();
		if (!pl) return;
		auto win = CCDirector::get()->getWinSize();
		auto cheats = activeCheats();
		float y = 0;
		if (!on("hide-endscreen-cheats") && on("status-cheat-indicator") && opt<bool>("status-cheat-indicator.endscreen", true)) {
			std::string txt = cheats.empty() ? "Legit" : "Cheats: ";
			for (size_t i = 0; i < cheats.size(); ++i) txt += cheats[i] + (i + 1 < cheats.size() ? ", " : "");
			auto l = CCLabelBMFont::create(txt.c_str(), "bigFont.fnt");
			l->setScale(std::min(0.35f, 380.f / l->getContentWidth()));
			l->setColor(cheats.empty() ? ccColor3B{80, 255, 80} : ccColor3B{255, 80, 80});
			l->setPosition({win.width / 2, 22});
			m_mainLayer->addChild(l, 10);
			y = 14;
		}
		if (!on("hide-endscreen-extras")) {
			auto& s = session();
			std::string txt = fmt::format("Session: {}s  Jumps: {}  Clicks: {}", int(now() - s.sessionStart), pl->m_jumps, s.totalClicks);
			if (on("noclip") && s.noclipFrames)
				txt += fmt::format("  Accuracy: {:.2f}%", 100.f * (1.f - float(s.noclipDeathFrames) / s.noclipFrames));
			auto l = CCLabelBMFont::create(txt.c_str(), "chatFont.fnt");
			l->setScale(0.6f);
			l->setPosition({win.width / 2, 22 + y});
			m_mainLayer->addChild(l, 10);
		}
	}
};
