// Menu renderer, brand settings window, "Keybinds" window, global hotkeys.
#include "ui.hpp"
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/utils/Keyboard.hpp>
#include <imgui-cocos.hpp>
#include <imgui_internal.h>
#include <algorithm>
#include <filesystem>
#include <map>
#include <sstream>
#include <windows.h>

using namespace geode::prelude;

namespace om {

static bool s_open = false;
static double s_toggledAt = -10.0;
static std::string s_search;
static bool s_focusSearch = false;
static bool s_sortRequested = false;
static std::map<std::string, float> s_heights;
static std::map<std::string, ImVec2> s_pos; // where each window sits once the animation is over
static int s_layoutFrames = 3;              // frames left in which windows are snapped into columns
static float s_scale = 1.f;                 // effective scale: fit-to-screen * Interface Scale

// Design size of one column at scale 1; the whole menu is scaled to fit the screen.
constexpr float COL_W = 200.f, COL_GAP = 6.f, MARGIN = 6.f;
// Design heights at scale 1 (see applyStyle): 15px font, FramePadding.y 3, ItemSpacing.y 2, WindowPadding 3.
constexpr float ROW_H = 15 + 2 * 3 + 2, WIN_EXTRA = (15 + 2 * 3) + 2 * 3 - 2; // title bar + padding - last spacing

static std::vector<Item*> windowItems(char const* name) {
	std::vector<Item*> v;
	for (auto& it : items())
		if (it.window == name) v.push_back(&it);
	return v;
}
// Index of the first item of each row: two consecutive half items share a row.
static std::vector<size_t> rowStarts(std::vector<Item*> const& list) {
	std::vector<size_t> v;
	for (size_t i = 0; i < list.size(); ++i) {
		v.push_back(i);
		if (list[i]->half && i + 1 < list.size() && list[i + 1]->half) ++i;
	}
	return v;
}

// A window, or the part of one that continues in the next column: its items [first, last).
struct Piece {
	WindowDef const* w;
	int part;
	size_t first, last;
	int col;
	float h; // design height
};

// Windows go down the columns in WINDOWS order; a new `column` hint starts a new column, a window
// that doesn't fit below the previous one moves to the next, and one taller than the screen is split.
// The column holding the tail of a split window stays open for the windows that follow.
static std::vector<Piece> layout(float s, int& cols) {
	float const maxH = (ImGui::GetIO().DisplaySize.y - 2 * MARGIN) / s;
	std::vector<Piece> out;
	int col = -1, hint = -1;
	float y = 0;
	bool tail = false; // current column started with the rest of a split window
	for (auto& w : WINDOWS) {
		auto const list = windowItems(w.name);
		auto const starts = rowStarts(list);
		if (starts.empty()) continue;
		if (w.column != hint) {
			hint = w.column;
			if (!tail) ++col, y = 0;
			tail = false;
		}
		size_t r = 0;
		int part = 0;
		while (r < starts.size()) {
			size_t const left = starts.size() - r;
			int const fit = int((maxH - y - WIN_EXTRA) / ROW_H);
			size_t take = left;
			if (int(left) > fit) {
				bool const fitsFresh = WIN_EXTRA + left * ROW_H <= maxH;
				if (y > 0 && (fitsFresh || fit < 3)) { // start over in the next column
					++col, y = 0;
					continue;
				}
				take = size_t(std::max(fit, 1));
			}
			size_t const last = r + take < starts.size() ? starts[r + take] : list.size();
			float const h = WIN_EXTRA + take * ROW_H;
			out.push_back({&w, part++, starts[r], last, col, h});
			y += h + COL_GAP;
			r += take;
			if (r < starts.size()) ++col, y = 0, tail = true;
		}
	}
	cols = col + 1;
	return out;
}

// Largest scale at which the whole layout fits the screen, times Interface Scale.
static float fitScale() {
	auto ds = ImGui::GetIO().DisplaySize;
	if (ds.x <= 0 || ds.y <= 0) return 1.f;
	float const user = opt<float>("ui.scale", 1.f);
	static ImVec2 cachedFor{-1, -1};
	static float cached = 1.f;
	if (cachedFor.x != ds.x || cachedFor.y != ds.y) {
		cachedFor = ds;
		int hints = 0;
		for (auto& w : WINDOWS) hints = std::max(hints, w.column + 1);
		float s = std::min((ds.x - 2 * MARGIN) / (hints * (COL_W + COL_GAP)), 4.f);
		for (int cols = 0; s > 0.3f; s *= 0.97f)
			if (layout(s, cols); cols * (COL_W + COL_GAP) * s <= ds.x - 2 * MARGIN + COL_GAP * s) break;
		cached = std::clamp(s, 0.3f, 4.f);
	}
	return cached * user;
}

bool menuOpen() { return s_open; }
void setMenuOpen(bool v) {
	if (v == s_open) return;
	s_open = v;
	s_toggledAt = now();
	if (v && on("auto-select")) s_focusSearch = true;
	if (!v) {
		flushAll();
		if (ImGui::GetCurrentContext()) { // drop search-box focus so keys go back to the game
			ImGui::ClearActiveID();
			ImGui::FocusWindow(nullptr);
		}
	}
}

namespace ui {

static ImVec4 col(ccColor3B c, float a = 1.f) { return {c.r / 255.f, c.g / 255.f, c.b / 255.f, a}; }
static ImU32 u32(ImVec4 v) { return ImGui::ColorConvertFloat4ToU32(v); }

float rowHeight() { return ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2; }
float half() { return (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2; }

Click row(char const* label, int flags, float width) {
	float const w = width > 0 ? width : ImGui::GetContentRegionAvail().x;
	float const h = rowHeight();
	ImVec2 const p = ImGui::GetCursorScreenPos();
	ImGui::PushID(label);
	ImGui::InvisibleButton("##row", {w, h}, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
	bool const hovered = ImGui::IsItemHovered();
	Click click = None;
	if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) click = Left;
	if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) click = Right;
	ImGui::PopID();

	auto* dl = ImGui::GetWindowDrawList();
	auto& st = ImGui::GetStyle();
	ImVec4 const accent = col(accent3B());
	// Smoothly animated hover / active amounts, kept in ImGui's per-window storage.
	float const dt = std::min(ImGui::GetIO().DeltaTime * 14.f, 1.f);
	auto* store = ImGui::GetStateStorage();
	ImGuiID const id = ImGui::GetID(label);
	float& hov = *store->GetFloatRef(id ^ 0x1001, 0.f);
	float& act = *store->GetFloatRef(id ^ 0x2002, flags & Active ? 1.f : 0.f);
	hov += ((hovered ? 1.f : 0.f) - hov) * dt;
	act += ((flags & Active ? 1.f : 0.f) - act) * dt;
	ImVec4 const base = st.Colors[ImGuiCol_FrameBg], hi = st.Colors[ImGuiCol_FrameBgHovered];
	ImVec4 bg{base.x + (hi.x - base.x) * hov, base.y + (hi.y - base.y) * hov, base.z + (hi.z - base.z) * hov, base.w * st.Alpha};
	dl->AddRectFilled(p, {p.x + w, p.y + h}, u32(bg));
	if (act > 0.01f) // faint accent wash behind enabled rows
		dl->AddRectFilledMultiColor(p, {p.x + w, p.y + h}, u32({accent.x, accent.y, accent.z, 0.f}), u32({accent.x, accent.y, accent.z, 0.14f * act * st.Alpha}),
			u32({accent.x, accent.y, accent.z, 0.14f * act * st.Alpha}), u32({accent.x, accent.y, accent.z, 0.f}));

	// Clicking the triangle area also opens the options.
	if (flags & HasOpts) {
		float const t = h * 0.45f;
		ImVec2 const br{p.x + w - (flags & ToggleBar ? 6.f : 2.f), p.y + h - 2.f};
		dl->AddTriangleFilled(br, {br.x - t, br.y}, {br.x, br.y - t}, ImGui::GetColorU32(ImGuiCol_TextDisabled));
		if (click == Left && ImGui::GetMousePos().x > br.x - t) click = Right;
	}
	if (flags & ToggleBar) {
		float const bw = std::round(3.f * s_scale);
		dl->AddRectFilled({p.x + w - bw, p.y + 2.f}, {p.x + w, p.y + h - 2.f}, ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.5f));
		float const grow = (h - 4.f) * act; // bar fills from the middle when enabled
		float const mid = p.y + h / 2;
		if (act > 0.01f) dl->AddRectFilled({p.x + w - bw, mid - grow / 2}, {p.x + w, mid + grow / 2}, u32({accent.x, accent.y, accent.z, st.Alpha}));
	}
	if (flags & Dot) {
		float const d = h * 0.18f;
		ImVec2 const c{p.x + w - h * 0.5f, p.y + h * 0.5f};
		dl->AddRectFilled({c.x - d, c.y - d}, {c.x + d, c.y + d}, ImGui::GetColorU32(ImGuiCol_TextDisabled));
	}

