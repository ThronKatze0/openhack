// "Universal" window, part 2: window/focus behaviour, menu music, sounds, save backups.
#include "ui.hpp"
#include <Geode/modify/AppDelegate.hpp>
#include <Geode/modify/CCNode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameToolbox.hpp>
#include <filesystem>
#include <random>
#include <windows.h>

using namespace geode::prelude;
using namespace om;

#define W "Universal"
static Reg v1{{.id = "force-visibility", .name = "Force Visibility", .window = W, .desc = "Sets all nodes to be visible", .cheat = true}};
static Reg v2{{.id = "no-rotation", .name = "No Rotation", .window = W, .desc = "Locks all rotation at 0 degrees", .cheat = true}};
static Reg v3{{.id = "transparent-bg", .name = "Transparent BG", .window = W, .desc = "Removes the blue filter from menu's backgrounds"}};
static Reg v4{{.id = "fast-alt-tab", .name = "Fast Alt-Tab", .window = W, .desc = "Disables savefile saving on minimize"}};
static Reg v5{{.id = "mute-on-unfocus", .name = "Mute on Unfocus", .window = W, .desc = "Mutes the game when the window is no longer in focus"}};
static Reg v6{{.id = "pause-on-unfocus", .name = "Pause on Unfocus", .window = W, .desc = "Pauses game, halting everything, on unfocus"}};
static Reg v7{{.id = "free-window-resize", .name = "Free Window Resize", .window = W, .desc = "Removes limits in place for window resizing"}};
static Reg v8{{.id = "no-menu-music", .name = "No Menu Music", .window = W, .desc = "gg silent clubstep",
	.changed = [](bool v) {
		if (v && !PlayLayer::get()) FMODAudioEngine::get()->stopAllMusic(true);
	}}};
static Reg v9{{.id = "auto-backup", .name = "Auto Backup", .window = W, .desc = "Automatically backs-up gamesaves on launch",
	.options = [] { optInt("Backup Count", "auto-backup.keep", 10, 1, 100); }}};
static Reg v10{{.id = "no-short-numbers", .name = "No Short Numbers", .window = W, .desc = "Shows full numbers instead of 1.2K / 3.4M"}};
static Reg v11{{.id = "zero-delay", .name = "Zero Delay", .window = W, .desc = "Reduced input delay by one frame"}};
static Reg v12{{.id = "random-menu-music", .name = "Random Menu Music", .window = W,
	.desc = "Randomises the default menu music, menu music customisation must be disabled"}};
static Reg v13{{.id = "random-sfx", .name = "Random Sound Effects", .window = W, .desc = "Randomises sound effects"}};
#undef W

static std::mt19937& rng() {
	static std::mt19937 r{std::random_device{}()};
	return r;
}

// ---- nodes -------------------------------------------------------------------------------------

class $modify(CCNode) {
	void visit() {
		static bool& force = on("force-visibility");
		if (force) m_bVisible = true;
		CCNode::visit();
	}
	void setRotation(float r) {
		static bool& noRot = on("no-rotation");
		CCNode::setRotation(noRot ? 0.f : r);
	}
};

// ---- focus / window ------------------------------------------------------------------------------

static HWND gdWindow() {
	static HWND h = nullptr;
	if (!h) h = WindowFromDC(wglGetCurrentDC());
	return h;
}

static WNDPROC s_origProc = nullptr;
static LRESULT CALLBACK windowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
	// GLFW enforces the aspect ratio and size limits in these two messages
	if (on("free-window-resize") && (msg == WM_SIZING || msg == WM_GETMINMAXINFO)) return DefWindowProcW(h, msg, wp, lp);
	return CallWindowProcW(s_origProc, h, msg, wp, lp);
}

static void setMasterMute(bool mute) {
	FMOD::ChannelGroup* master = nullptr;
	if (auto sys = FMODAudioEngine::get()->m_system; sys && sys->getMasterChannelGroup(&master) == FMOD_OK) master->setMute(mute);
}
static void setMasterPaused(bool paused) {
	FMOD::ChannelGroup* master = nullptr;
	if (auto sys = FMODAudioEngine::get()->m_system; sys && sys->getMasterChannelGroup(&master) == FMOD_OK) master->setPaused(paused);
}

