// "Creator" window: editor bypasses and fixes.
// Limits that GD hard-codes are lifted with byte patches (see bindPatch); RVAs are GD 2.2091 and were
// read off the disassembly of the functions named next to each patch.
#include "ui.hpp"
#include <Geode/modify/DrawGridLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/GameSettingsLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/GameLevelManager.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/SetGroupIDLayer.hpp>
#include <Geode/modify/SetupTriggerPopup.hpp>
#include <Geode/modify/CustomizeObjectLayer.hpp>
#include <Geode/modify/SongSelectNode.hpp>
#include <charconv>

using namespace geode::prelude;
using namespace om;

#define W "Creator"
static Reg c1{{.id = "accurate-save", .name = "Accurate Save", .window = W, .desc = "Object positions are more accurately saved"}};
static Reg c2{{.id = "trigger-value-bypass", .name = "Trigger Value Bypass", .window = W, .desc = "Bypasses trigger control limits"}};
static Reg c3{{.id = "copy-hack", .name = "Copy Hack", .window = W, .desc = "Lets you copy any level, without a password", .cheat = true}};
static Reg c4{{.id = "no-c-mark", .name = "No (C) Mark", .window = W, .desc = "Removes the (C) mark when uploading copied levels", .cheat = true}};
static Reg c5{{.id = "level-edit", .name = "Level Edit", .window = W, .desc = "Lets you edit any level through the pause menu", .cheat = true}};
static Reg c6{{.id = "object-bypass", .name = "Object Bypass", .window = W, .desc = "Uncaps the object limit"}};
static Reg c7{{.id = "custom-object-bypass", .name = "Custom Object Bypass", .window = W,
	.desc = "Removes the object limit for custom objects & lets you save more of them"}};
static Reg c8{{.id = "zoom-bypass", .name = "Zoom Bypass", .window = W,
	.desc = "Lets you zoom fully in & out. (NOTE: Can crash with an edited grid size)"}};
static Reg c9{{.id = "toolbox-button-bypass", .name = "Toolbox Button Bypass", .window = W,
	.desc = "Allows for more objects in the editor toolbox"}};
static Reg c10{{.id = "verify-hack", .name = "Verify Hack", .window = W, .desc = "Lets you upload unverified levels", .cheat = true}};
static Reg c11{{.id = "default-song-bypass", .name = "Default Song Bypass", .window = W,
	.desc = "Lets you use hidden default songs in the editor"}};
static Reg c12{{.id = "editor-extension", .name = "Editor Extension", .window = W,
	.desc = "Removes the editor's length limit so objects can be placed and scrolled to further right"}};
static Reg c13{{.id = "place-over", .name = "Place Over", .window = W, .desc = "Lets you place the same object over itself in the editor"}};
static Reg c14{{.id = "rotation-hack", .name = "Rotation Hack (Lags)", .window = W,
	.desc = "Allows you to rotate any object. Only works locally"}};
static Reg c15{{.id = "free-scroll", .name = "Free Scroll", .window = W, .desc = "Allows you to scroll out the editor"}};
static Reg c16{{.id = "hide-editor-ui", .name = "Hide UI", .window = W, .desc = "Hides the editor UI while building",
	.changed = [](bool v) {
		if (auto ui = EditorUI::get()) ui->showUI(!v);
	}}};
static Reg c17{{.id = "z-order-bypass", .name = "Z Order Bypass", .window = W, .desc = "Removes the -100 to 100 Z order range limit"}};
static Reg c18{{.id = "absolute-scaling", .name = "Absolute Scaling", .window = W, .desc = "Locks block position for just scaling"}};
static Reg c19{{.id = "absolute-position", .name = "Absolute Position", .window = W,
	.desc = "Locks block position for scaling, rotation, flipping & warping"}};
static Reg c20{{.id = "group-id-bypass", .name = "Group ID Bypass", .window = W,
	.desc = "Lets every group ID input take the full 1-9999 range"}};
