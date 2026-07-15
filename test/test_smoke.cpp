// Smoke test: the package builds, the umbrella header is usable, and a Boost
// header (PFR) is reachable through the boost_config target.

#include "boost_config/boost_config.hpp"

#include <boost/pfr/core.hpp>

#include <iostream>
#include <string>

static int fails = 0;
static void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) ++fails;
}

namespace {
struct Point { int x; int y; };
}

int main()
{
    check(BOOST_CONFIG_VERSION_MAJOR == 0, "version macro visible");
    check(boost::pfr::tuple_size_v<Point> == 2, "boost::pfr reachable");
    return fails ? 1 : 0;
}
