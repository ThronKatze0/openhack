#pragma once
// Feature registry + persistent options shared by every window.
#include <Geode/Geode.hpp>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace om {

// Brand name: the settings window title. Change it here only.
#define OM_BRAND "OpenHack"

// Window order and default column layout (column index per window).
struct WindowDef {
	char const* name;
	int column;
};
inline constexpr WindowDef WINDOWS[] = {
	{OM_BRAND, 0}, {"Screenshot", 0}, {"Profiles", 0}, {"Bypass", 1}, {"Speedhack", 1}, {"Cosmetic", 2},
	{"Level", 3}, {"Status", 4}, {"Creator", 4}, {"Universal", 5}, {"Cheat Safety", 6}, {"Interface", 6}, {"Icons", 6},
	{"Display", 7}, {"Keybinds", 7}, {"Developer", 7}, {"Utility", 8}, {"Replay", 8}, {"Capture", 8},
};

enum class Kind { Toggle, Button, Custom };

struct Item {
	Kind kind = Kind::Toggle;
	std::string id;     // persistent key; also used for keybinds
	bool half = false;  // half width; two consecutive half items share a line
	std::string name;   // label
	std::string window; // one of WINDOWS
	std::string desc;   // tooltip
	bool cheat = false; // default "counts as a cheat" under the Default ruleset
	bool def = false;   // Toggle: initial value
	std::function<void()> options; // contents of the right-click options popup
	std::function<void()> action;  // Button: what a click / keybind does
	std::function<void()> draw;    // Custom: draws the whole row
	std::function<void(bool)> changed; // Toggle: called after the value flips
};

std::vector<Item>& items(); // registration order == display order inside a window
Item* findItem(std::string_view id);

// `static Reg r{...}` at namespace scope registers an item before the game starts.
struct Reg {
	Reg(Item it);
};

// ---- persistent values ---------------------------------------------------------------------
// References stay valid forever (unordered_map never moves nodes), so hooks may cache them:
//   static bool& noclip = om::on("noclip");
void flushAll();
void registerFlush(std::function<void()> fn);
// Re-read every cached value from the mod's saved values (after a profile switch).
void reloadAll();
void registerReload(std::function<void()> fn);

template <class T>
std::unordered_map<std::string, T>& store() {
	static auto* m = [] {
		auto* p = new std::unordered_map<std::string, T>();
		registerFlush([p] {
			for (auto& [k, v] : *p) geode::Mod::get()->setSavedValue(k, v);
		});
		registerReload([p] {
			for (auto& [k, v] : *p) v = geode::Mod::get()->getSavedValue<T>(k, v);
		});
		return p;
	}();
	return *m;
}

template <class T>
T& opt(std::string const& key, T def = T{}) {
	auto& m = store<T>();
	auto it = m.find(key);
	if (it == m.end()) it = m.emplace(key, geode::Mod::get()->getSavedValue<T>(key, def)).first;
	return it->second;
}

bool& on(std::string const& id); // toggle value, default from the registered item
void setOn(std::string const& id, bool v); // flips + runs Item::changed

// ---- cheats / safe mode ----------------------------------------------------------------------
bool isCheat(Item const& it); // honours the active ruleset
bool cheating();              // any cheat toggle active (or speedhack != 1)
bool safeMode();              // Safe Mode, or Auto Safe Mode while cheating
std::vector<std::string> activeCheats();

// ---- misc shared helpers -------------------------------------------------------------------
double now(); // seconds, steady clock
void notify(std::string const& text, bool error = false);
cocos2d::ccColor3B accent3B();

// Option widgets used inside options popups; they edit opt<T>(key) in place.
bool optCheck(char const* label, std::string const& key, bool def = false);
bool optFloat(char const* label, std::string const& key, float def, float min, float max, char const* fmt = "%.2f");
bool optInt(char const* label, std::string const& key, int def, int min, int max);
bool optCombo(char const* label, std::string const& key, int def, std::vector<char const*> const& choices);
bool optText(char const* label, std::string const& key, char const* def = "");
bool optColor(char const* label, std::string const& key, cocos2d::ccColor3B def);
cocos2d::ccColor3B optColorValue(std::string const& key, cocos2d::ccColor3B def);

// Menu state (ui.cpp).
bool menuOpen();
void setMenuOpen(bool);

// Byte patch tied to a toggle: applied while `id` is on. `expect` must match the bytes at
// GD base + rva (guards against a different GD build); call from $on_mod(Loaded).
void bindPatch(std::string const& id, uintptr_t rva, std::vector<uint8_t> expect, std::vector<uint8_t> bytes);

// Frame stepper / speed shared state (bypass.cpp & level.cpp)
float speed(); // effective speedhack multiplier (1 when disabled)

} // namespace om
