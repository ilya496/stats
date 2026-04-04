#include "stat_parser.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <regex>

namespace statapp {
    namespace {

        std::string ltrim(std::string s) {
            auto it = std::find_if_not(s.begin(), s.end(), [](unsigned char ch) { return std::isspace(ch); });
            s.erase(s.begin(), it);
            return s;
        }

        std::string rtrim(std::string s) {
            auto it = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char ch) { return std::isspace(ch); });
            s.erase(it.base(), s.end());
            return s;
        }

        std::string trim(std::string s) {
            return rtrim(ltrim(std::move(s)));
        }

        std::string strip_comment(const std::string& line) {
            const auto pos = line.find("//");
            return pos == std::string::npos ? line : line.substr(0, pos);
        }

        std::vector<std::string> split_ws(const std::string& line) {
            std::istringstream in(line);
            std::vector<std::string> out;
            std::string token;
            while (in >> token) {
                out.push_back(token);
            }
            return out;
        }

        void warn(ParseResult& result, std::size_t line, std::string message) {
            result.warnings.push_back(ParseWarning{ line, std::move(message) });
        }

        double parse_rate_token(const std::string& token, bool& ok) {
            ok = true;
            if (token.empty()) {
                ok = false;
                return 0.0;
            }

            std::string clean = token;
            bool percent = false;
            if (!clean.empty() && clean.back() == '%') {
                percent = true;
                clean.pop_back();
            }

            try {
                std::size_t consumed = 0;
                double value = std::stod(clean, &consumed);
                if (consumed != clean.size() || !std::isfinite(value)) {
                    ok = false;
                    return 0.0;
                }

                if (percent || value > 1.0) {
                    value /= 100.0;
                }

                if (value < 0.0 || value > 1.0 || !std::isfinite(value)) {
                    ok = false;
                    return 0.0;
                }

                return value;
            }
            catch (...) {
                ok = false;
                return 0.0;
            }
        }

        double cumulative_success(const std::vector<double>& rates) {
            double failure = 1.0;
            for (double rate : rates) {
                if (rate < 0.0) {
                    rate = 0.0;
                }
                else if (rate > 1.0) {
                    rate = 1.0;
                }
                failure *= (1.0 - rate);
            }
            return 1.0 - failure;
        }

        double average_of(const std::vector<double>& values) {
            if (values.empty()) {
                return 0.0;
            }
            double sum = 0.0;
            for (double v : values) {
                sum += v;
            }
            return sum / static_cast<double>(values.size());
        }

        std::optional<int> parse_total(std::string& line) {
            std::regex re(R"(\[total=(\d+)\])");
            std::smatch match;

            if (std::regex_search(line, match, re)) {
                int val = std::stoi(match[1]);
                line = std::regex_replace(line, re, "");
                if (val > 0) return val;
            }
            return std::nullopt;
        }

    } // namespace

    ParseResult parse_stat_file(const std::string& path) {
        ParseResult result;

        const std::filesystem::path fs_path(path);
        if (!std::filesystem::exists(fs_path)) {
            result.ok = false;
            result.error = "Input file does not exist: " + path;
            return result;
        }
        if (!std::filesystem::is_regular_file(fs_path)) {
            result.ok = false;
            result.error = "Input path is not a regular file: " + path;
            return result;
        }

        std::ifstream in(path);
        if (!in) {
            result.ok = false;
            result.error = "Failed to open input file: " + path;
            return result;
        }

        Category* current_category = nullptr;
        Subcategory* current_subcategory = nullptr;

        std::string raw;
        std::size_t line_no = 0;

        while (std::getline(in, raw)) {
            ++line_no;
            std::string line = trim(strip_comment(raw));
            if (line.empty()) {
                continue;
            }

            if (line.rfind("==", 0) == 0) {
                if (!current_category) {
                    warn(result, line_no, "Subcategory without a category.");
                    continue;
                }
                std::string rest = trim(line.substr(2));
                if (rest.empty()) {
                    warn(result, line_no, "Empty subcategory heading.");
                    continue;
                }
                current_category->subcategories.push_back(Subcategory{});
                auto& sub = current_category->subcategories.back();
                sub.title = rest;
                current_subcategory = &sub;
                continue;
            }

            if (line.rfind("=", 0) == 0) {
                std::string rest = trim(line.substr(1));
                auto total = parse_total(rest);
                if (rest.empty()) {
                    warn(result, line_no, "Empty category heading.");
                    continue;
                }
                result.categories.push_back(Category{});
                auto& cat = result.categories.back();
                cat.title = trim(rest);
                cat.total = total;
                current_category = &cat;
                current_subcategory = nullptr;
                continue;
            }

            if (!current_subcategory) {
                warn(result, line_no, "Task without a subcategory.");
                continue;
            }

            auto tokens = split_ws(line);
            if (tokens.size() < 2) {
                warn(result, line_no, "Task line needs an id and at least one rate.");
                continue;
            }

            Task task;
            task.id = tokens.front();

            bool line_ok = true;
            for (std::size_t i = 1; i < tokens.size(); ++i) {
                bool rate_ok = false;
                const double rate = parse_rate_token(tokens[i], rate_ok);
                if (!rate_ok) {
                    warn(result, line_no, "Invalid rate token: " + tokens[i]);
                    line_ok = false;
                    continue;
                }
                task.rates.push_back(rate);
            }

            task.valid = line_ok && !task.rates.empty();
            current_subcategory->tasks.push_back(std::move(task));
            ++result.tasks;
        }

        compute_work(result);
        return result;
    }

    void compute_work(ParseResult& result) {
        for (auto& category : result.categories) {
            std::vector<double> sub_values;
            sub_values.reserve(category.subcategories.size());

            for (auto& sub : category.subcategories) {
                std::vector<double> task_values;
                task_values.reserve(sub.tasks.size());

                for (auto& task : sub.tasks) {
                    task.work = cumulative_success(task.rates);
                    task_values.push_back(task.work);
                }

                sub.work = average_of(task_values);
                sub_values.push_back(sub.work);
            }

            if (category.total.has_value()) {
                double sum = 0.0;

                for (auto& sub : category.subcategories) {
                    for (auto& task : sub.tasks) {
                        sum += task.work;
                    }
                }

                category.work = category.total.value() > 0
                    ? std::min(sum / category.total.value(), 1.0)
                    : 0.0;
            }
            else {
                category.work = average_of(sub_values);
            }
        }
    }

} // namespace statapp
