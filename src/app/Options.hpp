// =============================================================================
//  app/Options.hpp — command-line flags.
//
//    ./alba                         normal game
//    ./alba --mobile-preview        always show the touch buttons (mouse = finger)
//    ./alba --level 3               jump straight into level 3
//    ./alba --level 3 --autoplay    watch the verified solution play itself
//    ./alba --screen title          start on a given screen
//    ./alba --level 5 --frames 240 --screenshot out.png
//                                   headless capture: run 240 frames, save PNG, exit
//    ./alba --size 1600x720         window size (e.g. to mimic a 20:9 phone)
//    ./alba --fps                   show the frame-rate counter
// =============================================================================
#pragma once

#include <optional>
#include <string>

namespace alba {

struct Options {
    bool mobilePreview = false;
    bool autoplay = false;
    bool showFps = false;
    std::optional<int> level; ///< 1-based
    std::optional<std::string> screen;
    std::optional<std::string> screenshot;
    int frames = 0; ///< > 0: deterministic frame count, then exit
    int width = 1280;
    int height = 720;
    bool fullscreen = false;
    std::string error; ///< non-empty if the arguments were bad

    static Options parse(int argc, char** argv);
    [[nodiscard]] bool capturing() const { return screenshot.has_value(); }
};

} // namespace alba
