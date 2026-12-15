// "Status" window: in-level labels in the screen corners.
#include "game.hpp"
#include "ui.hpp"
#include <Geode/modify/PlayLayer.hpp>
#include <ctime>

using namespace geode::prelude;
using namespace om;

static std::vector<char const*> const CORNERS = {"Top left", "Top right", "Bottom left", "Bottom right"};
static void cornerOpt(std::string const& id, int def = 0) { optCombo("Position", id + ".corner", def, CORNERS); }

#define W "Status"
static Reg s0{{.id = "status-formatting", .name = "Field Formatting", .window = W, .desc = "Prefix values with their names",
	.def = true, .options = [] { optCheck("Show units", "status-formatting.units", true); }}};
static Reg s1{{.kind = Kind::Custom, .id = "status-font", .name = "Font", .window = W, .desc = "Label font",
	.draw = [] {
		static std::vector<std::string> names = [] {
			std::vector<std::string> v{"Big Font", "Chat Font", "Gold Font"};
			for (int i = 1; i <= 59; ++i) v.push_back(fmt::format("Font {}", i));
			return v;
		}();
		static std::vector<char const*> ptrs = [] {
			std::vector<char const*> p;
			for (auto& n : names) p.push_back(n.c_str());
			return p;
		}();
		ImGui::SetNextItemWidth(-1);
		ImGui::Combo("##font", &opt<int>("status.font", 0), ptrs.data(), int(ptrs.size()));
	}}};
static Reg s2{{.kind = Kind::Custom, .id = "status.scale", .half = true, .name = "Scale", .window = W, .draw = [] {
	ui::dragRow("##sscale", "Scale %.2fx", opt<float>("status.scale", 1.f), 0.01f, 0.1f, 4.f, ImGui::CalcItemWidth());
}}};
static Reg s3{{.kind = Kind::Custom, .id = "status.opacity", .half = true, .name = "Opacity", .window = W, .draw = [] {
	ui::dragRow("##sopac", "Opacity %.2fx", opt<float>("status.opacity", 1.f), 0.01f, 0.f, 1.f, ImGui::CalcItemWidth());
}}};
static Reg s4{{.id = "status-hide", .half = true, .name = "Hide Status", .window = W, .desc = "Hides every status label"}};
static Reg s4b{{.kind = Kind::Button, .id = "status-disable-all", .half = true, .name = "Disable All", .window = W,
	.desc = "Turns every status label off", .action = [] {
		for (auto& it : items())
			if (it.window == W && it.kind == Kind::Toggle && it.id != "status-formatting" && it.id != "status-hide") setOn(it.id, false);
	}}};
static Reg s5{{.id = "status-message", .name = "Message", .window = W, .desc = "Custom text",
	.options = [] { optText("Message", "status-message.text", "Hello!"); cornerOpt("status-message"); }}};
static Reg s6{{.id = "status-testmode", .name = "Testmode", .window = W, .desc = "Shows when playing from a StartPos",
	.options = [] { cornerOpt("status-testmode"); }}};
static Reg s7{{.id = "status-cheat-indicator", .name = "Cheat Indicator", .window = W, .desc = "Green dot when legit, red when cheating",
	.options = [] {
		cornerOpt("status-cheat-indicator");
		optCheck("Show on endscreen", "status-cheat-indicator.endscreen", true);
		optCheck("Only show cheating", "status-cheat-indicator.only", false);
	}}};
static Reg s8{{.id = "status-fps", .name = "FPS Counter", .window = W, .options = [] { cornerOpt("status-fps"); }}};
static Reg s9{{.id = "status-cps", .name = "CPS Counter", .window = W,
	.options = [] {
		cornerOpt("status-cps");
		optCheck("Show Max CPS", "status-cps.max", false);
		optCheck("Show Total Clicks", "status-cps.total", false);
	}}};
static Reg s10{{.id = "status-best-run", .name = "Best Run", .window = W,
	.options = [] {
		cornerOpt("status-best-run");
		optCheck("Accurate Percentage", "status-best-run.acc", false);
		optCheck("Allow Practice Mode", "status-best-run.practice", false);
		optCheck("Only current spawn", "status-best-run.spawn", false);
	}}};
static Reg s11{{.id = "status-noclip-accuracy", .name = "Noclip Accuracy", .window = W, .options = [] { cornerOpt("status-noclip-accuracy"); }}};
static Reg s12{{.id = "status-noclip-deaths", .name = "Noclip Deaths", .window = W, .options = [] { cornerOpt("status-noclip-deaths"); }}};
static Reg s13{{.id = "status-attempts", .name = "Attempts", .window = W, .options = [] { cornerOpt("status-attempts"); }}};
static Reg s14{{.id = "status-jumps", .name = "Jumps", .window = W, .options = [] { cornerOpt("status-jumps"); }}};
static Reg s15{{.id = "status-percentage", .name = "Percentage", .window = W,
	.options = [] { cornerOpt("status-percentage"); optInt("Decimals", "status-percentage.dec", 2, 0, 6); }}};
