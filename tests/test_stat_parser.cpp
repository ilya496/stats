#include "stat_parser.h"

#include <cassert>
#include <cmath>
#include <fstream>

using namespace statapp;

static bool near(double a, double b, double eps = 1e-9) {
    return std::fabs(a - b) < eps;
}

int main() {
    const char* sample =
        "= 1 Category\n"
        "== 1.1 Subcategory // This subcategory\n"
        "1 0.00 1.00\n"
        "2 1.00\n"
        "3 0.67\n"
        "\n"
        "== 1.2 Another subcategory // This subcategory\n"
        "11 0.50 1.00\n";

    std::ofstream out("test_sample.stat");
    out << sample;
    out.close();

    auto result = parse_stat_file("test_sample.stat");
    assert(result.ok);
    assert(result.categories.size() == 1);
    assert(result.categories[0].subcategories.size() == 2);
    assert(result.tasks == 4);

    const auto& c = result.categories[0];
    assert(near(c.subcategories[0].tasks[0].work, 1.0));
    assert(near(c.subcategories[0].tasks[1].work, 1.0));
    assert(near(c.subcategories[0].tasks[2].work, 0.67));
    assert(near(c.subcategories[1].tasks[0].work, 1.0));

    assert(near(c.subcategories[0].work, (1.0 + 1.0 + 0.67) / 3.0));
    assert(near(c.subcategories[1].work, 1.0));
    assert(near(c.work, ((1.0 + 1.0 + 0.67) / 3.0 + 1.0) / 2.0));

    return 0;
}
