// "Profiles" window: named snapshots of every setting, switchable at runtime.
#include "ui.hpp"
#include <filesystem>
#include <fstream>

using namespace geode::prelude;
using namespace om;

namespace fs = std::filesystem;

static fs::path profileDir() {
	auto d = fs::path(Mod::get()->getSaveDir().native()) / "profiles";
	std::error_code ec;
	fs::create_directories(d, ec);
	return d;
}
static fs::path activeFile() { return profileDir() / ".active"; }

static std::string readText(fs::path const& p) {
	std::ifstream in(p, std::ios::binary);
	return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
static void writeText(fs::path const& p, std::string const& s) {
	std::ofstream(p, std::ios::binary) << s;
}

static std::string& active() {
	static std::string a = [] {
		auto s = readText(activeFile());
		return s.empty() ? std::string("Default") : s;
	}();
	return a;
}

static std::vector<std::string> list() {
	std::vector<std::string> v;
	std::error_code ec;
	for (auto& e : fs::directory_iterator(profileDir(), ec))
		if (e.path().extension() == ".json") v.push_back(e.path().stem().string());
	if (std::ranges::find(v, active()) == v.end()) v.push_back(active());
	std::ranges::sort(v);
	return v;
}

static void saveCurrent() {
	flushAll();
	writeText(profileDir() / (active() + ".json"), Mod::get()->getSaveContainer().dump());
}

static void switchTo(std::string const& name) {
	if (name == active()) return;
	saveCurrent();
	auto parsed = matjson::parse(readText(profileDir() / (name + ".json")));
	if (!parsed) return notify("Failed to load profile", true);
	// remember toggle states so features with side effects (patches, music, ...) can be re-applied
	std::vector<std::pair<Item*, bool>> before;
	for (auto& it : items())
		if (it.kind == Kind::Toggle) before.emplace_back(&it, on(it.id));
	Mod::get()->getSaveContainer() = parsed.unwrap();
	reloadAll();
	for (auto& [it, was] : before)
		if (on(it->id) != was && it->changed) it->changed(on(it->id));
	active() = name;
	writeText(activeFile(), name);
	notify("Profile: " + name);
}

static bool validName(std::string const& n) {
	return !n.empty() && n.find_first_of("\\/:*?\"<>|.") == std::string::npos;
}

#define W "Profiles"
static Reg p1{{.kind = Kind::Custom, .id = "profiles.select", .name = "Profile", .window = W, .draw = [] {
	std::string label = "Profile: " + active();
	if (ui::row(label.c_str(), ui::Dot) == ui::Left) ImGui::OpenPopup("##profiles");
	if (ImGui::BeginPopup("##profiles")) {
		for (auto& n : list())
			if (ImGui::Selectable(n.c_str(), n == active())) switchTo(n);
		ImGui::EndPopup();
	}
}}};
static Reg p2{{.kind = Kind::Custom, .id = "profiles.name", .name = "Profile Name", .window = W, .draw = [] {
	ui::inputRow("##pname", "Profile Name...", opt<std::string>("profiles.new-name", ""));
}}};
static Reg p3{{.kind = Kind::Button, .id = "profiles.create", .half = true, .name = "Create Profile", .window = W,
	.desc = "Saves the current settings as a new profile and switches to it", .action = [] {
		std::string const n = opt<std::string>("profiles.new-name", "");
		if (!validName(n)) return notify("Enter a profile name without \\ / : * ? \" < > | .", true);
		if (fs::exists(profileDir() / (n + ".json"))) return notify("That profile already exists", true);
		saveCurrent();
		active() = n;
		writeText(activeFile(), n);
		saveCurrent();
		notify("Created profile " + n);
	}}};
static Reg p4{{.kind = Kind::Button, .id = "profiles.delete", .half = true, .name = "Delete Profile", .window = W, .action = [] {
	auto v = list();
	if (v.size() <= 1) return notify("Can't delete the only profile", true);
	std::string const gone = active();
	createQuickPopup("Profiles", fmt::format("Delete profile <cy>{}</c>?", gone), "Cancel", "Delete", [gone, v](auto, bool yes) {
		if (!yes) return;
		std::string next = v.front() == gone ? v[1] : v.front();
		switchTo(next);
		std::error_code ec;
		fs::remove(profileDir() / (gone + ".json"), ec);
	});
}}};
#undef W

// Keep the active profile's file current whenever settings are flushed.
$on_mod(Loaded) {
	registerFlush([] {
		static bool busy = false;
		if (busy) return;
		busy = true;
		writeText(profileDir() / (active() + ".json"), Mod::get()->getSaveContainer().dump());
		busy = false;
	});
}