	ImVec4 const tx = st.Colors[flags & Dim ? ImGuiCol_TextDisabled : ImGuiCol_Text];
	ImU32 const tc = u32({tx.x + (accent.x - tx.x) * act, tx.y + (accent.y - tx.y) * act, tx.z + (accent.z - tx.z) * act, tx.w * st.Alpha});
	ImVec2 const ts = ImGui::CalcTextSize(label, nullptr, true);
	float const x = flags & Center ? p.x + (w - ts.x) / 2 : p.x + st.FramePadding.x;
	dl->PushClipRect(p, {p.x + w - 4.f, p.y + h}, true);
	dl->AddText({x, p.y + st.FramePadding.y}, tc, label, ImGui::FindRenderedTextEnd(label));
	dl->PopClipRect();
	return click;
}

static void tooltip(std::string const& desc) {
	if (!desc.empty() && opt<bool>("misc.tooltips", true) && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
		ImGui::SetTooltip("%s", desc.c_str());
}

void itemRow(Item& it, float width) {
	ImGui::PushID(it.id.c_str());
	if (it.kind == Kind::Custom) {
		if (width > 0) ImGui::SetNextItemWidth(width);
		it.draw();
		tooltip(it.desc);
		ImGui::PopID();
		return;
	}
	int flags = it.options ? HasOpts : 0;
	if (it.kind == Kind::Toggle) flags |= ToggleBar | (on(it.id) ? Active : 0);
	else flags |= Center;
	Click c = row(it.name.c_str(), flags, width);
	tooltip(it.desc);
	if (c == Left) {
		if (it.kind == Kind::Toggle) setOn(it.id, !on(it.id));
		else if (it.action) it.action();
	}
	if (c == Right && it.options) ImGui::OpenPopup("##opts");
	if (it.options && ImGui::BeginPopup("##opts")) {
		ImGui::TextDisabled("%s", it.name.c_str());
		ImGui::Separator();
		it.options();
		ImGui::EndPopup();
	}
	ImGui::PopID();
}

static void styleFrame(float width) {
	ImGui::SetNextItemWidth(width > 0 ? width : ImGui::GetContentRegionAvail().x);
}

bool dragRow(char const* id, char const* fmt, float& v, float speed, float min, float max, float width) {
	styleFrame(width);
	return ImGui::DragFloat(id, &v, speed, min, max, fmt, ImGuiSliderFlags_AlwaysClamp);
}
bool dragRowInt(char const* id, char const* fmt, int& v, float speed, int min, int max, float width) {
	styleFrame(width);
	return ImGui::DragInt(id, &v, speed, min, max, fmt, ImGuiSliderFlags_AlwaysClamp);
}
bool inputRow(char const* id, char const* hint, std::string& s, float width) {
	char buf[512];
	std::snprintf(buf, sizeof buf, "%s", s.c_str());
	styleFrame(width);
	if (!ImGui::InputTextWithHint(id, hint, buf, sizeof buf)) return false;
	s = buf;
	return true;
}

std::string keyName(int key) {
	if (!key) return "None";
	std::string s;
	int const mods = key >> 16;
	if (mods & KeyboardModifier::Control) s += "Ctrl+";
	if (mods & KeyboardModifier::Shift) s += "Shift+";
	if (mods & KeyboardModifier::Alt) s += "Alt+";
	char const* n = CCKeyboardDispatcher::get()->keyToString(enumKeyCodes(key & 0xffff));
	s += n ? n : fmt::format("#{}", key & 0xffff);
	return s;
}

// Key capture: the next key press (not a modifier) is written to s_captureTarget.
static int* s_captureTarget = nullptr;
static bool s_captured = false;

bool keyRow(char const* id, char const* prefix, int& key, float width) {
	bool const capturing = s_captureTarget == &key;
	std::string label = capturing ? std::string(prefix) + "..." : std::string(prefix) + keyName(key);
	ImGui::PushID(id);
	Click c = row(label.c_str(), capturing ? Active : 0, width);
	ImGui::PopID();
	if (c == Left) s_captureTarget = capturing ? nullptr : &key;
	if (c == Right) key = 0;
	if (s_captured && capturing) {
		s_captured = false;
		s_captureTarget = nullptr;
		return true;
	}
	return c == Right;
}

} // namespace ui

// ---- keybinds ------------------------------------------------------------------------------

static std::map<std::string, int> parseBinds() {
	std::map<std::string, int> r;
	std::istringstream in(opt<std::string>("keybinds"));
	std::string id;
	int key;
	while (in >> id >> key) r[id] = key;
	return r;
}
static std::map<std::string, int>& binds() {
	static std::map<std::string, int>* m = [] {
		auto* p = new std::map<std::string, int>(parseBinds());
		registerReload([p] { *p = parseBinds(); });
		return p;
	}();
	return *m;
}
static void saveBinds() {
	std::string s;
	for (auto& [id, k] : binds()) s += fmt::format("{} {}\n", id, k);
	opt<std::string>("keybinds") = s;
	Mod::get()->setSavedValue("keybinds", s);
}

static void runBind(Item& it) {
	if (it.kind == Kind::Toggle) {
		setOn(it.id, !on(it.id));
		notify(fmt::format("{}: {}", it.name, on(it.id) ? "On" : "Off"));
	} else if (it.action) {
		it.action();
	}
}

static bool onKey(KeyboardInputData& e) {
	if (e.action == KeyboardInputData::Action::Release) return false;
	int const k = int(e.key) | int(e.modifiers.value & 7) << 16;
	bool const isModifier = e.key == KEY_Shift || e.key == KEY_Control || e.key == KEY_Alt || e.key == KEY_LeftShift ||
		e.key == KEY_RightShift || e.key == KEY_LeftControl || e.key == KEY_RightContol || e.key == KEY_LeftMenu ||
		e.key == KEY_RightMenu;

	if (ui::s_captureTarget && !isModifier && e.action == KeyboardInputData::Action::Press) {
		*ui::s_captureTarget = e.key == KEY_Escape ? 0 : k;
		ui::s_captured = true;
		return true;
	}
	if (e.action == KeyboardInputData::Action::Repeat) return false;
	bool const typing = ImGui::GetCurrentContext() && ImGui::GetIO().WantTextInput;
	// Keys that type a character in a text box: letters, digits, space, numpad, punctuation.
	bool const printable = (e.key >= 0x20 && e.key <= 0x5A) || (e.key >= 0x60 && e.key <= 0x6F) || (e.key >= 0xBA && e.key <= 0xDF);

	// The menu key wins even while the search box has focus (otherwise ImGui uses Tab to move between fields),
	// unless it's a key that would type into the box.
	int const menuKey = opt<int>("menu-key", KEY_Tab), altKey = opt<int>("alt-key", 0);
	if ((k == menuKey || (altKey && k == altKey)) && !isModifier && !(typing && printable)) {
		setMenuOpen(!s_open);
		return true;
	}
	if (typing) return false;
	if (on("keybinds.disable-editor") && LevelEditorLayer::get()) return false;
	bool used = false;
	for (auto& [id, key] : binds())
		if (key == k)
			if (auto it = findItem(id)) {
				runBind(*it);
				used = true;
			}
	return used && !opt<bool>("misc.fallthrough", false);
}

// A window's DPI mode comes from the thread that creates it. If GD's main thread isn't per-monitor
// aware, a scaled monitor (200% here) gives GD a half-size window that is stretched up and
// everything, the menu most of all, is blurry. Mods load on the main thread before GD creates its
// window, so make the thread per-monitor aware here; GD then renders at the real resolution.
$execute {
	SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
}

$execute {
	// runs before gd-imgui-cocos (priority 0), which would otherwise hand the menu key to ImGui
	KeyboardInputEvent().listen(+[](KeyboardInputData& e) { return onKey(e); }, -100).leak();
}

// ---- style ---------------------------------------------------------------------------------

static void applyStyle() {
	auto& st = ImGui::GetStyle();
	st = ImGuiStyle();
	ImGui::StyleColorsDark(&st);
	float const s = s_scale = fitScale();
	st.WindowRounding = 0;
	st.FrameRounding = 0;
	st.PopupRounding = 2;
	st.WindowBorderSize = 0;
	st.PopupBorderSize = 1;
	st.WindowPadding = {3, 3};
	st.ItemSpacing = {3, 2};
	st.FramePadding = {6, 3};
	st.ScrollbarSize = 0;
	st.WindowTitleAlign = {0.5f, 0.5f};
	st.WindowMenuButtonPosition = ImGuiDir_Left;
	st.ScaleAllSizes(s);
	st.FontScaleMain = std::round(s * 15.f) / 17.f; // font loaded at 17px; menu designed around 15px; whole-pixel size stays sharp

	auto const a = ui::col(accent3B());
	auto const bg = ui::col(optColorValue("theme.bg", {30, 30, 30}), opt<float>("theme.opacity", 0.96f));
	auto const row = ui::col(optColorValue("theme.row", {44, 44, 44}));
	auto const txt = ui::col(optColorValue("theme.text", {235, 235, 235}));
	auto* c = st.Colors;
	c[ImGuiCol_WindowBg] = bg;
	c[ImGuiCol_PopupBg] = {bg.x, bg.y, bg.z, 0.98f};
	c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = c[ImGuiCol_TitleBgCollapsed] = a;
	c[ImGuiCol_FrameBg] = row;
	c[ImGuiCol_FrameBgHovered] = {row.x + .08f, row.y + .08f, row.z + .08f, 1};
	c[ImGuiCol_FrameBgActive] = {row.x + .12f, row.y + .12f, row.z + .12f, 1};
	c[ImGuiCol_Text] = txt;
	c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrab] = c[ImGuiCol_SliderGrabActive] = a;
	c[ImGuiCol_Button] = row;
	c[ImGuiCol_ButtonHovered] = c[ImGuiCol_FrameBgHovered];
	c[ImGuiCol_ButtonActive] = {a.x, a.y, a.z, 0.7f};
	c[ImGuiCol_Header] = c[ImGuiCol_HeaderHovered] = {a.x, a.y, a.z, 0.5f};
	c[ImGuiCol_HeaderActive] = a;
	c[ImGuiCol_TextSelectedBg] = {a.x, a.y, a.z, 0.4f};
	c[ImGuiCol_Separator] = {a.x, a.y, a.z, 0.5f};
}

