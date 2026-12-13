// "Display", "Utility" and "Screenshot" windows.
#include "game.hpp"
#include "ui.hpp"
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <windows.h>

using namespace geode::prelude;
using namespace om;

static void applyFps();
static void applyPhysics();
static void applyVsync();
static void applyFullscreen();

#define W "Display"
static Reg d1{{.kind = Kind::Custom, .id = "display.fps", .half = true, .name = "FPS", .window = W, .draw = [] {
	if (ui::dragRowInt("##fps", "%d FPS", opt<int>("display.fps", 240), 1.f, 1, 10000, ImGui::CalcItemWidth())) applyFps();
}}};
static Reg d2{{.id = "unlock-fps", .half = true, .name = "Unlock FPS", .window = W,
	.desc = "Sets the visual FPS of the game, can also help with input delay. Physics will not change unless using Physics Bypass",
	.changed = [](bool) { applyFps(); }}};
static Reg d3{{.kind = Kind::Custom, .id = "display.tps", .half = true, .name = "TPS", .window = W, .draw = [] {
	if (ui::dragRowInt("##tps", "%d TPS", opt<int>("display.tps", 240), 1.f, 1, 10000, ImGui::CalcItemWidth())) applyPhysics();
}}};
static Reg d4{{.id = "unlock-tps", .half = true, .name = "Unlock TPS", .window = W,
	.desc = "Sets the in-game FPS without changing the visual FPS to reduce input delay. Physics will not change unless using Physics Bypass",
	.cheat = true, .changed = [](bool) { applyPhysics(); }}};
static Reg d5{{.id = "physics-bypass", .name = "Physics Bypass", .window = W,
	.desc = "Unlocks the default 240/s physics limit, instead matching with either TPS/FPS, whichever is highest. This does NOT replicate 2.1 physics.",
	.cheat = true, .changed = [](bool) { applyPhysics(); }}};
static Reg d6{{.id = "physics-sync", .name = "Physics Sync", .window = W,
	.desc = "Similar to Physics Bypass, except the rate at which pads update is consistent to GD's standard physics, keeping alignment similar.",
	.cheat = true, .options = [] { if (optCheck("480 TPS/240", "physics-sync.480", false)) applyPhysics(); },
	.changed = [](bool) { applyPhysics(); }}};
static Reg d7{{.id = "vsync", .name = "Vertical Sync", .window = W, .desc = "Syncs FPS with display Hz, reducing screen tear",
	.changed = [](bool) { applyVsync(); }}};
static Reg d8{{.id = "lock-delta", .name = "Lock Delta", .window = W,
	.desc = "Locks the frame time (delta) during gameplay for consistency, used mainly for botting", .cheat = true}};
static Reg d9{{.id = "real-time", .name = "Real Time", .window = W,
	.desc = "Allows multiple passes per frame when using Lock Delta, mitigating slowdowns", .def = true}};
static Reg d10{{.kind = Kind::Custom, .id = "display.fullscreen", .name = "Fullscreen", .window = W, .draw = [] {
	static char const* modes[] = {"Windowed", "Exclusive", "Borderless", "Borderless Classic"};
	int& m = opt<int>("display.fullscreen", 0);
	ImGui::SetNextItemWidth(-1);
	if (ImGui::Combo("##fs", &m, modes, 4)) applyFullscreen();
}}};
#undef W

// ---- FPS / VSync -------------------------------------------------------------------------------

static void applyFps() {
	int const fps = std::max(1, opt<int>("display.fps", 240));
	if (on("unlock-fps")) CCDirector::get()->setAnimationInterval(1.0 / fps);
	else CCDirector::get()->setAnimationInterval(1.0 / 60);
}

static void applyVsync() {
	using SwapFn = BOOL(WINAPI*)(int);
	if (auto fn = reinterpret_cast<SwapFn>(wglGetProcAddress("wglSwapIntervalEXT"))) fn(on("vsync") ? 1 : 0);
}

class $modify(CCDirector) {
	void setAnimationInterval(double interval) {
		if (on("unlock-fps")) interval = 1.0 / std::max(1, opt<int>("display.fps", 240));
		CCDirector::setAnimationInterval(interval);
	}
};

