#include "renderer.h"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

namespace statapp {
    namespace {

        struct Ansi {
            static constexpr const char* reset = "\033[0m";
            static constexpr const char* bold = "\033[1m";
            static constexpr const char* dim = "\033[2m";
            static constexpr const char* red = "\033[31m";
            static constexpr const char* green = "\033[32m";
            static constexpr const char* yellow = "\033[33m";
            static constexpr const char* magenta = "\033[35m";
            static constexpr const char* cyan = "\033[36m";
        };

        std::string colorize(bool enabled, const char* code, const std::string& text) {
            if (!enabled) {
                return text;
            }
            return std::string(code) + text + Ansi::reset;
        }

        std::string pct(double value) {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(1) << (value * 100.0) << '%';
            return oss.str();
        }

        std::string bar(double value, std::size_t width = 24) {
            value = std::clamp(value, 0.0, 1.0);
            const std::size_t filled = static_cast<std::size_t>(value * static_cast<double>(width) + 0.5);
            std::string out;
            out.reserve(width + 2);
            out.push_back('[');
            for (std::size_t i = 0; i < width; ++i) {
                out.push_back(i < filled ? '#' : '-');
            }
            out.push_back(']');
            return out;
        }

        std::string join_rates(const std::vector<double>& rates) {
            std::ostringstream oss;
            oss << '[';
            for (std::size_t i = 0; i < rates.size(); ++i) {
                if (i != 0) {
                    oss << ", ";
                }
                oss << std::fixed << std::setprecision(2) << rates[i];
            }
            oss << ']';
            return oss.str();
        }

        void render_task(std::ostream& out, const Task& t, bool color, const std::string& prefix, bool last) {
            out << prefix << (last ? "└── " : "├── ");
            out << colorize(color, Ansi::yellow, t.id) << "  "
                << colorize(color, Ansi::dim, join_rates(t.rates)) << "  "
                << colorize(color, Ansi::cyan, pct(t.work)) << " "
                << colorize(color, Ansi::green, bar(t.work, 18));
            if (!t.valid) {
                out << ' ' << colorize(color, Ansi::red, "(invalid)");
            }
            out << '\n';
        }

        void render_subcategory(std::ostream& out, const Subcategory& s, bool color, const std::string& prefix, bool last) {
            out << prefix << (last ? "└── " : "├── ");
            out << colorize(color, Ansi::bold, s.title) << "  "
                << colorize(color, Ansi::cyan, pct(s.work)) << " "
                << colorize(color, Ansi::green, bar(s.work)) << '\n';

            const std::string next_prefix = prefix + (last ? "    " : "│   ");
            for (std::size_t i = 0; i < s.tasks.size(); ++i) {
                render_task(out, s.tasks[i], color, next_prefix, i + 1 == s.tasks.size());
            }
        }

        void render_category(std::ostream& out, const Category& c, bool color, bool last) {
            out << (last ? "└── " : "├── ");

            double done = 0.0;
            for (const auto& s : c.subcategories)
                for (const auto& t : s.tasks)
                    done += t.work;

            std::string suffix;
            if (c.total.has_value()) {
                std::ostringstream oss;
                oss << " ("
                    << done << " / " << c.total.value()
                    << ")";
                suffix = oss.str();
            }

            out << colorize(color, Ansi::magenta, c.title)
                << colorize(color, Ansi::dim, suffix) << "  "
                << colorize(color, Ansi::cyan, pct(c.work)) << " "
                << colorize(color, Ansi::green, bar(c.work))
                << '\n';

            const std::string prefix = last ? "    " : "│   ";
            for (std::size_t i = 0; i < c.subcategories.size(); ++i) {
                render_subcategory(out, c.subcategories[i], color, prefix, i + 1 == c.subcategories.size());
            }
        }

        double overall_work(const ParseResult& result) {
            if (result.categories.empty()) {
                return 0.0;
            }

            bool all_have_total = true;
            double weighted_sum = 0.0;
            double total_sum = 0.0;

            for (const auto& c : result.categories) {
                if (!c.total.has_value()) {
                    all_have_total = false;
                    break;
                }
            }

            if (all_have_total) {
                for (const auto& c : result.categories) {
                    double total = static_cast<double>(c.total.value());
                    weighted_sum += c.work * total;
                    total_sum += total;
                }
                return total_sum > 0.0 ? weighted_sum / total_sum : 0.0;
            }

            // fallback (original behavior)
            double sum = 0.0;
            for (const auto& c : result.categories) {
                sum += c.work;
            }
            return sum / static_cast<double>(result.categories.size());
        }

    } // namespace

    void render_report(std::ostream& out, const ParseResult& result, const RenderOptions& options) {
        std::size_t subcategories = 0;
        std::size_t tasks = 0;
        for (const auto& c : result.categories) {
            subcategories += c.subcategories.size();
            for (const auto& s : c.subcategories) {
                tasks += s.tasks.size();
            }
        }

        const double overall = overall_work(result);

        out << colorize(options.color, Ansi::bold, "STAT REPORT") << '\n';
        out << colorize(options.color, Ansi::dim, "============================================================") << '\n';
        out << "Categories : " << result.categories.size() << '\n';
        out << "Subcats    : " << subcategories << '\n';
        out << "Tasks      : " << tasks << '\n';
        out << "Overall    : " << colorize(options.color, Ansi::cyan, pct(overall)) << " "
            << colorize(options.color, Ansi::green, bar(overall)) << '\n';

        if (!result.warnings.empty()) {
            out << '\n' << colorize(options.color, Ansi::yellow, "Warnings") << '\n';
            for (const auto& w : result.warnings) {
                out << "  - line " << w.line << ": " << w.message << '\n';
            }
        }

        out << '\n';
        if (!options.full) {
            out << colorize(options.color, Ansi::bold, "Summary") << '\n';
            for (const auto& c : result.categories) {
                out << "• " << colorize(options.color, Ansi::magenta, c.title) << "  "
                    << colorize(options.color, Ansi::cyan, pct(c.work)) << " "
                    << colorize(options.color, Ansi::green, bar(c.work)) << '\n';
            }
            return;
        }

        out << colorize(options.color, Ansi::bold, "Hierarchy") << '\n';
        for (std::size_t i = 0; i < result.categories.size(); ++i) {
            render_category(out, result.categories[i], options.color, i + 1 == result.categories.size());
        }
    }

} // namespace statapp
