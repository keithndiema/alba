#include "platform/Files.hpp"

#include <raylib.h>

#include <cstdlib>
#include <string>

#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
#include <filesystem>
#include <fstream>
#include <sstream>
#endif

namespace alba::files {

namespace {

#if defined(PLATFORM_ANDROID)
// raylib maps relative paths to the APK's assets (read) and to the app's
// internal storage (write), so plain relative names are all we need.
constexpr const char* kAssetPrefix = "";
std::string savePath() {
    return "save.txt";
}
#elif defined(__EMSCRIPTEN__)
constexpr const char* kAssetPrefix = "assets/";
std::string savePath() {
    return "/save.txt";
}
#else
constexpr const char* kAssetPrefix = "assets/";
std::string savePath() {
    namespace fs = std::filesystem;
    fs::path dir;
#if defined(_WIN32)
    if (const char* appData = std::getenv("APPDATA")) dir = fs::path(appData) / "Alba";
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg)
        dir = fs::path(xdg) / "alba";
    else if (const char* home = std::getenv("HOME"))
        dir = fs::path(home) / ".local" / "share" / "alba";
#endif
    if (dir.empty()) dir = fs::current_path();
    std::error_code ec; // never throw: a read-only home just means no saving
    fs::create_directories(dir, ec);
    return (dir / "save.txt").string();
}
#endif

} // namespace

void init() {
#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
    // Run from anywhere: look for assets next to the executable.
    ChangeDirectory(GetApplicationDirectory());
#endif
}

std::string assetPath(const std::string& relativePath) {
    return kAssetPrefix + relativePath;
}

std::optional<std::string> readAsset(const std::string& relativePath) {
    const std::string path = assetPath(relativePath);
    char* text = LoadFileText(path.c_str());
    if (!text) return std::nullopt;
    std::string out(text);
    UnloadFileText(text);
    return out;
}

std::optional<std::string> readSave() {
#if defined(PLATFORM_ANDROID) || defined(__EMSCRIPTEN__)
    const std::string path = savePath();
    if (!FileExists(path.c_str()) && path.front() == '/') return std::nullopt;
    char* text = LoadFileText(path.c_str());
    if (!text) return std::nullopt;
    std::string out(text);
    UnloadFileText(text);
    return out;
#else
    std::ifstream in(savePath());
    if (!in) return std::nullopt;
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
#endif
}

bool writeSave(const std::string& contents) {
#if defined(PLATFORM_ANDROID) || defined(__EMSCRIPTEN__)
    return SaveFileText(savePath().c_str(), const_cast<char*>(contents.c_str()));
#else
    // Write to a temporary file, then rename: a crash mid-write can never
    // leave a half-written (corrupt) save behind.
    const std::string path = savePath();
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) return false;
        out << contents;
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    return !ec;
#endif
}

std::string savePathForDisplay() {
#if defined(PLATFORM_ANDROID)
    return "app internal storage/save.txt";
#else
    return savePath();
#endif
}

} // namespace alba::files
