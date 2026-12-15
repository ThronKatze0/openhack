// "Bypass" and "Speedhack" windows.
// Unlock gates come from REA analysis of GD 2.2091 (see .omc/research/ugv-callers.txt).
#include "ui.hpp"
#include <Geode/modify/AccountLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CCTextInputNode.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/GJShopLayer.hpp>
#include <Geode/modify/LevelPage.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/SecretLayer2.hpp>
#include <Geode/modify/SliderTouchLogic.hpp>
#include <set>

using namespace geode::prelude;
using namespace om;

#define W "Bypass"
static Reg b1{{.id = "anti-kick", .name = "Anti-Kick", .window = W, .desc = "Lets you open extremely dense levels"}};
static Reg b2{{.id = "challenge-level", .name = "Challenge Bypass", .window = W, .desc = "Unlocks 'The Challenge' level"}};
static Reg b3{{.id = "keymaster", .name = "Keymaster", .window = W, .desc = "Unlocks the keymaster's vault & basement"}};
static Reg b4{{.id = "main-levels", .name = "Main Levels", .window = W, .desc = "Unlocks main demon levels"}};
static Reg b5{{.id = "music-customiser", .name = "Music Customiser", .window = W, .desc = "Allows for custom practice and menu music"}};
static Reg b6{{.id = "slider-limit", .name = "Slider Limit", .window = W, .desc = "Lets sliders be dragged beyond the visible limit"}};
static Reg b7{{.id = "text-length", .name = "Text Length", .window = W, .desc = "Allows for unlimited text length in text inputs",
	.options = [] { optCheck("Any character", "text-length.chars", false); }}};
static Reg b8{{.id = "treasure-room", .name = "Treasure Room", .window = W, .desc = "Unlocks the treasure room"}};
static Reg b9{{.id = "unlock-icons", .name = "Unlock Icons", .window = W, .desc = "Unlocks all icons"}};
static Reg b10{{.id = "unlock-shops", .name = "Unlock Shops", .window = W, .desc = "Unlocks all shops"}};
static Reg b11{{.id = "unlock-vaults", .name = "Unlock Vaults", .window = W, .desc = "Unlocks all vaults"}};
static Reg b12{{.id = "character-filter", .name = "Character Filter", .window = W, .desc = "Lets you input any character in text inputs"}};
static Reg b13{{.id = "guard-vault", .name = "Guard Vault", .window = W, .desc = "Unlocks the guard's vault"}};
static Reg b14{{.id = "keymaster-vault", .name = "Keymaster Vault", .window = W, .desc = "Unlocks the keymaster's vault"}};
static Reg b15{{.id = "keymaster-basement", .name = "Keymaster Basement", .window = W, .desc = "Unlocks the keymaster's basement"}};
static Reg b16{{.id = "basement-key-bypass", .name = "Basement Key Bypass", .window = W, .desc = "Lets you unlock the locks in the basement"}};
static Reg b17{{.id = "potbor-shop", .name = "Potbor Shop", .window = W, .desc = "Unlocks Potbor's shop in the treasure room"}};
static Reg b18{{.id = "scratch-shop", .name = "Scratch Shop", .window = W, .desc = "Unlocks Scratch's shop in the treasure room"}};
static Reg b19{{.id = "shop-items", .name = "Shop Items", .window = W, .desc = "Allows all shop items to be bought for 0 mana orbs"}};
static Reg b20{{.id = "gatekeeper-vault", .name = "Gatekeeper Vault", .window = W, .desc = "Unlocks the Gatekeeper's vault"}};
static Reg b21{{.id = "backup-stars-limit", .name = "Backup Stars Limit", .window = W, .desc = "Lets you backup data with less than 10 stars"}};
static Reg b22{{.id = "demon-gauntlet", .name = "Demon Gauntlet", .window = W, .desc = "Bypasses demon gauntlet lock"}};
#undef W

// ---- unlock gates ---------------------------------------------------------------------------

static bool vaults() { return on("unlock-vaults"); }