static void loadFont() {
	auto& io = ImGui::GetIO();
	for (auto path : {"C:\\Windows\\Fonts\\segoeui.ttf", "C:\\Windows\\Fonts\\tahoma.ttf", "C:\\Windows\\Fonts\\arial.ttf"})
		if (std::filesystem::exists(path)) {
			// whole-pixel glyph placement: unhinted text drawn between pixels looks blurry
			ImFontConfig cfg;
			cfg.PixelSnapH = true;
			cfg.OversampleH = cfg.OversampleV = 1;
			if (io.Fonts->AddFontFromFileTTF(path, 17.f, &cfg)) return;
		}
}

// ---- windows -------------------------------------------------------------------------------

static bool matches(Item const& it) {
	if (s_search.empty()) return true;
	auto lower = [](std::string s) {
		std::ranges::transform(s, s.begin(), ::tolower);
		return s;
	};
	return it.kind != Kind::Custom && lower(it.name).find(lower(s_search)) != std::string::npos;
}

static float easeOutCubic(float t) { return 1 - std::pow(1 - t, 3.f); }
static float easeInCubic(float t) { return t * t * t; }

// Each window flies in from (and out to) its own random point just off screen.
// Short, no overshoot, small random stagger so it reads as one motion.
struct Fly {
	ImVec2 dir;  // unit direction from the window's target position to its off-screen start
	float delay; // 0..1, fraction of the stagger budget
};
static std::map<std::string, Fly> s_fly;
static double s_flySeed = -1;
static float animDur() { return std::max(0.f, opt<float>("ui.anim-time", 150.f) / 1000.f); }
constexpr float STAGGER = 0.2f; // max extra delay, as a fraction of the duration

