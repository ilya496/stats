#pragma once

#include "model.h"

#include <iosfwd>

namespace statapp {

    struct RenderOptions {
        bool color = true;
        bool full = true;
    };

    void render_report(std::ostream& out, const ParseResult& result, const RenderOptions& options);

} // namespace statapp