class $modify(GameManager) {
	bool getUGV(char const* key) {
		std::string_view k = key;
		if (on("challenge-level") && k == "1") return true;
		if (on("treasure-room") && k == "5") return true;
		bool const keymaster = vaults() || on("keymaster");
		if ((keymaster || on("keymaster-vault")) && k == "4") return true;
		if ((keymaster || on("keymaster-basement")) && (k == "6" || k == "7" || k == "8")) return true;
		if ((vaults() || on("guard-vault")) && k == "2") return true;
		if ((vaults() || on("gatekeeper-vault")) && (k == "9" || k == "38")) return true;
		if (on("basement-key-bypass") && (k == "14" || k == "15" || k == "16")) return true;
		if (on("demon-gauntlet") && k == "19") return true;
		if (on("unlock-shops") && (k == "11" || k == "20" || k == "34" || k == "35")) return true;
		if (on("scratch-shop") && k == "11") return true;
		if (on("potbor-shop") && k == "20") return true;
		return GameManager::getUGV(key);
	}
	bool isIconUnlocked(int id, IconType type) {
		return on("unlock-icons") || GameManager::isIconUnlocked(id, type);
	}
	bool isColorUnlocked(int id, UnlockType type) {
		return on("unlock-icons") || GameManager::isColorUnlocked(id, type);
	}
};

// Some gates read a stat threshold; raise the stat only while that one check runs.
static std::pair<std::string, int> s_statFloor;
struct StatFloor {
	StatFloor(char const* key, int min, bool enable) {
		if (enable) s_statFloor = {key, min};
	}
	~StatFloor() { s_statFloor = {}; }
};

// Shop Items: every item costs 0 while on; prices come back when it is turned off.
static std::unordered_map<GJStoreItem*, int>& s_prices() {
	static std::unordered_map<GJStoreItem*, int> m;
	return m;
}
static void freeItem(GJStoreItem* item) {
	if (!item) return;
	auto& m = s_prices();
	if (on("shop-items")) {
		if (!m.contains(item)) {
			item->retain(); // keep the pointer valid as a map key
			m[item] = item->m_price.value();
		}
		item->m_price = 0;
	} else if (auto it = m.find(item); it != m.end()) {
		item->m_price = it->second;
	}
}
static void applyShopPrices() {
	if (auto arr = GameStatsManager::get()->m_storeItemArray)
		for (auto item : CCArrayExt<GJStoreItem*>(arr)) freeItem(item);
}
class $modify(GJShopLayer) {
	bool init(ShopType type) {
		applyShopPrices();
		return GJShopLayer::init(type);
	}
	void onSelectItem(CCObject* s) {
		applyShopPrices();
		GJShopLayer::onSelectItem(s);
	}
};


class $modify(GameStatsManager) {
	int getStat(char const* key) {
		int v = GameStatsManager::getStat(key);
		if (!s_statFloor.first.empty() && s_statFloor.first == key) v = std::max(v, s_statFloor.second);
		return v;
	}
	bool purchaseItem(int index) {
		applyShopPrices();
		return GameStatsManager::purchaseItem(index);
	}
	bool isItemUnlocked(UnlockType type, int id) {
		if (type == UnlockType::GJItem) {
			if (id == 16 && on("music-customiser")) return true;
			if (id == 17 && on("practice-music")) return true;
			if (id == 4 && (on("keymaster") || vaults() || on("keymaster-basement"))) return true;
			if (id == 5 && on("demon-gauntlet")) return true;
		}
		if (on("unlock-icons") && type != UnlockType::GJItem) return true;
		return GameStatsManager::isItemUnlocked(type, id);
	}
};

class $modify(OptionsLayer) {
	void onSecretVault(CCObject* s) {
		StatFloor f("12", 10, vaults() || on("guard-vault"));
		OptionsLayer::onSecretVault(s);
	}
};
class $modify(CreatorLayer) {
	void onSecretVault(CCObject* s) {
		StatFloor f("13", 50, vaults() || on("keymaster") || on("keymaster-vault"));
		CreatorLayer::onSecretVault(s);
	}
};
class $modify(SecretLayer2) {
	void onSecretLevel(CCObject* s) {
		StatFloor f("13", 200, on("challenge-level"));
		SecretLayer2::onSecretLevel(s);
	}
};

