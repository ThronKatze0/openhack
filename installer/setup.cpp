// OpenHack standalone installer for Windows. Installs the bundled Geode loader (when the
// Geometry Dash folder has none yet) and OpenHack. Run it again to update or uninstall.
// Built by `./build.sh --dist`, which embeds the payload as RCDATA resources 1..4.
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <optional>
#include <regex>
#include <string>
#include <vector>

namespace fs = std::filesystem;

enum { RES_GEODE = 1, RES_UPDATER, RES_XINPUT, RES_MOD };
static constexpr wchar_t TITLE[] = L"OpenHack Setup";

static bool isGD(fs::path const& p) {
	return fs::exists(p / "GeometryDash.exe");
}

static int ask(std::wstring const& text, UINT flags) {
	return MessageBoxW(nullptr, text.c_str(), TITLE, flags);
}

// Steam's own folder plus every library listed in libraryfolders.vdf.
static std::optional<fs::path> findSteamGD() {
	wchar_t buf[MAX_PATH];
	DWORD size = sizeof buf;
	if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, buf, &size))
		return {};
	fs::path steam = buf;
	std::vector<fs::path> libs{steam};
	std::ifstream vdf(steam / "steamapps" / "libraryfolders.vdf");
	std::regex re(R"rx("path"\s*"(.*)")rx");
	std::smatch m;
	for (std::string line; std::getline(vdf, line);) {
		if (!std::regex_search(line, m, re)) continue;
		auto s = std::regex_replace(m[1].str(), std::regex(R"(\\\\)"), "\\");
		libs.emplace_back(std::u8string(s.begin(), s.end()));
	}
	for (auto& lib : libs)
		if (auto gd = lib / "steamapps" / "common" / "Geometry Dash"; isGD(gd)) return gd;
	return {};
}

static std::optional<fs::path> browse() {
	BROWSEINFOW bi{};
	bi.lpszTitle = L"Select your Geometry Dash folder (the one with GeometryDash.exe)";
	bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
	auto pidl = SHBrowseForFolderW(&bi);
	if (!pidl) return {};
	wchar_t buf[MAX_PATH];
	bool ok = SHGetPathFromIDListW(pidl, buf);
	CoTaskMemFree(pidl);
	if (!ok) return {};
	return fs::path(buf);
}

static bool extract(int id, fs::path const& to) {
	auto res = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)); // RT_RCDATA
	if (!res) return false;
	auto data = static_cast<char const*>(LockResource(LoadResource(nullptr, res)));
	std::ofstream out(to, std::ios::binary | std::ios::trunc);
	out.write(data, SizeofResource(nullptr, res));
	return out.good();
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); // the new-style folder dialog needs COM

	auto dir = findSteamGD();
	if (dir) {
		int r = ask(L"Found Geometry Dash at:\n" + dir->wstring() +
		                L"\n\nInstall OpenHack there? Choose No to pick another folder.",
		            MB_YESNOCANCEL | MB_ICONQUESTION);
		if (r == IDCANCEL) return 0;
		if (r == IDNO) dir.reset();
	}
	while (!dir) {
		dir = browse();
		if (!dir) return 0;
		if (!isGD(*dir)) {
			ask(L"There is no GeometryDash.exe in that folder. Pick the folder that has it.", MB_OK | MB_ICONWARNING);
			dir.reset();
		}
	}

	auto mod = *dir / "geode" / "mods" / "winklerv.openhack.geode";
	std::error_code ec;
	if (fs::exists(mod)) {
		int r = ask(L"OpenHack is already installed.\n\nYes: update it\nNo: uninstall it", MB_YESNOCANCEL | MB_ICONQUESTION);
		if (r == IDCANCEL) return 0;
		if (r == IDNO) {
			if (!fs::remove(mod, ec)) {
				ask(L"Could not remove OpenHack. Close Geometry Dash and try again.", MB_OK | MB_ICONERROR);
				return 1;
			}
			ask(L"OpenHack was removed. The Geode loader stays installed because other mods may use it.", MB_OK | MB_ICONINFORMATION);
			return 0;
		}
	}

	bool loader = !fs::exists(*dir / "Geode.dll");
	fs::create_directories(mod.parent_path(), ec);
	bool ok = (!loader || (extract(RES_GEODE, *dir / "Geode.dll") && extract(RES_UPDATER, *dir / "GeodeUpdater.exe") &&
	                       extract(RES_XINPUT, *dir / "XInput1_4.dll"))) &&
	          extract(RES_MOD, mod);
	if (!ok) {
		ask(L"Could not write to:\n" + dir->wstring() + L"\n\nClose Geometry Dash and try again.", MB_OK | MB_ICONERROR);
		return 1;
	}
	ask(L"OpenHack is installed.\n\nStart Geometry Dash and press Tab to open the menu.", MB_OK | MB_ICONINFORMATION);
	return 0;
}
