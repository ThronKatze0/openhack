#include "core.hpp"
#include <Geode/modify/AppDelegate.hpp>
#include <Geode/ui/Notification.hpp>
#include <imgui.h>
#include <chrono>

using namespace geode::prelude;

namespace om {

std::vector<Item>& items() {
	static std::vector<Item> v;
	return v;
}

Item* findItem(std::string_view id) {
	for (auto& it : items())
		if (it.id == id) return &it;
	return nullptr;
}

Reg::Reg(Item it) {
	items().push_back(std::move(it));
}

static std::vector<std::function<void()>>& flushers() {
	static std::vector<std::function<void()>> v;
	return v;
}
void registerFlush(std::function<void()> fn) {
	flushers().push_back(std::move(fn));
}
void flushAll() {
	for (auto& f : flushers()) f();
}
static std::vector<std::function<void()>>& reloaders() {
	static std::vector<std::function<void()>> v;
	return v;
}
void registerReload(std::function<void()> fn) {
	reloaders().push_back(std::move(fn));
}
void reloadAll() {
	for (auto& f : reloaders()) f();
}

bool& on(std::string const& id) {
	auto& m = store<bool>();
	if (auto it = m.find(id); it != m.end()) return it->second;
	auto item = findItem(id);
	return opt<bool>(id, item ? item->def : false);
}

void setOn(std::string const& id, bool v) {
	on(id) = v;
	Mod::get()->setSavedValue(id, v);
	if (auto it = findItem(id); it && it->changed) it->changed(v);
}

// Rulesets: "Default" uses each item's default; "Custom" lets the user override per item.
bool isCheat(Item const& it) {
	if (it.kind != Kind::Toggle) return false;
	if (opt<int>("ruleset", 0) == 1) return opt<bool>("rule." + it.id, it.cheat);
	return it.cheat;
}

std::vector<std::string> activeCheats() {
	std::vector<std::string> out;
	for (auto& it : items())
		if (isCheat(it) && on(it.id)) out.push_back(it.name);
	if (speed() != 1.f) out.push_back("Speedhack");
	return out;
}

bool cheating() {
	return !activeCheats().empty();
}

bool safeMode() {
	return on("safe-mode") || (on("auto-safe-mode") && cheating());
}

double now() {
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void notify(std::string const& text, bool error) {
	Notification::create(text, error ? NotificationIcon::Error : NotificationIcon::Success)->show();
}

static ccColor3B fromInt(int c) {
	return {GLubyte(c >> 16 & 255), GLubyte(c >> 8 & 255), GLubyte(c & 255)};
}
static int toInt(ccColor3B c) {
	return c.r << 16 | c.g << 8 | c.b;
}

ccColor3B optColorValue(std::string const& key, ccColor3B def) {
	return fromInt(opt<int>(key, toInt(def)));
}

ccColor3B accent3B() {
	return optColorValue("theme.accent", {236, 64, 122});
}

bool optCheck(char const* label, std::string const& key, bool def) {
	return ImGui::Checkbox(label, &opt<bool>(key, def));
}

bool optFloat(char const* label, std::string const& key, float def, float min, float max, char const* fmt) {
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7);
	return ImGui::DragFloat(label, &opt<float>(key, def), (max - min) / 300.f, min, max, fmt, ImGuiSliderFlags_AlwaysClamp);
}

bool optInt(char const* label, std::string const& key, int def, int min, int max) {
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7);
	return ImGui::DragInt(label, &opt<int>(key, def), 0.2f, min, max, "%d", ImGuiSliderFlags_AlwaysClamp);
}

bool optCombo(char const* label, std::string const& key, int def, std::vector<char const*> const& choices) {
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9);
	int& v = opt<int>(key, def);
	return ImGui::Combo(label, &v, choices.data(), int(choices.size()));
}

bool optText(char const* label, std::string const& key, char const* def) {
	auto& s = opt<std::string>(key, def);
	char buf[512];
	std::snprintf(buf, sizeof buf, "%s", s.c_str());
	ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10);
	if (!ImGui::InputText(label, buf, sizeof buf)) return false;
	s = buf;
	return true;
}

bool optColor(char const* label, std::string const& key, ccColor3B def) {
	auto c = optColorValue(key, def);
	float f[3] = {c.r / 255.f, c.g / 255.f, c.b / 255.f};
	if (!ImGui::ColorEdit3(label, f, ImGuiColorEditFlags_NoInputs)) return false;
	opt<int>(key, toInt(def)) = toInt({GLubyte(f[0] * 255), GLubyte(f[1] * 255), GLubyte(f[2] * 255)});
	return true;
}

void bindPatch(std::string const& id, uintptr_t rva, std::vector<uint8_t> expect, std::vector<uint8_t> bytes) {
	auto* addr = reinterpret_cast<uint8_t*>(base::get() + rva);
	if (std::memcmp(addr, expect.data(), expect.size()) != 0) {
		log::error("{}: unexpected bytes at {:#x}, patch skipped", id, rva);
		return;
	}
	auto r = Mod::get()->patch(addr, bytes);
	if (!r) {
		log::error("{}: {}", id, r.unwrapErr());
		return;
	}
	Patch* p = r.unwrap();
	(void)p->toggle(on(id));
	if (auto it = findItem(id)) {
		auto prev = it->changed;
		it->changed = [p, prev](bool v) {
			(void)p->toggle(v);
			if (prev) prev(v);
		};
	}
}

} // namespace om

// GD saves on exit and on minimise; persist our values at the same moments.
class $modify(AppDelegate) {
	void trySaveGame(bool force) {
		om::flushAll();
		AppDelegate::trySaveGame(force);
	}
};