// Main demon levels are locked behind secret coins.
// Backups need 10 stars (stat "6").
class $modify(AccountLayer) {
	void onBackup(CCObject* s) {
		StatFloor f("6", 10, on("backup-stars-limit"));
		AccountLayer::onBackup(s);
	}
};

class $modify(LevelTools) {
	static GJGameLevel* getLevel(int id, bool noString) {
		auto level = LevelTools::getLevel(id, noString);
		if (level && on("main-levels")) level->m_requiredCoins = 0;
		return level;
	}
};

class $modify(GJBaseGameLayer) {
	bool shouldExitHackedLevel() {
		return !on("anti-kick") && GJBaseGameLayer::shouldExitHackedLevel();
	}
};

// ---- text inputs / sliders -------------------------------------------------------------------

class $modify(CCTextInputNode) {
	bool onTextFieldInsertText(CCTextFieldTTF* field, char const* text, int len, enumKeyCodes key) {
		int const maxLen = m_maxLabelLength;
		std::string const allowed = m_allowedChars;
		if (on("text-length")) m_maxLabelLength = 0;
		if (on("character-filter") || (on("text-length") && opt<bool>("text-length.chars", false)))
			m_allowedChars = " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";
		bool r = CCTextInputNode::onTextFieldInsertText(field, text, len, key);
		m_maxLabelLength = maxLen;
		m_allowedChars = allowed;
		return r;
	}
};

class $modify(SliderTouchLogic) {
	void ccTouchMoved(CCTouch* touch, CCEvent* event) {
		SliderTouchLogic::ccTouchMoved(touch, event);
		if (!on("slider-limit") || !m_thumb) return;
		// GD clamps the thumb to the bar; put it back where the finger is.
		auto p = convertToNodeSpace(touch->getLocation());
		if (m_rotated) m_thumb->setPositionY(p.y);
		else m_thumb->setPositionX(p.x);
		m_thumb->activate();
	}
};

// ---- Speedhack ------------------------------------------------------------------------------

#define W "Speedhack"
static Reg s1{{.kind = Kind::Custom, .id = "speedhack.value", .half = true, .name = "Speed", .window = W, .draw = [] {
	ui::dragRow("##speed", "Speed %.2fx", opt<float>("speedhack.value", 1.f), 0.005f, 0.01f, 100.f, ImGui::CalcItemWidth());
}}};
static Reg s2{{.id = "speedhack", .half = true, .name = "Enabled", .window = W, .desc = "Enables the speedhack", .cheat = false}};
static Reg s3{{.id = "speedhack-audio", .name = "Speedhack Audio", .window = W, .desc = "Slows down audio relative to speedhack"}};
static Reg s4{{.id = "speedhack-classic", .name = "Classic Mode", .window = W,
	.desc = "Slows down the game's tickrate instead of using frame time multiplier"}};
#undef W

float om::speed() {
	if (!on("speedhack")) return 1.f;
	return std::max(0.01f, opt<float>("speedhack.value", 1.f));
}

class $modify(CCScheduler) {
	void update(float dt) {
		float const s = speed();
		static float lastPitch = 1.f;
		float const pitch = on("speedhack-audio") ? s : 1.f;
		if (pitch != lastPitch) {
			FMOD::ChannelGroup* master = nullptr;
			if (auto sys = FMODAudioEngine::get()->m_system; sys && sys->getMasterChannelGroup(&master) == FMOD_OK)
				master->setPitch(pitch);
			lastPitch = pitch;
		}
		CCScheduler::update(on("speedhack-classic") ? dt : dt * s);
	}
};

class $modify(GJBaseGameLayer) {
	void update(float dt) {
		GJBaseGameLayer::update(on("speedhack-classic") ? dt * speed() : dt);
	}
};