static Reg s16{{.id = "status-level-time", .name = "Level Time", .window = W,
	.options = [] { cornerOpt("status-level-time"); optCheck("Formatted", "status-level-time.fmt", true); }}};
static Reg s17{{.id = "status-session-time", .name = "Session Time", .window = W, .options = [] { cornerOpt("status-session-time"); }}};
static Reg s18{{.id = "status-clock", .name = "Clock", .window = W,
	.options = [] { cornerOpt("status-clock"); optCheck("Use 12h Time", "status-clock.12h", false); }}};
static Reg s19{{.id = "status-frame", .name = "Frame Counter", .window = W, .options = [] { cornerOpt("status-frame"); }}};
static Reg s20{{.id = "status-position", .name = "Position", .window = W, .options = [] { cornerOpt("status-position"); }}};
static Reg s21{{.id = "status-velocity", .name = "Velocity", .window = W, .options = [] { cornerOpt("status-velocity"); }}};
static Reg s22{{.id = "status-dead", .name = "Dead", .window = W, .desc = "Shows whether player 1 is dead",
	.options = [] { cornerOpt("status-dead"); }}};
static Reg s24{{.id = "status-seed", .name = "Seed", .window = W, .desc = "Shows the level's random seed",
	.options = [] { cornerOpt("status-seed"); }}};
static Reg s23{{.id = "status-replay", .name = "Replay State", .window = W, .options = [] { cornerOpt("status-replay", 3); }}};
#undef W

static char const* fontFile(int i) {
	static std::string buf;
	if (i == 0) return "bigFont.fnt";
	if (i == 1) return "chatFont.fnt";
	if (i == 2) return "goldFont.fnt";
	buf = fmt::format("gjFont{:02}.fnt", i - 2);
	return buf.c_str();
}

static std::string fmtTime(double t) {
	int const s = int(t);
	return s >= 3600 ? fmt::format("{}:{:02}:{:02}", s / 3600, s / 60 % 60, s % 60) : fmt::format("{}:{:02}", s / 60, s % 60);
}

class StatusNode : public CCNode {
	std::map<std::string, Ref<CCLabelBMFont>> m_labels;
	int m_font = -1;
	double m_fpsTime = 0;
	int m_fpsFrames = 0;
	float m_fps = 0;

public:
	static StatusNode* create() {
		auto n = new StatusNode();
		n->init();
		n->autorelease();
		n->scheduleUpdate();
		return n;
	}

	CCLabelBMFont* label(std::string const& id) {
		auto& l = m_labels[id];
		if (!l) {
			l = CCLabelBMFont::create("", fontFile(std::max(0, m_font)));
			addChild(l);
		}
		return l;
	}

