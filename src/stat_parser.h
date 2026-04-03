#pragma once

#include "model.h"

#include <string>

namespace statapp {

    ParseResult parse_stat_file(const std::string& path);
    void compute_work(ParseResult& result);

} // namespace statapp