// ---- Physics rate ---------------------------------------------------------------------------
// GJBaseGameLayer::getModifiedDelta / update convert time to ticks with the double 1/240 (RVA 0x835040; also used by
// getSavedPosition and loadUpToPosition, which then step at the same rate), and update() computes the step count as delta*60*4 (mulsd at RVA 0x340900, shared 4.0 constant).
// We replace the constant and point that one mulsd at our own 4.0-equivalent (tps/60) placed within ±2GB.

static double* s_stepsPer60 = nullptr;
static Patch* s_stepPatch = nullptr;
static Patch* s_mulPatch = nullptr;

static double* allocNear(uintptr_t target) {
	SYSTEM_INFO si;
	GetSystemInfo(&si);
	uintptr_t const gran = si.dwAllocationGranularity;
	for (uintptr_t a = (target & ~(gran - 1)) - gran; a > target - 0x7fff0000 + 0x400000; a -= gran)
		if (auto p = VirtualAlloc(reinterpret_cast<void*>(a), gran, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) return static_cast<double*>(p);
	return nullptr;
}

static int physicsTps() {
	int const fps = on("unlock-fps") ? opt<int>("display.fps", 240) : 60;
	int const tps = on("unlock-tps") ? opt<int>("display.tps", 240) : 0;
	int const top = std::max(fps, tps);
	if (on("physics-bypass")) return std::max(240, top);
	if (on("physics-sync")) return opt<bool>("physics-sync.480", false) ? 480 : std::max(240, (top + 239) / 240 * 240);
	return 240;
}

static void applyPhysics() {
	uintptr_t const base = geode::base::get();
	int const tps = physicsTps();
	double const step = 1.0 / tps;
	auto stepBytes = ByteVector(reinterpret_cast<uint8_t const*>(&step), reinterpret_cast<uint8_t const*>(&step) + 8);
	// the step count multiplier must be redirectable first, or the two patches would disagree
	if (!s_stepsPer60 && !(s_stepsPer60 = allocNear(base + 0x340908))) return log::error("physics: no near memory");
	if (!s_stepPatch) {
		if (auto r = Mod::get()->patch(reinterpret_cast<void*>(base + 0x835040), stepBytes)) s_stepPatch = r.unwrap();
		else return log::error("physics patch: {}", r.unwrapErr());
	} else (void)s_stepPatch->updateBytes(stepBytes);

	*s_stepsPer60 = tps / 60.0;
	if (!s_mulPatch) {
		uintptr_t const insn = base + 0x340900; // F2 0F 59 0D <disp32>
		auto disp = int32_t(reinterpret_cast<intptr_t>(s_stepsPer60) - intptr_t(insn + 8));
		ByteVector b(reinterpret_cast<uint8_t*>(&disp), reinterpret_cast<uint8_t*>(&disp) + 4);
		if (auto r = Mod::get()->patch(reinterpret_cast<void*>(insn + 4), b)) s_mulPatch = r.unwrap();
	}
	bool const active = tps != 240;
	if (active) {
		(void)s_stepPatch->enable();
		if (s_mulPatch) (void)s_mulPatch->enable();
	} else {
		(void)s_stepPatch->disable();
		if (s_mulPatch) (void)s_mulPatch->disable();
	}
}

$on_mod(Loaded) {
	Loader::get()->queueInMainThread([] {
		applyFps();
		applyVsync();
		applyPhysics();
		if (opt<int>("display.fullscreen", 0) == 2) applyFullscreen();
	});
}

// ---- TPS / Lock Delta ------------------------------------------------------------------------

class $modify(DisplayGame, GJBaseGameLayer) {
	struct Fields {
		double acc = 0;
	};
	void update(float dt) {
		bool const lock = on("lock-delta"), tps = on("unlock-tps");
		if (!lock && !tps) return GJBaseGameLayer::update(dt);
		double const step = 1.0 / std::max(1, tps ? opt<int>("display.tps", 240) : (on("unlock-fps") ? opt<int>("display.fps", 240) : 60));
		if (lock && !on("real-time")) return GJBaseGameLayer::update(float(step));
		// Split real time into fixed passes; cap at 60 per frame so a hitch doesn't spiral.
		auto f = m_fields.self();
		f->acc += dt;
		int n = 0;
		while (f->acc >= step && n < 60) {
			f->acc -= step;
			GJBaseGameLayer::update(float(step));
			++n;
		}
		if (n == 60) f->acc = 0;
	}
};

// ---- Fullscreen -----------------------------------------------------------------------------

static void applyFullscreen() {
	auto view = CCEGLView::get();
	HWND wnd = WindowFromDC(wglGetCurrentDC());
	static LONG_PTR savedStyle = 0;
	static RECT savedRect{};
	switch (opt<int>("display.fullscreen", 0)) {
		case 0:
			if (savedStyle) {
				SetWindowLongPtrW(wnd, GWL_STYLE, savedStyle);
				SetWindowPos(wnd, HWND_NOTOPMOST, savedRect.left, savedRect.top, savedRect.right - savedRect.left,
					savedRect.bottom - savedRect.top, SWP_FRAMECHANGED);
				savedStyle = 0;
			} else {
				view->toggleFullScreen(false, false, false);
			}
			break;
		case 1: view->toggleFullScreen(true, false, false); break;
		case 3: view->toggleFullScreen(true, true, false); break;
		case 2: {
			if (!savedStyle) {
				savedStyle = GetWindowLongPtrW(wnd, GWL_STYLE);
				GetWindowRect(wnd, &savedRect);
			}
			MONITORINFO mi{sizeof mi};
			GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &mi);
			SetWindowLongPtrW(wnd, GWL_STYLE, (savedStyle & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
			auto& r = mi.rcMonitor;
			// one pixel taller than the monitor keeps the driver from switching to exclusive mode
			SetWindowPos(wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top + 1, SWP_FRAMECHANGED);
			break;
		}
	}
}

// ---- Utility ----------------------------------------------------------------------------------

static void click(bool p1, int button) {
	auto gl = GJBaseGameLayer::get();
	if (!gl) return notify("Open a level first", true);
	gl->handleButton(true, button, p1);
	Loader::get()->queueInMainThread([p1, button] {
		if (auto g = GJBaseGameLayer::get()) g->handleButton(false, button, p1);
	});
}

static void clickRow(char const* label, bool p1) {
	float const w = ImGui::GetContentRegionAvail().x, s = ImGui::GetStyle().ItemSpacing.x;
	float const third = (w - 2 * s) / 3;
	if (ui::row(label, ui::Center, third) == ui::Left) click(p1, 1);
	ImGui::SameLine();
	if (ui::row(p1 ? "Left##1" : "Left##2", ui::Center, third) == ui::Left) click(p1, 2);
	ImGui::SameLine();
	if (ui::row(p1 ? "Right##1" : "Right##2", ui::Center, third) == ui::Left) click(p1, 3);
}

static void openFolder(std::string const& p) {
	ShellExecuteA(nullptr, "open", p.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

static GJGameLevel* openLevel() {
	if (auto pl = PlayLayer::get()) return pl->m_level;
	if (auto scene = CCScene::get())
		if (auto info = scene->getChildByType<LevelInfoLayer>(0)) return info->m_level;
	return nullptr;
}

#define W "Utility"
static Reg t1{{.kind = Kind::Custom, .id = "util.p1", .name = "P1 Click", .window = W, .draw = [] { clickRow("P1 Click", true); }}};
static Reg t2{{.kind = Kind::Custom, .id = "util.p2", .name = "P2 Click", .window = W, .draw = [] { clickRow("P2 Click", false); }}};
static Reg t3{{.kind = Kind::Button, .id = "util.uncomplete", .name = "Uncomplete Level", .window = W,
	.desc = "Removes completion and progress from the open level", .action = [] {
		auto lvl = openLevel();
		if (!lvl) return notify("Please open the level you want to uncomplete", true);
		GameStatsManager::get()->uncompleteLevel(lvl);
		notify("Level uncompleted! Save & load data to refresh your stats.");
	}}};
static Reg t4{{.kind = Kind::Button, .id = "util.restart", .half = true, .name = "Restart Level", .window = W, .action = [] {
	if (auto pl = PlayLayer::get()) pl->resetLevelFromStart();
}}};
static Reg t5{{.kind = Kind::Button, .id = "util.practice", .half = true, .name = "Practice Mode", .window = W, .action = [] {
	if (auto pl = PlayLayer::get()) pl->togglePracticeMode(!pl->m_isPracticeMode);
}}};
static Reg t6{{.kind = Kind::Button, .id = "util.options", .name = "Options", .window = W, .action = [] {
	if (auto l = OptionsLayer::create()) {
		CCScene::get()->addChild(l, 10000);
		l->showLayer(false);
	}
}}};
static Reg t7{{.kind = Kind::Button, .id = "util.resources", .half = true, .name = "Resources", .window = W,
	.action = [] { openFolder(dirs::getResourcesDir().string()); }}};
static Reg t8{{.kind = Kind::Button, .id = "util.appdata", .half = true, .name = "AppData", .window = W,
	.action = [] { openFolder(dirs::getSaveDir().string()); }}};
#undef W

// ---- Screenshot -------------------------------------------------------------------------------

static void copyToClipboard(CCImage* img) {
	int const w = img->getWidth(), h = img->getHeight();
	auto const* src = img->getData();
	size_t const stride = size_t(w) * 4;
	HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + stride * h);
	if (!mem) return;
	auto hdr = static_cast<BITMAPINFOHEADER*>(GlobalLock(mem));
	*hdr = {sizeof(BITMAPINFOHEADER), w, h, 1, 32, BI_RGB};
	auto dst = reinterpret_cast<uint8_t*>(hdr + 1);
	for (int y = 0; y < h; ++y) // DIB is bottom-up BGRA
		for (int x = 0; x < w; ++x) {
			auto s = src + size_t(y) * stride + x * 4;
			auto d = dst + size_t(h - 1 - y) * stride + x * 4;
			d[0] = s[2], d[1] = s[1], d[2] = s[0], d[3] = s[3];
		}
	GlobalUnlock(mem);
	if (OpenClipboard(WindowFromDC(wglGetCurrentDC()))) {
		EmptyClipboard();
		if (!SetClipboardData(CF_DIB, mem)) GlobalFree(mem);
		CloseClipboard();
	} else {
		GlobalFree(mem);
	}
}

static void screenshot() {
	auto scene = CCScene::get();
	if (!scene) return;
	auto size = CCDirector::get()->getWinSize();
	auto rt = CCRenderTexture::create(int(size.width), int(size.height));
	rt->begin();
	scene->visit();
	rt->end();
	auto img = rt->newCCImage(true);
	if (!img) return notify("Screenshot failed", true);
	auto dir = Mod::get()->getSaveDir() / "screenshots";
	std::filesystem::create_directories(dir.string());
	char name[64];
	std::time_t t = std::time(nullptr);
	std::strftime(name, sizeof name, "%Y-%m-%d_%H-%M-%S.png", std::localtime(&t));
	auto path = (dir / name).string();
	bool const ok = img->saveToFile(path.c_str(), false);
	if (on("screenshot.clipboard-toggle")) copyToClipboard(img);
	img->release();
	notify(ok ? fmt::format("Saved {}", name) : "Failed to save screenshot", !ok);
}

#define W "Screenshot"
static Reg sc1{{.kind = Kind::Button, .id = "screenshot", .name = "Screenshot", .window = W,
	.desc = "Saves the current frame to <save dir>/screenshots", .action = [] {
		// capture after the menu has faded out of the frame
		bool const wasOpen = menuOpen();
		setMenuOpen(false);
		Loader::get()->queueInMainThread([wasOpen] {
			screenshot();
			if (wasOpen) setMenuOpen(true);
		});
	}}};
static Reg sc2{{.id = "screenshot.clipboard-toggle", .name = "Copy to Clipboard", .window = W,
	.desc = "Also copies screenshots to the clipboard", .def = true}};
#undef W