static Reg c21{{.id = "scale-snap-bypass", .name = "Scale Snap Bypass", .window = W,
	.desc = "Removed snapping to 1.00 when moving the scale slider between 0.97 and 1.03"}};
static Reg c22{{.id = "colourid-bypass", .name = "ColourID Bypass", .window = W, .desc = "Bypasses the 999 ColourID limit"}};
static Reg c23{{.id = "playtest-zoom-bypass", .name = "Playtest Zoom Bypass", .window = W, .desc = "Allows further zoom during playtesting"}};
static Reg c24{{.id = "smooth-editor-trail", .name = "Smooth Editor Trail", .window = W,
	.desc = "Makes the playtest line in the editor smoother by updating it every frame instead of at 30fps"}};
static Reg c25{{.id = "no-editor-trail", .name = "No Editor Trail", .window = W, .desc = "Removes the editor trail entirely"}};
static Reg c26{{.id = "editor-hitbox-bug-fix", .name = "Hitbox Bug Fix", .window = W, .desc = "Fixes oriented hitboxes in the editor"}};
static Reg c27{{.id = "no-death-x", .name = "No Death X", .window = W, .desc = "Removes big annoying red X when dying whilst playtesting"}};
static Reg c28{{.id = "hide-preview-line", .name = "Hide Preview Line", .window = W, .desc = "Removes centre line in editor while in preview mode"}};
#undef W

// cmp eax, imm32 -> cmp eax, INT_MAX
static std::vector<uint8_t> cmpEax(uint32_t imm) {
	return {0x3d, uint8_t(imm), uint8_t(imm >> 8), uint8_t(imm >> 16), uint8_t(imm >> 24)};
}
static std::vector<uint8_t> const CMP_MAX = {0x3d, 0xff, 0xff, 0xff, 0x7f};

$on_mod(Loaded) {
	// EditorUI::onCreate: object count warnings at 80000 and 40000
	bindPatch("object-bypass", 0x1b24ea, cmpEax(80000), CMP_MAX);
	bindPatch("object-bypass", 0x1b2518, cmpEax(40000), CMP_MAX);
	// EditorUI::onNewCustomItem: 1000 objects per custom object, 200 saved custom objects
	bindPatch("custom-object-bypass", 0x1f5ad7, cmpEax(1000), CMP_MAX);
	bindPatch("custom-object-bypass", 0x1f5c6e, cmpEax(200), CMP_MAX);
	bindPatch("custom-object-bypass", 0x1f5e62, cmpEax(1000), CMP_MAX);
	// GJScaleControl::ccTouchMoved: je over the 0.97..1.03 snap -> jmp
	bindPatch("scale-snap-bypass", 0x1a4091, {0x74, 0x51}, {0xeb, 0x51});
}

static bool inPlaytest() {
	auto e = LevelEditorLayer::get();
	return e && e->m_playbackMode == PlaybackMode::Playing;
}

// ---- save precision ----------------------------------------------------------------------------

class $modify(GameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) {
		std::string s = GameObject::getSaveString(layer);
		if (!on("accurate-save") || !LevelEditorLayer::get()) return s;
		// "key,value,key,value,..." : rewrite x (2) and y (3) at full precision
		std::string in = s, out;
		size_t i = 0;
		bool isKey = true;
		std::string key;
		while (i <= in.size()) {
			size_t j = in.find(',', i);
			if (j == std::string::npos) j = in.size();
			std::string tok = in.substr(i, j - i);
			if (isKey) key = tok;
			else if (key == "2") tok = fmt::format("{}", m_positionX);
			else if (key == "3") tok = fmt::format("{}", m_positionY);
			out += tok;
			if (j < in.size()) out += ',';
			isKey = !isKey;
			i = j + 1;
		}
		return out;
	}
};

// ---- trigger / ID limits -------------------------------------------------------------------

