// "Replay" window: per-physics-tick input recording and playback.
#include "game.hpp"
#include "ui.hpp"
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/utils/file.hpp>
#include <windows.h>
#include <commdlg.h>
#include <fstream>
#pragma comment(lib, "comdlg32.lib")

using namespace geode::prelude;
using namespace om;

namespace {
struct Input {
	uint32_t frame;
	uint8_t button;
	bool p1, down;
	// physics correction: the player's state when the input happened (has = recorded)
	bool has = false;
	float x = 0, y = 0;
	double yVel = 0;
};
struct Replay {
	int levelId = 0;
	int tps = 240;
	uint64_t seed = 1;
	std::vector<Input> inputs;
};

Replay s_replay;
enum class Mode { Idle, Record, Play } s_mode = Mode::Idle;
bool s_dirty = false;
size_t s_cursor = 0;     // next input to play
bool s_injecting = false; // inputs coming from playback

std::filesystem::path dir() {
	auto d = std::filesystem::path((Mod::get()->getSaveDir() / "replays").string());
	std::filesystem::create_directories(d);
	return d;
}
std::string& name() { return opt<std::string>("replay.name", ""); }

matjson::Value toJson(Replay const& r) {
	std::vector<matjson::Value> in;
	in.reserve(r.inputs.size());
	for (auto& i : r.inputs) {
		auto o = matjson::makeObject({{"f", i.frame}, {"b", i.button}, {"p1", i.p1}, {"d", i.down}});
		if (i.has) {
			o["x"] = i.x;
			o["y"] = i.y;
			o["yv"] = i.yVel;
		}
		in.push_back(o);
	}
	return matjson::makeObject({{"version", 1}, {"level", r.levelId}, {"tps", r.tps}, {"seed", r.seed}, {"inputs", in}});
}
std::optional<Replay> fromJson(matjson::Value const& v) {
	Replay r;
	r.levelId = v["level"].asInt().unwrapOr(0);
	r.tps = v["tps"].asInt().unwrapOr(240);
	r.seed = v["seed"].asUInt().unwrapOr(1);
	auto arr = v["inputs"].asArray();
	if (!arr) return std::nullopt;
	for (auto& i : arr.unwrap()) {
		Input in{uint32_t(i["f"].asUInt().unwrapOr(0)), uint8_t(i["b"].asUInt().unwrapOr(1)), i["p1"].asBool().unwrapOr(true),
			i["d"].asBool().unwrapOr(false)};
		if (i.contains("x")) {
			in.has = true;
			in.x = float(i["x"].asDouble().unwrapOr(0));
			in.y = float(i["y"].asDouble().unwrapOr(0));
			in.yVel = i["yv"].asDouble().unwrapOr(0);
		}
		r.inputs.push_back(in);
	}
	std::ranges::stable_sort(r.inputs, {}, &Input::frame);
	return r;
}

// Other bots' JSON replays: GDR ("inputs":[{frame,btn,2p,down}], "framerate") and
// Mega Hack's legacy JSON ("events":[{frame,a|down,p2}], "meta":{"fps"}). Frames are rescaled to 240/s.
std::optional<Replay> fromForeign(matjson::Value const& v) {
	Replay r;
	if (v.contains("inputs") && v["inputs"].isArray() && v.contains("framerate")) {
		double const fps = v["framerate"].asDouble().unwrapOr(240);
		r.levelId = v["level"]["id"].asInt().unwrapOr(0);
		for (auto& i : v["inputs"].asArray().unwrap())
			r.inputs.push_back({uint32_t(i["frame"].asDouble().unwrapOr(0) * 240.0 / fps), uint8_t(i["btn"].asUInt().unwrapOr(1)),
				!i["2p"].asBool().unwrapOr(false), i["down"].asBool().unwrapOr(false)});
	} else if (v.contains("events") && v["events"].isArray()) {
		double const fps = v["meta"]["fps"].asDouble().unwrapOr(240);
		for (auto& e : v["events"].asArray().unwrap()) {
			bool const down = e.contains("down") ? e["down"].asBool().unwrapOr(false) : e["a"].asInt().unwrapOr(0) != 0;
			r.inputs.push_back({uint32_t(e["frame"].asDouble().unwrapOr(0) * 240.0 / fps), 1, !e["p2"].asBool().unwrapOr(false), down});
		}
	} else {
		return std::nullopt;
	}
	std::ranges::stable_sort(r.inputs, {}, &Input::frame);
	return r;
}

std::wstring pickFile(bool saving, wchar_t const* filter) {
	wchar_t buf[MAX_PATH] = L"";
	OPENFILENAMEW ofn{};
	ofn.lStructSize = sizeof ofn;
	ofn.lpstrFilter = filter;
	ofn.lpstrFile = buf;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_NOCHANGEDIR | (saving ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
	ofn.lpstrDefExt = L"json";
	bool const ok = saving ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
	return ok ? buf : L"";
}

bool save() {
	if (name().empty()) return notify("Please enter a filename for your Replay", true), false;
	if (s_replay.inputs.empty()) return notify("Replay is empty, nothing to save", true), false;
	auto res = file::writeString((dir() / (name() + ".json")).string(), toJson(s_replay).dump(matjson::NO_INDENTATION));
	if (!res) return notify("Failed to save Replay", true), false;
	s_dirty = false;
	notify("Replay saved successfully");
	return true;
}

bool load(std::string const& n) {
	auto json = file::readJson((dir() / (n + ".json")).string());
	auto r = json ? fromJson(json.unwrap()) : std::nullopt;
	if (!r) return notify("Failed to load Replay", true), false;
	s_replay = std::move(*r);
	name() = n;
	s_dirty = false;
	s_cursor = 0;
	notify("Replay loaded successfully");
	return true;
}

std::vector<std::string> listReplays() {
	std::vector<std::string> v;
	for (auto& e : std::filesystem::directory_iterator(dir()))
		if (e.path().extension() == ".json") v.push_back(e.path().stem().string());
	std::ranges::sort(v);
	return v;
}

uint32_t tick(GJBaseGameLayer* gl) { return gl->m_gameState.m_currentProgress; }

void setMode(Mode m) {
	if (m == Mode::Record && name().empty()) notify("Please name your macro before recording...", true), m = Mode::Idle;
	if (m == Mode::Play && s_replay.inputs.empty()) notify("Nothing to play", true), m = Mode::Idle;
	s_mode = m;
	on("replay.record") = m == Mode::Record;
	on("replay.play") = m == Mode::Play;
	if (m == Mode::Record && s_replay.inputs.empty())
		if (auto pl = PlayLayer::get()) s_replay.levelId = pl->m_level->m_levelID.value();
	s_cursor = 0;
}

void confirm(char const* text, std::function<void()> fn) {
	createQuickPopup("Replay", text, "Cancel", "Yes", [fn](auto, bool yes) {
		if (yes) fn();
	});
}
} // namespace

void om::replayOnReset(GJBaseGameLayer* gl) {
	if (s_mode == Mode::Idle) return;
	if (!opt<bool>("replay.allow-rng", false)) {
		gl->m_randomSeed = s_replay.seed;
		GameToolbox::fast_srand(s_replay.seed);
	}
	uint32_t const now = tick(gl);
	if (s_mode == Mode::Record) {
		// Practice respawns rewind time: drop everything recorded after the restore point.
		std::erase_if(s_replay.inputs, [&](Input const& i) { return i.frame >= now; });
		s_replay.tps = 240;
		s_dirty = true;
		// Buttons held through the reset get released by GD; record that.
		for (bool p1 : {true, false})
			for (uint8_t b : {1, 2, 3}) s_replay.inputs.push_back({now, b, p1, false});
	} else {
		s_cursor = size_t(std::ranges::lower_bound(s_replay.inputs, now, {}, &Input::frame) - s_replay.inputs.begin());
	}
}

void om::replayOnStep(GJBaseGameLayer* gl) {
	if (s_mode != Mode::Play) return;
	uint32_t const now = tick(gl);
	s_injecting = true;
	botInput() = true;
	while (s_cursor < s_replay.inputs.size() && s_replay.inputs[s_cursor].frame <= now) {
		auto& i = s_replay.inputs[s_cursor++];
		if (i.has && opt<bool>("replay.physics", true))
			if (auto p = i.p1 ? gl->m_player1 : gl->m_player2) {
				p->setPosition({i.x, i.y});
				p->m_yVelocity = i.yVel;
			}
		gl->handleButton(i.down, i.button, i.p1);
	}
	botInput() = false;
	s_injecting = false;
}

bool om::replayOnButton(GJBaseGameLayer* gl, bool down, int button, bool p1) {
	if (s_mode == Mode::Play) return !s_injecting; // user input is ignored during playback
	if (s_mode == Mode::Record && PlayLayer::get() && !gl->m_player1->m_isDead) {
		Input in{tick(gl), uint8_t(button), p1, down};
		if (auto p = p1 ? gl->m_player1 : gl->m_player2) {
			in.has = true;
			in.x = p->getPositionX();
			in.y = p->getPositionY();
			in.yVel = p->m_yVelocity;
		}
		s_replay.inputs.push_back(in);
		s_dirty = true;
	}
	return false;
}

std::string om::replayStatus() {
	auto pl = PlayLayer::get();
	switch (s_mode) {
		case Mode::Record: return fmt::format("Recording: {} inputs", s_replay.inputs.size());
		case Mode::Play: return pl ? fmt::format("Playing: {}/{}", s_cursor, s_replay.inputs.size()) : "Playing";
		default: return "";
	}
}

// ---- Check for Breaks: play the replay from the start at high speed and report the first death ----
bool s_checking = false;

void startCheck() {
	auto pl = PlayLayer::get();
	if (!pl) return notify("You need to open a level before checking a macro", true);
	if (s_replay.inputs.empty()) return notify("You need a valid macro to check, no macro is currently selected", true);
	setMode(Mode::Play);
	s_checking = true;
	if (pl->m_isPracticeMode) pl->togglePracticeMode(false);
	pl->resetLevel();
}
void endCheck(std::string const& msg, bool err) {
	s_checking = false;
	notify(msg, err);
}

class $modify(GJBaseGameLayer) {
	void update(float dt) {
		if (!s_checking || static_cast<GJBaseGameLayer*>(PlayLayer::get()) != this) return GJBaseGameLayer::update(dt);
		for (int i = 0; i < 16 && s_checking; ++i) GJBaseGameLayer::update(dt);
	}
};

class $modify(PlayLayer) {
	void destroyPlayer(PlayerObject* p, GameObject* o) {
		bool const was = p->m_isDead;
		PlayLayer::destroyPlayer(p, o);
		if (s_checking && p->m_isDead && !was)
			endCheck(fmt::format("Break at tick {} ({:.2f}%)", tick(this), getCurrentPercent()), true);
	}
	void levelComplete() {
		if (s_checking) endCheck("No breaks found", false);
		PlayLayer::levelComplete();
		if (s_mode == Mode::Record && on("replay-autosave") && s_dirty) save();
	}
	void onQuit() {
		s_checking = false;
		PlayLayer::onQuit();
		if (s_mode == Mode::Record && on("replay-autosave") && s_dirty) save();
	}
};

$on_mod(Loaded) {
	on("replay.record") = on("replay.play") = false;
}

#define W "Replay"
static Reg r1{{.id = "replay.record", .half = true, .name = "Record", .window = W,
	.desc = "Records your inputs every physics step", .cheat = true, .changed = [](bool v) { setMode(v ? Mode::Record : Mode::Idle); }}};
static Reg r2{{.id = "replay.play", .half = true, .name = "Play", .window = W,
	.desc = "Plays back the loaded replay", .cheat = true, .changed = [](bool v) { setMode(v ? Mode::Play : Mode::Idle); }}};
static Reg r3{{.kind = Kind::Custom, .id = "replay.file", .name = "Filename", .window = W, .draw = [] {
	float const w = ImGui::GetContentRegionAvail().x, h = ui::rowHeight();
	ui::inputRow("##rname", s_dirty ? "Replay (unsaved)*" : "Replay name", name(), w - h - 4);
	ImGui::SameLine(0, 4);
	if (ImGui::Button("v", {h, h})) ImGui::OpenPopup("##rlist");
	if (ImGui::BeginPopup("##rlist")) {
		auto list = listReplays();
		if (list.empty()) ImGui::TextDisabled("No replays");
		for (auto& n : list)
			if (ImGui::Selectable(n.c_str())) {
				auto pick = n;
				if (s_dirty) confirm("Discard the unsaved Replay?", [pick] { load(pick); });
				else load(pick);
			}
		ImGui::EndPopup();
	}
}}};
static Reg r4{{.id = "replay-autosave", .half = true, .name = "Auto-save", .window = W,
	.desc = "Saves the recording when you finish or leave the level"}};
static Reg r5{{.kind = Kind::Button, .id = "replay.save", .half = true, .name = "Save", .window = W, .action = [] { save(); }}};
static Reg r6{{.kind = Kind::Button, .id = "replay.new", .half = true, .name = "New", .window = W, .action = [] {
	confirm("Are you sure you want to clear the existing Replay? Any unsaved data will be lost", [] {
		s_replay = {};
		s_dirty = false;
		name().clear();
		setMode(Mode::Idle);
	});
}}};
static Reg r7{{.kind = Kind::Button, .id = "replay.delete", .half = true, .name = "Delete", .window = W, .action = [] {
	auto path = dir() / (name() + ".json");
	if (name().empty() || !std::filesystem::exists(path)) return notify("Nothing to delete", true);
	confirm("Are you sure you want to delete the selected Replay?", [path] {
		std::error_code ec;
		std::filesystem::remove(path, ec);
		notify(ec ? "Failed to delete Replay" : "Successfully deleted Replay", bool(ec));
	});
}}};
static Reg r8{{.kind = Kind::Custom, .id = "replay.gameplay", .name = "Gameplay Options", .window = W, .draw = [] {
	if (ui::row("Gameplay Options", ui::Center | ui::HasOpts) != ui::None) ImGui::OpenPopup("##gp");
	if (ImGui::BeginPopup("##gp")) {
		optCheck("Allow Randomness", "replay.allow-rng", false);
		optCheck("Physics", "replay.physics", true);
		ImGui::TextDisabled("Physics: restore the recorded position on every input");
		ImGui::EndPopup();
	}
}}};
static Reg r11{{.kind = Kind::Button, .id = "replay.clear", .half = true, .name = "Clear", .window = W, .action = [] {
	confirm("Are you sure you want to clear the loaded Replay from memory? Any unsaved data will be lost", [] {
		s_replay = {};
		s_dirty = false;
		setMode(Mode::Idle);
	});
}}};
static Reg r12{{.kind = Kind::Button, .id = "replay.check", .half = true, .name = "Check for Breaks", .window = W,
	.desc = "Plays the replay at high speed and reports where it first dies", .action = [] { startCheck(); }}};
static Reg r13{{.kind = Kind::Custom, .id = "replay.macro", .name = "Macro Options", .window = W, .draw = [] {
	if (ui::row("Macro Options", ui::Center | ui::HasOpts) != ui::None) ImGui::OpenPopup("##mo");
	if (!ImGui::BeginPopup("##mo")) return;
	if (ImGui::Selectable("Export to JSON")) {
		auto path = pickFile(true, L"JSON\0*.json\0");
		if (!path.empty()) {
			std::ofstream out(std::filesystem::path(path), std::ios::binary);
			out << toJson(s_replay).dump();
			notify(out.good() ? "Successfully exported Replay!" : "Failed to save Replay", !out.good());
		}
	}
	auto import = [](wchar_t const* filter, bool foreign) {
		auto path = pickFile(false, filter);
		if (path.empty()) return;
		std::ifstream in(std::filesystem::path(path), std::ios::binary);
		std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
		auto json = matjson::parse(text);
		std::optional<Replay> r;
		if (json) r = foreign ? fromForeign(json.unwrap()) : fromJson(json.unwrap());
		if (!r && json && !foreign) r = fromForeign(json.unwrap());
		if (!r) return notify("Failed to load Replay", true);
		s_replay = std::move(*r);
		s_dirty = true;
		s_cursor = 0;
		notify(foreign ? "Successfully imported Replay! You will need to save it seperately." : "Successfully imported Replay! You will need to save it seperately");
	};
	if (ImGui::Selectable("Load JSON")) import(L"JSON\0*.json\0", false);
	if (ImGui::Selectable("Load legacy (.mhr / .gdr JSON)")) import(L"Replays\0*.mhr;*.json;*.gdr\0", true);
	ImGui::EndPopup();
}}};
static Reg r9{{.kind = Kind::Button, .id = "replay.go-level", .half = true, .name = "Go to Level", .window = W, .action = [] {
	if (PlayLayer::get() || LevelEditorLayer::get()) return notify("Leave the current level first", true);
	int const id = s_replay.levelId;
	if (id <= 0) return notify(fmt::format("No valid LevelID found in the current Replay ({})", name()), true);
	auto lvl = GameLevelManager::get()->getSavedLevel(id);
	if (!lvl) lvl = GameLevelManager::get()->getMainLevel(id, false);
	if (!lvl || lvl->m_levelString.empty()) return notify("Download the level first", true);
	CCDirector::get()->replaceScene(CCTransitionFade::create(0.5f, PlayLayer::scene(lvl, false)));
}}};
static Reg r10{{.kind = Kind::Button, .id = "replay.folder", .half = true, .name = "Open Folder", .window = W, .action = [] {
	ShellExecuteA(nullptr, "open", dir().string().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}}};
#undef W
