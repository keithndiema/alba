#include "app/LevelLibrary.hpp"

#include "game/LevelParser.hpp"
#include "platform/Files.hpp"

#include <raylib.h>

namespace alba {

void LevelLibrary::load() {
    entries_.clear();
    const auto index = files::readAsset("levels/levels.txt");
    if (!index) {
        TraceLog(LOG_ERROR, "ALBA: levels/levels.txt not found");
        return;
    }
    for (const auto& file : parseLevelIndex(*index)) {
        LevelEntry e;
        e.file = file;
        if (const auto text = files::readAsset("levels/" + file)) {
            auto result = parseLevel(*text);
            if (auto* err = std::get_if<LevelError>(&result))
                e.error = file + ": " + err->toString();
            else
                e.level = std::get<Level>(std::move(result));
        } else {
            e.error = file + ": file not found";
        }
        if (!e.error.empty()) TraceLog(LOG_ERROR, "ALBA: %s", e.error.c_str());
        entries_.push_back(std::move(e));
    }
    TraceLog(LOG_INFO, "ALBA: loaded %d levels", count());
}

} // namespace alba
