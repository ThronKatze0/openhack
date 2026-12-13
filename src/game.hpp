#pragma once
// Gameplay state shared between Level, Status, Replay and Utility.
#include "core.hpp"
#include <Geode/binding/GJBaseGameLayer.hpp>
#include <deque>

namespace om {

struct Session {
	// noclip
	int noclipFrames = 0, noclipDeathFrames = 0, noclipDeaths = 0;
	bool diedThisFrame = false, wasDying = false;
	// clicks
	std::deque<double> clicks; // press timestamps in the last second
	int totalClicks = 0, maxCps = 0;
	// runs
	float runStart = 0.f, bestFrom = 0.f, bestTo = 0.f;
	double sessionStart = now();
	int frame = 0; // physics steps since the attempt started
	bool dead = false;
};
Session& session();

void recordClick(); // level.cpp
// true while the game is being driven by a bot (replay playback / auto clicker), so
// inputs are not recorded as user clicks.
inline bool& botInput() {
	static bool b = false;
	return b;
}
// Frame stepper state (level.cpp); the replay/status read it.
bool stepperPaused();

// Replay hooks (replay.cpp) called from the shared GJBaseGameLayer hooks.
void replayOnReset(GJBaseGameLayer* layer);
void replayOnStep(GJBaseGameLayer* layer);
// returns true to swallow a user input (during playback)
bool replayOnButton(GJBaseGameLayer* layer, bool down, int button, bool p1);
std::string replayStatus();

} // namespace om
