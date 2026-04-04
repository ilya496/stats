#pragma once

#include <cstddef>
#include <string>
#include <vector>
#include <optional>

namespace statapp {

    struct Task {
        std::string id;
        std::vector<double> rates;
        double work = 0.0;
        bool valid = true;
    };

    struct Subcategory {
        std::string id;
        std::string title;
        std::string comment;
        std::vector<Task> tasks;
        double work = 0.0;
    };

    struct Category {
        std::string id;
        std::string title;
        std::string comment;
        std::vector<Subcategory> subcategories;
        std::optional<int> total;
        double work = 0.0;
    };

    struct ParseWarning {
        std::size_t line = 0;
        std::string message;
    };

    struct ParseResult {
        std::vector<Category> categories;
        std::vector<ParseWarning> warnings;
        bool ok = true;
        std::string error;
        std::size_t tasks = 0;
    };

} // namespace statapp
