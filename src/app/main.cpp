// =============================================================================
//  Alba — a C++ puzzle-platformer about keeping your omwoyo (spirit) up.
//  Entry point. On Android, raylib's NativeActivity glue calls this main().
// =============================================================================
#include "app/App.hpp"
#include "app/Options.hpp"

#include <cstdio>

int main(int argc, char** argv) {
    alba::Options options = alba::Options::parse(argc, argv);
    if (!options.error.empty()) {
        if (options.error != "help") std::fprintf(stderr, "alba: %s\n\n", options.error.c_str());
        std::fprintf(stderr,
                     "usage: alba [--mobile-preview] [--level N] [--autoplay] [--screen NAME]\n"
                     "            [--screenshot out.png] [--frames K] [--size WxH] [--fps]\n"
                     "screens: splash title levels play pause settings complete credits about\n");
        return options.error == "help" ? 0 : 1;
    }
    alba::App app(std::move(options));
    return app.run();
}