class $modify(SetupTriggerPopup) {
	void textChanged(CCTextInputNode* node) {
		if (on("trigger-value-bypass")) {
			for (auto& [k, v] : m_shouldLimitValues) v = false;
			for (auto& [k, v] : m_shouldLimitArrowValues) v = false;
		}
		SetupTriggerPopup::textChanged(node);
	}
	void valueChanged(int property, float value) {
		if (on("trigger-value-bypass")) {
			for (auto& [k, v] : m_shouldLimitValues) v = false;
			for (auto& [k, v] : m_shouldLimitArrowValues) v = false;
		}
		SetupTriggerPopup::valueChanged(property, value);
	}
};

static std::optional<int> parseInt(CCTextInputNode* node) {
	if (!node) return std::nullopt;
	std::string t = node->getString();
	int v = 0;
	auto [p, ec] = std::from_chars(t.data(), t.data() + t.size(), v);
	if (ec != std::errc() || p != t.data() + t.size()) return std::nullopt;
	return v;
}

class $modify(SetGroupIDLayer) {
	void textChanged(CCTextInputNode* node) {
		SetGroupIDLayer::textChanged(node);
		if (node == m_zOrderInput && on("z-order-bypass"))
			if (auto v = parseInt(node)) {
				m_zOrderValue = std::clamp(*v, -100000, 100000);
				updateZOrder();
			}
		if (node == m_groupIDInput && on("group-id-bypass"))
			if (auto v = parseInt(node)) m_groupIDValue = std::clamp(*v, 1, 9999);
	}
};

class $modify(CustomizeObjectLayer) {
	void textChanged(CCTextInputNode* node) {
		CustomizeObjectLayer::textChanged(node);
		// 1000+ are the special channels (BG, G, Line, ...), 1101 is the highest GD defines
		if (node == m_customColorInput && on("colourid-bypass"))
			if (auto v = parseInt(node); v && *v > 999) m_customColorChannel = std::min(*v, 1101);
	}
};

// ---- copying / uploading ----------------------------------------------------------------------

class $modify(LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;
		if (on("show-level-password")) {
			int const pw = level->m_password.value();
			std::string const text = pw == 0 ? "Password: none (not copyable)" : pw == 1 ? "Password: free copy" : fmt::format("Password: {}", pw % 1000000);
			auto label = CCLabelBMFont::create(text.c_str(), "goldFont.fnt");
			label->setScale(0.45f);
			label->setPosition({CCDirector::get()->getWinSize().width / 2, 12});
			label->setID("openhack-password"_spr);
			addChild(label, 10);
		}
		return true;
	}
	void tryCloneLevel(CCObject* s) {
		if (!on("copy-hack")) return LevelInfoLayer::tryCloneLevel(s);
		int const pw = m_level->m_password.value();
		m_level->m_password = 1; // free copy
		LevelInfoLayer::tryCloneLevel(s);
		m_level->m_password = pw;
	}
};

class $modify(GameLevelManager) {
	void uploadLevel(GJGameLevel* level) {
		if (!on("no-c-mark") || !level) return GameLevelManager::uploadLevel(level);
		int const orig = level->m_originalLevel.value();
		level->m_originalLevel = 0;
		GameLevelManager::uploadLevel(level);
		level->m_originalLevel = orig;
	}
};

class $modify(EditLevelLayer) {
	void onShare(CCObject* s) {
		if (on("verify-hack")) {
			m_level->m_isVerified = 1;
			m_level->m_isVerifiedRaw = true;
		}
		EditLevelLayer::onShare(s);
	}
};

// Level Edit: GD only adds the edit button (and lets it work) for your own editor levels.
class $modify(PauseLayer) {
	template <class F>
	static void asEditorLevel(F&& fn) {
		auto pl = PlayLayer::get();
		if (!on("level-edit") || !pl || !pl->m_level) return fn();
		auto const prev = pl->m_level->m_levelType;
		pl->m_level->m_levelType = GJLevelType::Editor;
		fn();
		pl->m_level->m_levelType = prev;
	}
	void customSetup() {
		asEditorLevel([&] { PauseLayer::customSetup(); });
	}
	void onEdit(CCObject* s) {
		asEditorLevel([&] { PauseLayer::onEdit(s); });
	}
};