static ImVec2 flyOffset(char const* name, float& alpha) {
	float const dur = animDur();
	if (dur <= 0) {
		alpha = s_open ? 1.f : 0.f;
		return {0, 0};
	}
	if (s_flySeed != s_toggledAt) { // new random paths on every open/close
		s_flySeed = s_toggledAt;
		s_fly.clear();
	}
	auto it = s_fly.find(name);
	if (it == s_fly.end()) {
		float const ang = float(std::rand()) / RAND_MAX * 6.2831853f;
		it = s_fly.emplace(name, Fly{{std::cos(ang), std::sin(ang)}, float(std::rand()) / RAND_MAX}).first;
	}
	auto const ds = ImGui::GetIO().DisplaySize;
	float const dist = std::hypot(ds.x, ds.y); // far enough to start fully off screen from anywhere
	float const elapsed = float(now() - s_toggledAt) - it->second.delay * STAGGER * dur;
	float const t = std::clamp(elapsed / dur, 0.f, 1.f);
	float k; // 1 = fully off screen, 0 = in place
	if (s_open) {
		k = 1 - easeOutCubic(t);
		alpha = std::min(1.f, t * 3);
	} else {
		k = easeInCubic(t);
		alpha = 1 - t * t;
	}
	return {it->second.dir.x * dist * k, it->second.dir.y * dist * k};
}
static bool animating() { return float(now() - s_toggledAt) < animDur() * (1 + STAGGER); }

