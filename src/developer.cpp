// "Developer" window: load a DLL into GD, snapshot / restore the save files.
#include "ui.hpp"
#include <filesystem>
#include <windows.h>
#include <commdlg.h>
#pragma comment(lib, "comdlg32.lib")

using namespace geode::prelude;
using namespace om;
namespace fs = std::filesystem;

static fs::path snapshotDir() {
	return fs::path(Mod::get()->getSaveDir().native()) / "snapshot";
}
static char const* const SAVE_FILES[] = {"CCGameManager.dat", "CCGameManager2.dat", "CCLocalLevels.dat", "CCLocalLevels2.dat"};

#define W "Developer"
static Reg d1{{.kind = Kind::Button, .id = "dev.inject", .name = "Inject DLL", .window = W, .desc = "Loads a DLL into the game", .action = [] {
	wchar_t buf[MAX_PATH] = L"";
	OPENFILENAMEW ofn{};
	ofn.lStructSize = sizeof ofn;
	ofn.lpstrFilter = L"DLL\0*.dll\0";
	ofn.lpstrFile = buf;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_NOCHANGEDIR | OFN_FILEMUSTEXIST;
	if (!GetOpenFileNameW(&ofn)) return;
	if (LoadLibraryW(buf)) notify("Injected " + fs::path(buf).filename().string());
	else notify(fmt::format("LoadLibrary failed ({})", GetLastError()), true);
}}};
static Reg d2{{.kind = Kind::Button, .id = "dev.snapshot", .half = true, .name = "Create Snapshot", .window = W,
	.desc = "Saves the game, then copies the save files aside", .action = [] {
		GameManager::get()->save(false);
		LocalLevelManager::get()->save(false);
		std::error_code ec;
		fs::create_directories(snapshotDir(), ec);
		fs::path const saves(dirs::getSaveDir().native());
		int n = 0;
		for (auto f : SAVE_FILES)
			if (fs::exists(saves / f, ec) && fs::copy_file(saves / f, snapshotDir() / f, fs::copy_options::overwrite_existing, ec)) ++n;
		notify(n ? fmt::format("Snapshot created ({} files)", n) : "Snapshot failed", n == 0);
	}}};
static Reg d3{{.kind = Kind::Button, .id = "dev.restore", .half = true, .name = "Restore Snapshot", .window = W,
	.desc = "Puts the snapshot's save files back and restarts the game", .action = [] {
		std::error_code ec;
		if (!fs::exists(snapshotDir() / SAVE_FILES[0], ec)) return notify("No snapshot", true);
		createQuickPopup("Restore Snapshot", "Replace your save with the snapshot and restart?", "Cancel", "Restore", [](auto, bool yes) {
			if (!yes) return;
			std::error_code ec;
			fs::path const saves(dirs::getSaveDir().native());
			for (auto f : SAVE_FILES)
				if (fs::exists(snapshotDir() / f, ec)) fs::copy_file(snapshotDir() / f, saves / f, fs::copy_options::overwrite_existing, ec);
			// skip GD's save-on-exit, which would overwrite what was just restored
			game::restart(false);
		});
	}}};
#undef W