// ---- editor view ----------------------------------------------------------------------------

class $modify(CrEditorUI, EditorUI) {
	struct Fields {
		int scrollZoomDir = 0; // +1 when a positive wheel delta last zoomed in, -1 when it zoomed out
		int pendingDir = 0;    // direction of the zoom request in flight
	};

	bool zoomBypass() { return on(inPlaytest() ? "playtest-zoom-bypass" : "zoom-bypass"); }

	// GD clamps zoom to 0.1..10 in its callers; past the limits keep stepping by 10%.
	void updateZoom(float z) {
		int const dir = std::exchange(m_fields->pendingDir, 0);
		float const cur = m_editorLayer->m_objectLayer->getScale();
		if (dir && zoomBypass() && (dir > 0 ? z <= cur : z >= cur))
			z = std::clamp(dir > 0 ? cur * 1.1f : cur / 1.1f, 0.01f, 1000.f);
		EditorUI::updateZoom(z);
	}
	void zoomIn(CCObject* s) {
		m_fields->pendingDir = 1;
		EditorUI::zoomIn(s);
		m_fields->pendingDir = 0;
	}
	void zoomOut(CCObject* s) {
		m_fields->pendingDir = -1;
		EditorUI::zoomOut(s);
		m_fields->pendingDir = 0;
	}
	bool scrollWheel(float y, float x) {
		auto f = m_fields.self();
		float const before = m_editorLayer->m_objectLayer->getScale();
		// learn which wheel direction zooms in from a zoom that happened inside the normal range
		f->pendingDir = y == 0 ? 0 : (y > 0 ? 1 : -1) * (f->scrollZoomDir ? f->scrollZoomDir : 1);
		bool r = EditorUI::scrollWheel(y, x);
		f->pendingDir = 0;
		float const after = m_editorLayer->m_objectLayer->getScale();
		if (y != 0 && after != before && before > 0.1f && before < 10.f && after > 0.1f && after < 10.f)
			f->scrollZoomDir = (after > before) == (y > 0) ? 1 : -1;
		return r;
	}

	void constrainGameLayerPosition(float x, float y) {
		if (on("free-scroll")) return;
		auto layer = m_editorLayer->m_objectLayer;
		auto const before = layer->getPosition();
		EditorUI::constrainGameLayerPosition(x, y);
		// Editor Extension: keep the clamp at the start of the level, drop it at the end
		if (on("editor-extension") && layer->getPositionX() > before.x) layer->setPositionX(before.x);
	}
	CCPoint getLimitedPosition(CCPoint p) {
		return on("editor-extension") ? p : EditorUI::getLimitedPosition(p);
	}

	void showUI(bool show) {
		EditorUI::showUI(show && !on("hide-editor-ui"));
	}
	bool init(LevelEditorLayer* layer) {
		if (!EditorUI::init(layer)) return false;
		if (on("hide-editor-ui")) showUI(false);
		return true;
	}