class $modify(CCScheduler) {
	void update(float dt) {
		if (HWND h = gdWindow()) {
			if (!s_origProc) s_origProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(h, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(windowProc)));
			bool const focused = GetForegroundWindow() == h;
			static bool muted = false, paused = false;
			bool const wantMute = on("mute-on-unfocus") && !focused;
			if (wantMute != muted) setMasterMute(muted = wantMute);
			bool const wantPause = on("pause-on-unfocus") && !focused;
			if (wantPause != paused) setMasterPaused(paused = wantPause);
			if (paused) return; // halt everything
		}
		// Zero Delay: handle input that arrived during the buffer swap before this frame's update
		if (on("zero-delay")) CCEGLView::get()->pollEvents();
		CCScheduler::update(dt);
	}
};

static bool s_skipSave = false;
class $modify(AppDelegate) {
	void applicationDidEnterBackground() {
		s_skipSave = on("fast-alt-tab");
		AppDelegate::applicationDidEnterBackground();
		s_skipSave = false;
	}
	void trySaveGame(bool sync) {
		if (s_skipSave) return;
		AppDelegate::trySaveGame(sync);
	}
};

// ---- music / sounds ----------------------------------------------------------------------------

class $modify(GameManager) {
	void playMenuMusic() {
		if (on("no-menu-music")) return;
		if (on("random-menu-music")) return playRandom();
		GameManager::playMenuMusic();
	}
	void fadeInMenuMusic() {
		if (on("no-menu-music")) return;
		if (on("random-menu-music")) return playRandom();
		GameManager::fadeInMenuMusic();
	}
	void playRandom() {
		std::vector<std::string> songs;
		for (int i = 0; i < 40; ++i) {
			std::string f = LevelTools::getAudioFileName(i);
			if (!f.empty()) songs.push_back(f);
		}
		if (songs.empty()) return GameManager::playMenuMusic();
		auto const& f = songs[std::uniform_int_distribution<size_t>(0, songs.size() - 1)(rng())];
		FMODAudioEngine::get()->playMusic(f, true, 1.f, 0);
	}
};

class $modify(FMODAudioEngine) {
	// Random Sound Effects: swap each effect for one GD has played before.
	int playEffect(std::string path, float speed, float p, float volume) {
		static std::vector<std::string> seen;
		if (std::ranges::find(seen, path) == seen.end() && seen.size() < 256) seen.push_back(path);
		if (on("random-sfx") && !seen.empty()) path = seen[std::uniform_int_distribution<size_t>(0, seen.size() - 1)(rng())];
		return FMODAudioEngine::playEffect(path, speed, p, volume);
	}
};

class $modify(GameToolbox) {
	static std::string intToShortString(int v, bool p1) {
		if (on("no-short-numbers")) return std::to_string(v);
		return GameToolbox::intToShortString(v, p1);
	}
};

// ---- save backups ------------------------------------------------------------------------------

$on_mod(Loaded) {
	if (!on("auto-backup")) return;
	namespace fs = std::filesystem;
	std::error_code ec;
	fs::path const saves(dirs::getSaveDir().native());
	fs::path const root = fs::path(Mod::get()->getSaveDir().native()) / "backups";
	auto t = std::time(nullptr);
	std::tm tm{};
	localtime_s(&tm, &t);
	char name[32];
	std::strftime(name, sizeof name, "%Y-%m-%d_%H-%M-%S", &tm);
	fs::create_directories(root / name, ec);
	for (auto f : {"CCGameManager.dat", "CCGameManager2.dat", "CCLocalLevels.dat", "CCLocalLevels2.dat"})
		if (fs::exists(saves / f, ec)) fs::copy_file(saves / f, root / name / f, fs::copy_options::overwrite_existing, ec);
	// keep the newest N
	std::vector<fs::path> all;
	for (auto& e : fs::directory_iterator(root, ec))
		if (e.is_directory()) all.push_back(e.path());
	std::ranges::sort(all);
	int const keep = opt<int>("auto-backup.keep", 10);
	for (int i = 0; i + keep < int(all.size()); ++i) fs::remove_all(all[i], ec);
}
