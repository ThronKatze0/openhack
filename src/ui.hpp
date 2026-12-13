#pragma once
// ImGui widgets shared by the windows.
#include "core.hpp"
#include <imgui.h>

namespace om::ui {

enum RowFlags {
	Active = 1,    // accent text
	ToggleBar = 2, // thin on/off bar on the right edge
	HasOpts = 4,   // little triangle bottom-right; right-click opens options
	Center = 8,    // centred label (buttons)
	Dim = 16,      // greyed label (placeholders)
	Dot = 32,      // small square on the right (popup lists)
};
enum Click { None = 0, Left = 1, Right = 2 };

float rowHeight();
Click row(char const* label, int flags, float width = 0.f);
// The standard row for a registered item (toggle/button/custom), incl. tooltip, options popup.
void itemRow(Item& it, float width = 0.f);
// A drag-value row whose label is produced by `fmt` ("Speed %.2fx").
bool dragRow(char const* id, char const* fmt, float& v, float speed, float min, float max, float width = 0.f);
bool dragRowInt(char const* id, char const* fmt, int& v, float speed, int min, int max, float width = 0.f);
bool inputRow(char const* id, char const* hint, std::string& s, float width = 0.f);
// Click, then press a key. Shows the key name.
bool keyRow(char const* id, char const* prefix, int& key, float width = 0.f);
float half();
std::string keyName(int key);

// Encoded keybind: low 16 bits enumKeyCodes, bit16 ctrl, bit17 shift, bit18 alt.
int currentMods();

} // namespace om::ui