	void update(float dt) override {
		auto pl = PlayLayer::get();
		if (!pl) return;
		int const font = opt<int>("status.font", 0);
		if (font != m_font) {
			removeAllChildren();
			m_labels.clear();
			m_font = font;
		}
		m_fpsFrames++;
		if (double t = now(); t - m_fpsTime >= 0.5) {
			m_fps = float(m_fpsFrames / (t - m_fpsTime));
			m_fpsTime = t;
			m_fpsFrames = 0;
		}

		bool const named = on("status-formatting");
		bool const units = opt<bool>("status-formatting.units", true);
		auto& s = session();
		auto field = [&](char const* name, std::string v) { return named ? fmt::format("{}: {}", name, v) : v; };
		std::vector<std::tuple<std::string, std::string, ccColor3B>> lines;
		auto add = [&](char const* id, std::string text, ccColor3B c = {255, 255, 255}) {
			if (on(id)) lines.emplace_back(id, std::move(text), c);
		};

		while (!s.clicks.empty() && now() - s.clicks.front() > 1.0) s.clicks.pop_front();
		auto cheats = activeCheats();

		add("status-message", opt<std::string>("status-message.text", "Hello!"));
		if (pl->m_startPosObject || pl->m_isTestMode) add("status-testmode", "Testmode");
		if (!(opt<bool>("status-cheat-indicator.only", false) && cheats.empty()))
			add("status-cheat-indicator", ".", cheats.empty() ? ccColor3B{80, 255, 80} : ccColor3B{255, 60, 60});
		add("status-fps", named ? fmt::format("FPS: {:.0f}", m_fps) : fmt::format("{:.0f}{}", m_fps, units ? " FPS" : ""));
		{
			std::string cps = fmt::format("{}", s.clicks.size());
			if (opt<bool>("status-cps.max", false)) cps += fmt::format("/{}", s.maxCps);
			if (opt<bool>("status-cps.total", false)) cps += fmt::format(" ({})", s.totalClicks);
			add("status-cps", named ? "CPS: " + cps : cps + (units ? " CPS" : ""));
		}
		{
			bool const acc = opt<bool>("status-best-run.acc", false);
			std::string br = s.bestTo <= 0 ? "None"
				: s.bestFrom <= 0 ? fmt::format("{:.{}f}%", s.bestTo, acc ? 2 : 0)
								  : fmt::format("{:.{}f}%-{:.{}f}%", s.bestFrom, acc ? 2 : 0, s.bestTo, acc ? 2 : 0);
			add("status-best-run", "Best Run: " + br);
		}
		float const acc = s.noclipFrames ? 100.f * (1.f - float(s.noclipDeathFrames) / s.noclipFrames) : 100.f;
		if (on("noclip")) {
			add("status-noclip-accuracy", field("Accuracy", fmt::format("{:.2f}%", acc)), s.wasDying ? ccColor3B{255, 80, 80} : ccColor3B{255, 255, 255});
			add("status-noclip-deaths", field("Deaths", fmt::format("{}", s.noclipDeaths)));
		}
		add("status-attempts", field("Attempt", fmt::format("{}", pl->m_attempts)));
		add("status-jumps", field("Jumps", fmt::format("{}", pl->m_jumps)));
		add("status-percentage", fmt::format("{:.{}f}%", pl->getCurrentPercent(), opt<int>("status-percentage.dec", 2)));
		{
			double const t = pl->m_gameState.m_levelTime;
			add("status-level-time", field("Time", opt<bool>("status-level-time.fmt", true) ? fmtTime(t) : fmt::format("{:.2f}s", t)));
		}
		add("status-session-time", field("Session", fmtTime(now() - s.sessionStart)));
		if (on("status-clock")) {
			char buf[32];
			std::time_t t = std::time(nullptr);
			std::strftime(buf, sizeof buf, opt<bool>("status-clock.12h", false) ? "%I:%M:%S %p" : "%H:%M:%S", std::localtime(&t));
			add("status-clock", buf);
		}
		add("status-frame", field("Frame", fmt::format("{}", s.frame)));
		add("status-seed", field("Seed", fmt::format("{}", pl->m_randomSeed)));
		if (auto p = pl->m_player1) {
			add("status-position", fmt::format("X: {:.2f} Y: {:.2f}", p->getPositionX(), p->getPositionY()));
			add("status-velocity", fmt::format("VX: {:.2f} VY: {:.2f}", p->m_isPlatformer ? p->m_platformerXVelocity : p->m_playerSpeed, p->m_yVelocity));
			add("status-dead", field("Dead", p->m_isDead ? "Yes" : "No"), p->m_isDead ? ccColor3B{255, 80, 80} : ccColor3B{255, 255, 255});
		}
		if (auto r = replayStatus(); !r.empty()) add("status-replay", r);

		for (auto& [id, l] : m_labels) l->setVisible(false);
		if (on("status-hide")) return;

		auto win = CCDirector::get()->getWinSize();
		float const scale = opt<float>("status.scale", 1.f) * 0.45f;
		GLubyte const opacity = GLubyte(std::clamp(opt<float>("status.opacity", 1.f), 0.f, 1.f) * 255);
		float y[4] = {win.height - 4, win.height - 4, 4, 4};
		// Bottom corners stack upwards in reverse order so the list reads top to bottom.
		std::vector<std::tuple<std::string, std::string, ccColor3B>> bottom;
		auto place = [&](std::string const& id, std::string const& text, ccColor3B c, int corner) {
			auto l = label(id);
			l->setString(text.c_str());
			l->setScale(id == "status-cheat-indicator" ? scale * 2.5f : scale);
			l->setColor(c);
			l->setOpacity(opacity);
			l->setVisible(true);
			bool const right = corner == 1 || corner == 3, top = corner < 2;
			l->setAnchorPoint({right ? 1.f : 0.f, top ? 1.f : 0.f});
			float const h = l->getScaledContentHeight();
			l->setPosition({right ? win.width - 4 : 4, y[corner]});
			y[corner] += top ? -h : h;
		};
		for (auto& [id, text, c] : lines) {
			int const corner = opt<int>(id + ".corner", id == "status-replay" ? 3 : 0);
			if (corner >= 2) bottom.emplace_back(id, text, c);
			else place(id, text, c, corner);
		}
		for (auto it = bottom.rbegin(); it != bottom.rend(); ++it)
			place(std::get<0>(*it), std::get<1>(*it), std::get<2>(*it), opt<int>(std::get<0>(*it) + ".corner", 0));
	}
};

class $modify(PlayLayer) {
	bool init(GJGameLevel* level, bool useReplay) {
		if (!PlayLayer::init(level, useReplay)) return false;
		auto n = StatusNode::create();
		n->setID("status"_spr);
		addChild(n, 10000);
		return true;
	}
};