static void drawWindow(Piece const& p, std::string const& id, ImVec2 pos, bool forcePos) {
	auto const& w = *p.w;
	auto const all = windowItems(w.name);
	std::vector<Item*> list;
	for (size_t i = p.first; i < p.last; ++i)
		if (matches(*all[i]) || std::string_view(w.name) == OM_BRAND) list.push_back(all[i]);
	if (list.empty()) {
		s_heights.erase(id);
		return;
	}

	float const width = COL_W * s_scale;
	if (forcePos || !s_pos.contains(id)) s_pos[id] = pos;
	float alpha;
	ImVec2 const off = flyOffset(id.c_str(), alpha);
	bool const anim = animating();
	if (anim || forcePos) ImGui::SetNextWindowPos({s_pos[id].x + off.x, s_pos[id].y + off.y}, ImGuiCond_Always);
	float const maxH = std::max(ImGui::GetIO().DisplaySize.y - s_pos[id].y - MARGIN, ImGui::GetFrameHeight() * 4);
	ImGui::SetNextWindowSizeConstraints({width, 0}, {width, maxH});
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
	bool const open = ImGui::Begin(id.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoScrollbar);
	ImGui::PopStyleVar();
	if (!anim) s_pos[id] = ImGui::GetWindowPos(); // remember where the user dragged it
	// soft drop shadow
	{
		auto* bg = ImGui::GetBackgroundDrawList();
		ImVec2 const a = ImGui::GetWindowPos(), b{a.x + ImGui::GetWindowWidth(), a.y + ImGui::GetWindowHeight()};
		for (int i = 1; i <= 6; ++i) {
			float const o = i * s_scale;
			bg->AddRectFilled({a.x - o + 2, a.y - o + 3}, {b.x + o + 2, b.y + o + 3}, IM_COL32(0, 0, 0, int(14 * alpha)));
		}
	}
	if (!open) {
		s_heights[id] = ImGui::GetWindowHeight();
		ImGui::End();
		return;
	}
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
	for (size_t i = 0; i < list.size(); ++i) {
		if (list[i]->half && i + 1 < list.size() && list[i + 1]->half) {
			float const hw = ui::half();
			ui::itemRow(*list[i], hw);
			ImGui::SameLine();
			ui::itemRow(*list[++i], hw);
		} else {
			ui::itemRow(*list[i], list[i]->half ? ui::half() : 0.f);
		}
	}
	ImGui::PopStyleVar();
	s_heights[id] = ImGui::GetWindowHeight();
	ImGui::End();
}

