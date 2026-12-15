// "Capture" window: records gameplay to video through FFmpeg (frames piped as raw RGBA).
// The scene is rendered a second time into an offscreen texture, so the menu never shows up in
// the video and any resolution works. Showcase mode runs the game on a fixed 1/FPS step.
#include "ui.hpp"
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <mutex>
#include <thread>
#include <windows.h>

using namespace geode::prelude;
using namespace om;
namespace fs = std::filesystem;

namespace {

char const* const CODECS[] = {"libx264", "libx265", "h264_nvenc", "hevc_nvenc", "h264_amf", "h264_qsv", "libvpx-vp9"};

struct Recorder {
	HANDLE pipe = nullptr, proc = nullptr;
	Ref<CCRenderTexture> rt;
	int w = 0, h = 0;
	fs::path video;
	std::thread writer;
	std::mutex m;
	std::condition_variable cv;
	std::deque<std::vector<uint8_t>> queue;
	bool stopping = false;
	// audio merge: where the level's song was when recording started
	std::string song;
	double songStart = -1;
};
Recorder* s_rec = nullptr;

fs::path captureDir() {
	auto d = fs::path(Mod::get()->getSaveDir().native()) / "captures";
	std::error_code ec;
	fs::create_directories(d, ec);
	return d;
}

std::wstring widen(std::string const& s) {
	int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
	std::wstring w(n ? n - 1 : 0, L'\0');
	if (n) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
	return w;
}

// Runs `cmd`; with `in` set, returns a writable pipe to its stdin.
bool spawn(std::string const& cmd, HANDLE* proc, HANDLE* in) {
	SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
	HANDLE rd = nullptr, wr = nullptr;
	if (in && !CreatePipe(&rd, &wr, &sa, 1 << 22)) return false;
	if (in) SetHandleInformation(wr, HANDLE_FLAG_INHERIT, 0);
	STARTUPINFOW si{sizeof si};
	si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;
	si.hStdInput = in ? rd : GetStdHandle(STD_INPUT_HANDLE);
	si.hStdOutput = si.hStdError = nullptr;
	PROCESS_INFORMATION pi{};
	auto wcmd = widen(cmd);
	bool ok = CreateProcessW(nullptr, wcmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
	if (rd) CloseHandle(rd);
	if (!ok) {
		if (wr) CloseHandle(wr);
		return false;
	}
	CloseHandle(pi.hThread);
	*proc = pi.hProcess;
	if (in) *in = wr;
	return true;
}

std::string q(fs::path const& p) { return "\"" + p.string() + "\""; }

std::string ffmpeg() { return opt<std::string>("capture.ffmpeg", "ffmpeg"); }

void start() {
	if (s_rec) return notify("Capture already recording", true);
	int const fps = opt<int>("capture.fps", 60);
	int const bitrate = opt<int>("capture.bitrate", 20);
	if (fps <= 0) return notify("Invalid FPS value", true);
	if (bitrate <= 0) return notify("Invalid bitrate value", true);
	auto frame = CCEGLView::get()->getFrameSize();
	float const csf = CCDirector::get()->getContentScaleFactor();
	int w = opt<bool>("capture.native", true) ? int(frame.width * CCEGLView::get()->getFrameZoomFactor() * csf) : opt<int>("capture.width", 1920);
	int h = opt<bool>("capture.native", true) ? int(frame.height * CCEGLView::get()->getFrameZoomFactor() * csf) : opt<int>("capture.height", 1080);
	float const up = opt<float>("capture.upscale", 1.f);
	w = int(w * up), h = int(h * up);
	w &= ~1, h &= ~1; // yuv420 needs even sizes
	if (w < 16 || h < 16) return notify("Invalid dimensions", true);

	auto r = new Recorder();
	r->w = w, r->h = h;
	char stamp[32];
	auto t = std::time(nullptr);
	std::tm tm{};
	localtime_s(&tm, &t);
	std::strftime(stamp, sizeof stamp, "%Y-%m-%d_%H-%M-%S", &tm);
	r->video = captureDir() / (std::string(stamp) + ".mp4");

	int const codec = std::clamp(opt<int>("capture.codec", 0), 0, int(std::size(CODECS)) - 1);
	std::string filter = "vflip";
	if (auto& f = opt<std::string>("capture.filter", ""); !f.empty()) filter += "," + f;
	std::string cmd = fmt::format("\"{}\" -y -f rawvideo -pix_fmt rgba -s {}x{} -r {} -i - -vf \"{}\" -c:v {} -b:v {}M -pix_fmt yuv420p -threads {} {} {}",
		ffmpeg(), w, h, fps, filter, CODECS[codec], bitrate, opt<bool>("capture.mt", true) ? 0 : 1, opt<std::string>("capture.args", ""), q(r->video));
	if (!spawn(cmd, &r->proc, &r->pipe)) {
		delete r;
		return notify("FFmpeg currently required to merge audio & video. Please install it or set its path in Video Options", true);
	}
	r->rt = CCRenderTexture::create(int(w / csf), int(h / csf), kCCTexture2DPixelFormat_RGBA8888);
	r->writer = std::thread([r] {
		for (;;) {
			std::vector<uint8_t> buf;
			{
				std::unique_lock l(r->m);
				r->cv.wait(l, [r] { return r->stopping || !r->queue.empty(); });
				if (r->queue.empty()) return;
				buf = std::move(r->queue.front());
				r->queue.pop_front();
			}
			r->cv.notify_all();
			DWORD done = 0;
			for (size_t off = 0; off < buf.size(); off += done)
				if (!WriteFile(r->pipe, buf.data() + off, DWORD(buf.size() - off), &done, nullptr)) return;
		}
	});
	s_rec = r;
	on("capture.recording") = true;
	notify("Recording to " + r->video.filename().string());
}

void stop() {
	auto r = std::exchange(s_rec, nullptr);
	on("capture.recording") = false;
	if (!r) return;
	{
		std::lock_guard l(r->m);
		r->stopping = true;
	}
	r->cv.notify_all();
	bool const merge = opt<bool>("capture.merge", true) && !r->song.empty() && r->songStart >= 0;
	// Re-encode: run the video through the chosen codec again instead of copying the stream.
	// Options are read here: the store is not thread-safe.
	std::string const vcodec = opt<bool>("capture.reencode", false)
		? fmt::format("{} -b:v {}M", CODECS[std::clamp(opt<int>("capture.codec", 0), 0, int(std::size(CODECS)) - 1)], opt<int>("capture.bitrate", 20))
		: "copy";
	std::string const exe = ffmpeg();
	// finish encoding off the main thread
	std::thread([r, merge, vcodec, exe] {
		r->writer.join();
		CloseHandle(r->pipe);
		WaitForSingleObject(r->proc, INFINITE);
		CloseHandle(r->proc);
		if (merge) {
			auto out = r->video;
			out.replace_filename(r->video.stem().string() + "_audio.mp4");
			std::string cmd = fmt::format("\"{}\" -y -i {} -ss {:.3f} -i {} -map 0:v -map 1:a -c:v {} -c:a aac -shortest {}", exe,
				q(r->video), r->songStart, q(fs::path(r->song)), vcodec, q(out));
			HANDLE p = nullptr;
			if (spawn(cmd, &p, nullptr)) {
				WaitForSingleObject(p, INFINITE);
				CloseHandle(p);
			}
		}
		Loader::get()->queueInMainThread([name = r->video.filename().string()] { notify("Saved " + name); });
		delete r;
	}).detach();
}

bool showcase() { return opt<bool>("capture.showcase", false); }
bool levelRunning() {
	auto pl = PlayLayer::get();
	return pl && !pl->m_isPaused && pl->m_started;
}

std::string songPath(PlayLayer* pl) {
	auto lvl = pl->m_level;
	if (lvl->m_songID > 0) return MusicDownloadManager::sharedState()->pathForSong(lvl->m_songID);
	return CCFileUtils::get()->fullPathForFilename(LevelTools::getAudioFileName(lvl->m_audioTrack).c_str(), false);
}

} // namespace

#define W "Capture"
static Reg c1{{.kind = Kind::Custom, .id = "capture.toggle", .name = "Start Recording", .window = W,
	.action = [] { s_rec ? stop() : start(); },
	.draw = [] {
		if (ui::row(s_rec ? "Stop Recording" : "Start Recording", ui::Center | (s_rec ? ui::Active : 0)) == ui::Left) s_rec ? stop() : start();
	}}};
static Reg c2{{.id = "capture.showcase", .name = "Showcase Mode", .window = W,
	.desc = "Only records while in-level, optimised for showcasing replays"}};
static Reg c3{{.kind = Kind::Button, .id = "capture.video", .half = true, .name = "Video Options", .window = W,
	.options = [] {
		optInt("FPS", "capture.fps", 60, 1, 1000);
		optInt("Bitrate (Mbps)", "capture.bitrate", 20, 1, 500);
		optCombo("Video Codec", "capture.codec", 0, std::vector<char const*>(std::begin(CODECS), std::end(CODECS)));
		optCheck("Native Resolution", "capture.native", true);
		optFloat("Upscale", "capture.upscale", 1.f, 1.f, 4.f, "%.2fx");
		optCheck("Multithreaded encoder", "capture.mt", true);
		if (!opt<bool>("capture.native", true)) {
			optInt("Width", "capture.width", 1920, 16, 7680);
			optInt("Height", "capture.height", 1080, 16, 4320);
		}
		optText("FFmpeg", "capture.ffmpeg", "ffmpeg");
		optText("FFmpeg args...", "capture.args", "");
		optText("Filter args...", "capture.filter", "");
	},
	.action = [] { ImGui::OpenPopup("##opts"); }}};
static Reg c4{{.kind = Kind::Button, .id = "capture.audio", .half = true, .name = "Audio Options", .window = W,
	.options = [] {
		optCheck("Merge Video & Audio", "capture.merge", true);
		optCheck("Re-encode codec", "capture.reencode", false);
		ImGui::TextDisabled("Adds the level's song, synced to where the recording started");
	},
	.action = [] { ImGui::OpenPopup("##opts"); }}};
static Reg c5{{.kind = Kind::Button, .id = "capture.folder", .name = "Open Folder", .window = W, .action = [] {
	ShellExecuteW(nullptr, L"open", captureDir().wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}}};
#undef W

$on_mod(Loaded) {
	on("capture.recording") = false;
}

class $modify(CCDirector) {
	void drawScene() {
		CCDirector::drawScene();
		auto r = s_rec;
		if (!r || !m_pRunningScene) return;
		if (showcase() && !levelRunning()) return;
		if (r->songStart < 0)
			if (auto pl = PlayLayer::get()) {
				r->song = songPath(pl);
				r->songStart = pl->m_gameState.m_levelTime + pl->m_levelSettings->m_songOffset;
			}
		std::vector<uint8_t> buf(size_t(r->w) * r->h * 4);
		r->rt->beginWithClear(0, 0, 0, 1);
		m_pRunningScene->visit();
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, r->w, r->h, GL_RGBA, GL_UNSIGNED_BYTE, buf.data());
		r->rt->end();
		std::unique_lock l(r->m);
		// showcase never drops frames; live recording keeps at most a few in flight
		if (showcase()) r->cv.wait(l, [r] { return r->queue.size() < 8; });
		else if (r->queue.size() >= 8) return;
		r->queue.push_back(std::move(buf));
		l.unlock();
		r->cv.notify_all();
	}
};

// Showcase: every frame advances the game by exactly 1/FPS.
class $modify(CCScheduler) {
	void update(float dt) {
		if (s_rec && showcase() && levelRunning()) dt = 1.f / float(std::max(1, opt<int>("capture.fps", 60)));
		CCScheduler::update(dt);
	}
};

class $modify(PlayLayer) {
	void onQuit() {
		if (s_rec && showcase()) stop();
		PlayLayer::onQuit();
	}
};