	// ---- position locks / oriented boxes ----
	template <class F>
	void keepPositions(CCArray* objs, bool lock, F&& fn) {
		std::vector<std::pair<Ref<GameObject>, CCPoint>> saved;
		if (lock && objs)
			for (auto o : CCArrayExt<GameObject*>(objs)) saved.emplace_back(o, o->getPosition());
		fn();
		for (auto& [o, p] : saved) o->setPosition(p);
		if (on("editor-hitbox-bug-fix") && objs)
			for (auto o : CCArrayExt<GameObject*>(objs)) o->updateOrientedBox();
	}
	CCArray* selection() {
		if (m_selectedObjects && m_selectedObjects->count()) return m_selectedObjects;
		if (!m_selectedObject) return nullptr;
		return CCArray::create(m_selectedObject, nullptr);
	}
	void scaleObjects(CCArray* objs, float sx, float sy, CCPoint pivot, ObjectScaleType type, bool lockMove) {
		keepPositions(objs, on("absolute-scaling") || on("absolute-position"),
			[&] { EditorUI::scaleObjects(objs, sx, sy, pivot, type, lockMove); });
	}
	void rotateObjects(CCArray* objs, float rot, CCPoint center, bool lock) {
		if (on("rotation-hack") && objs)
			for (auto o : CCArrayExt<GameObject*>(objs)) o->m_canRotateFree = true;
		keepPositions(objs, on("absolute-position"), [&] { EditorUI::rotateObjects(objs, rot, center, lock); });
	}
	void transformObjects(CCArray* objs, CCPoint anchor, float sx, float sy, float rx, float ry, float wx, float wy) {
		if (on("rotation-hack") && objs)
			for (auto o : CCArrayExt<GameObject*>(objs)) o->m_canRotateFree = true;
		keepPositions(objs, on("absolute-position"), [&] { EditorUI::transformObjects(objs, anchor, sx, sy, rx, ry, wx, wy); });
	}
	void transformObjectCall(EditCommand cmd) {
		keepPositions(selection(), on("absolute-position"), [&] { EditorUI::transformObjectCall(cmd); });
	}
};

class $modify(LevelEditorLayer) {
	bool typeExistsAtPosition(int id, CCPoint pos, bool fx, bool fy, float rot) {
		return !on("place-over") && LevelEditorLayer::typeExistsAtPosition(id, pos, fx, fy, rot);
	}
	void postUpdate(float dt) {
		if (on("smooth-editor-trail")) m_trailTimer = 1.f; // trail sampling fires every frame
		LevelEditorLayer::postUpdate(dt);
		if (on("no-editor-trail")) {
			m_playerPoints.clear();
			m_player2Points.clear();
		}
		if (on("no-death-x") && m_playtestDeathSprite) m_playtestDeathSprite->setVisible(false);
	}
};

class $modify(DrawGridLayer) {
	void draw() {
		auto e = m_editorLayer;
		if (!on("hide-preview-line") || !e || !e->m_previewMode) return DrawGridLayer::draw();
		e->m_previewMode = false;
		DrawGridLayer::draw();
		e->m_previewMode = true;
	}
};

// ---- toolbox / songs ----------------------------------------------------------------------------

class $modify(GameSettingsLayer) {
	// GD: 6-12 buttons per row, 2-3 rows
	void onButtonsPerRow(CCObject* s) {
		if (!on("toolbox-button-bypass")) return GameSettingsLayer::onButtonsPerRow(s);
		m_buttonsPerRow = std::clamp(m_buttonsPerRow + (s->getTag() == 1 ? 1 : -1), 1, 48);
		m_buttonsPerRowLabel->setString(std::to_string(m_buttonsPerRow).c_str());
	}
	void onButtonRows(CCObject* s) {
		if (!on("toolbox-button-bypass")) return GameSettingsLayer::onButtonRows(s);
		m_buttonRows = std::clamp(m_buttonRows + (s->getTag() == 1 ? 1 : -1), 1, 12);
		m_buttonRowsLabel->setString(std::to_string(m_buttonRows).c_str());
	}
};

class $modify(SongSelectNode) {
	// GD stops at song 21 (Dash); the hidden ones after it still have files and titles.
	static int lastSong() {
		static int last = [] {
			int i = 21;
			while (i < 200 && !std::string(LevelTools::getAudioFileName(i + 1)).empty()) ++i;
			return i;
		}();
		return last;
	}
	void step(int d) {
		m_selectedSongID = std::clamp(m_selectedSongID + d, 0, lastSong());
		m_songChanged = true;
		updateAudioLabel();
	}
	void audioNext(CCObject* s) {
		if (on("default-song-bypass")) step(1);
		else SongSelectNode::audioNext(s);
	}
	void audioPrevious(CCObject* s) {
		if (on("default-song-bypass")) step(-1);
		else SongSelectNode::audioPrevious(s);
	}
};