static void drawMenu(float alpha) {
	// Re-fit when the game window is resized or Interface Scale changes.
	if (std::abs(fitScale() - s_scale) > 0.001f) {
		applyStyle();
		s_layoutFrames = 3;
	}
	if (std::exchange(s_sortRequested, false)) s_layoutFrames = 3;
	// heights are only known after a window has been drawn once, so snap for a few frames
	bool const force = s_layoutFrames > 0;
	if (force) --s_layoutFrames;

	auto ds = ImGui::GetIO().DisplaySize;
	if (opt<int>("ui.backdrop", 1) == 1)
		ImGui::GetBackgroundDrawList()->AddRectFilled({0, 0}, ds, IM_COL32(0, 0, 0, int(90 * alpha)));

	int cols = 0;
	auto const pieces = layout(s_scale, cols);
	float const colW = (COL_W + COL_GAP) * s_scale;
	float const x0 = std::max(MARGIN, (ds.x - cols * colW + COL_GAP * s_scale) / 2); // centre the block
	std::vector<float> colY(cols);
	for (auto& p : pieces) {
		// continuation parts share the title but need their own ImGui window
		std::string const id = p.part ? fmt::format("{}###{}#{}", p.w->name, p.w->name, p.part) : std::string(p.w->name);
		ImVec2 pos{x0 + p.col * colW, MARGIN + colY[p.col]};
		colY[p.col] += (s_heights.contains(id) ? s_heights[id] : p.h * s_scale) + COL_GAP * s_scale;
		drawWindow(p, id, pos, force);
	}
}

static void drawIcon() {
	if (!on("icon-hotkey")) return;
	ImGui::SetNextWindowPos({8, ImGui::GetIO().DisplaySize.y - 60}, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowBgAlpha(0.6f);
	ImGui::Begin("##omicon", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
	if (ImGui::Button("OH")) setMenuOpen(!s_open);
	ImGui::End();
}

static void frame() {
	// The backend sizes ImGui from cocos's frame size, which is half the real pixels when cocos
	// is in its retina mode (framebuffer 2x the frame). ImGui then rasterizes text at half
	// resolution and it gets stretched: blurry. Like Mega Hack, take the real pixel size from the
	// window; ImGui uses this scale as the font rasterizer density, so text is drawn 1:1.
	auto& io = ImGui::GetIO();
	RECT rc{};
	if (GetClientRect(WindowFromDC(wglGetCurrentDC()), &rc) && rc.right > 0 && io.DisplaySize.x > 0) {
		float const fb = float(rc.right) / io.DisplaySize.x;
		io.DisplayFramebufferScale = {fb, fb};
	}
	drawIcon();
	if (!s_open && !animating()) return;
	float const dur = opt<float>("ui.anim-time", 150.f) / 1000.f;
	float const t = dur > 0 ? std::clamp(float(now() - s_toggledAt) / dur, 0.f, 1.f) : 1.f;
	drawMenu(s_open ? t : 1 - t);
}

$on_mod(Loaded) {
	ImGuiCocos::get()
		.setup([] {
			static std::string ini = (Mod::get()->getSaveDir() / "imgui.ini").string();
			ImGui::GetIO().IniFilename = nullptr;
			(void)ini;
			loadFont();
			applyStyle();
		})
		.draw([] {
			frame();
		});
}

// ---- brand settings window --------------------------------------------------------------------

#define W OM_BRAND
static Reg r_search{{.kind = Kind::Custom, .id = "search", .half = true, .name = "Search", .window = W, .draw = [] {
	if (std::exchange(s_focusSearch, false)) ImGui::SetKeyboardFocusHere();
	ui::inputRow("##search", "Search", s_search, ImGui::CalcItemWidth());
}}};
static Reg r_autosel{{.id = "auto-select", .half = true, .name = "Auto-Select", .window = W,
	.desc = "Focus the search box when the menu opens", .def = true}};
static Reg r_theme{{.kind = Kind::Button, .id = "theme", .name = "Theme", .window = W, .desc = "Menu colours",
	.options = [] {
		bool c = false;
		c |= optColor("Accent", "theme.accent", {236, 64, 122});
		c |= optColor("Background", "theme.bg", {30, 30, 30});
		c |= optColor("Rows", "theme.row", {44, 44, 44});
		c |= optColor("Text", "theme.text", {235, 235, 235});
		c |= optFloat("Opacity", "theme.opacity", 0.96f, 0.2f, 1.f);
		static std::pair<char const*, ccColor3B> presets[] = {
			{"Barbie", {236, 64, 122}}, {"Radish", {220, 50, 50}}, {"Navy", {40, 70, 160}},
			{"Cyanish", {0, 150, 160}}, {"Greener", {40, 150, 70}}, {"Orange", {235, 120, 30}}};
		for (auto& [n, col] : presets) {
			if (ImGui::SmallButton(n)) {
				opt<int>("theme.accent") = col.r << 16 | col.g << 8 | col.b;
				c = true;
			}
			ImGui::SameLine();
		}
		ImGui::NewLine();
		if (c) applyStyle();
	},
	.action = [] { ImGui::OpenPopup("##opts"); }}};

static Reg r_rules{{.kind = Kind::Button, .id = "rulesets", .name = "Rulesets", .window = W,
	.desc = "Choose which hacks count as cheats",
	.options = [] {
		optCombo("Ruleset", "ruleset", 0, {"Default", "Custom"});
		if (opt<int>("ruleset", 0) != 1) {
			ImGui::TextDisabled("Switch to Custom to edit");
			return;
		}
		ImGui::BeginChild("##rules", {ImGui::GetFontSize() * 16, ImGui::GetFontSize() * 20});
		for (auto& it : items())
			if (it.kind == Kind::Toggle) optCheck(it.name.c_str(), "rule." + it.id, it.cheat);
		ImGui::EndChild();
	},
	.action = [] { ImGui::OpenPopup("##opts"); }}};

static Reg r_alt{{.kind = Kind::Custom, .id = "alt-key", .half = true, .name = "Alt Hotkey", .window = W,
	.desc = "Second key that opens the menu (menu key in Miscellaneous)",
	.draw = [] { ui::keyRow("alt", "Alt: ", opt<int>("alt-key", 0), ImGui::CalcItemWidth()); }}};
static Reg r_icon{{.id = "icon-hotkey", .half = true, .name = "Icon Hotkey", .window = W,
	.desc = "Show a clickable button that opens the menu"}};

static Reg r_scale{{.kind = Kind::Custom, .id = "ui.scale", .name = "Interface Scale", .window = W, .draw = [] {
	auto& s = opt<float>("ui.scale", 1.f);
	if (ui::dragRow("##scale", "Interface Scale %.1fx", s, 0.01f, 0.5f, 3.f)) {}
	if (ImGui::IsItemDeactivatedAfterEdit()) {
		applyStyle();
		s_sortRequested = true;
	}
}}};
static Reg r_anim{{.kind = Kind::Custom, .id = "ui.anim-time", .name = "Animations", .window = W, .draw = [] {
	ui::dragRow("##anim", "Animations %.0fms", opt<float>("ui.anim-time", 150.f), 2.f, 0.f, 1000.f);
}}};
static Reg r_sort{{.kind = Kind::Button, .id = "sort", .name = "Sort Interface", .window = W,
	.desc = "Snap every window back into columns", .action = [] { s_sortRequested = true; }}};
static Reg r_misc{{.kind = Kind::Button, .id = "misc", .name = "Miscellaneous", .window = W,
	.options = [] {
		ui::keyRow("menukey", "Menu key: ", opt<int>("menu-key", KEY_Tab), ImGui::GetFontSize() * 12);
		optCheck("Show tooltips", "misc.tooltips", true);
		optCheck("Fallthrough keybinds", "misc.fallthrough", false);
		optCombo("Background", "ui.backdrop", 1, {"None", "Dim"});
		ImGui::TextDisabled("Fallthrough: keybound keys also reach the game");
	},
	.action = [] { ImGui::OpenPopup("##opts"); }}};
#undef W

// ---- Keybinds window -----------------------------------------------------------------------

static int s_pendingKey = 0;

static void listPopup(char const* id, std::function<void(Item&)> const& body) {
	if (!ImGui::BeginPopup(id)) return;
	static std::string filter;
	ui::inputRow("##f", "Filter", filter, ImGui::GetFontSize() * 14);
	ImGui::BeginChild("##list", {ImGui::GetFontSize() * 14, ImGui::GetFontSize() * 18});
	for (auto& it : items()) {
		if (it.kind == Kind::Custom && !it.action) continue;
		std::string n = it.name, f = filter;
		std::ranges::transform(n, n.begin(), ::tolower);
		std::ranges::transform(f, f.begin(), ::tolower);
		if (n.find(f) == std::string::npos) continue;
		ImGui::PushID(it.id.c_str());
		body(it);
		ImGui::PopID();
	}
	ImGui::EndChild();
	ImGui::EndPopup();
}

#define W "Keybinds"
static Reg k_choose{{.kind = Kind::Custom, .id = "kb.choose", .name = "Choose Keybind", .window = W, .draw = [] {
	ui::keyRow("kb", s_pendingKey ? "" : "Choose Keybind: ", s_pendingKey);
}}};
static Reg k_set{{.kind = Kind::Custom, .id = "kb.set", .name = "Choose Hack to Set", .window = W, .draw = [] {
	if (ui::row("Choose Hack to Set", ui::Dot) == ui::Left) {
		if (s_pendingKey) ImGui::OpenPopup("##set");
		else notify("Choose a keybind first", true);
	}
	listPopup("##set", [](Item& it) {
		if (ImGui::Selectable(it.name.c_str())) {
			binds()[it.id] = s_pendingKey;
			saveBinds();
			notify(fmt::format("{} bound to {}", it.name, ui::keyName(s_pendingKey)));
			s_pendingKey = 0;
			ImGui::CloseCurrentPopup();
		}
	});
}}};
static Reg k_view{{.kind = Kind::Custom, .id = "kb.view", .name = "View Keybinds", .window = W, .draw = [] {
	if (ui::row("View Keybinds", ui::Dot) == ui::Left) ImGui::OpenPopup("##view");
	if (ImGui::BeginPopup("##view")) {
		if (binds().empty()) ImGui::TextDisabled("No keybinds");
		for (auto& [id, k] : binds())
			if (auto it = findItem(id)) ImGui::Text("%s: %s", it->name.c_str(), ui::keyName(k).c_str());
		ImGui::EndPopup();
	}
}}};
static Reg k_remove{{.kind = Kind::Custom, .id = "kb.remove", .name = "Remove Keybinds", .window = W, .draw = [] {
	if (ui::row("Remove Keybinds", ui::Dot) == ui::Left) ImGui::OpenPopup("##remove");
	if (ImGui::BeginPopup("##remove")) {
		if (binds().empty()) ImGui::TextDisabled("No keybinds");
		std::string erase;
		for (auto& [id, k] : binds())
			if (auto it = findItem(id); it && ImGui::Selectable(fmt::format("{} ({})", it->name, ui::keyName(k)).c_str()))
				erase = id;
		if (!erase.empty()) {
			binds().erase(erase);
			saveBinds();
		}
		ImGui::EndPopup();
	}
}}};
static Reg k_editor{{.id = "keybinds.disable-editor", .name = "Disable in Editor", .window = W,
	.desc = "Ignore keybinds while in the editor"}};
#undef W

} // namespace om
