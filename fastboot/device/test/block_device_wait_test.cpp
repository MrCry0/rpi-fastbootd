// OpenWhenPresent: waits for a node that is missing, gives up at the
// deadline, and does not wait out errors that no wait would cure.

#include <catch2/catch_test_macros.hpp>

#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include <unistd.h>

#include "../block_device_wait.h"

using rpi::block_device::OpenWhenPresent;
using namespace std::chrono_literals;

namespace {

struct TempDir {
    std::string path;
    TempDir() {
        char tmpl[] = "/tmp/block_device_wait_test.XXXXXX";
        path = mkdtemp(tmpl);
    }
    ~TempDir() { std::system(("rm -rf '" + path + "'").c_str()); }
};

}  // namespace

TEST_CASE("A node that is there opens at once", "[block_device_wait]") {
    TempDir dir;
    const std::string node = dir.path + "/p2";
    std::ofstream(node) << "x";

    const auto start = std::chrono::steady_clock::now();
    const int fd = OpenWhenPresent(node, 2000ms, 50ms);
    const auto took = std::chrono::steady_clock::now() - start;

    REQUIRE(fd >= 0);
    close(fd);
    CHECK(took < 50ms);
}

TEST_CASE("A node that appears while waiting is opened", "[block_device_wait]") {
    TempDir dir;
    const std::string node = dir.path + "/p2";
    std::thread creator([&] {
        std::this_thread::sleep_for(300ms);
        std::ofstream(node) << "x";
    });

    const auto start = std::chrono::steady_clock::now();
    const int fd = OpenWhenPresent(node, 5000ms, 20ms);
    const auto took = std::chrono::steady_clock::now() - start;
    creator.join();

    REQUIRE(fd >= 0);
    close(fd);
    CHECK(took >= 300ms);
    CHECK(took < 2000ms);
}

TEST_CASE("A node that never appears fails with ENOENT at the deadline", "[block_device_wait]") {
    TempDir dir;
    const std::string node = dir.path + "/p2";

    const auto start = std::chrono::steady_clock::now();
    const int fd = OpenWhenPresent(node, 300ms, 20ms);
    const auto took = std::chrono::steady_clock::now() - start;

    CHECK(fd == -ENOENT);
    CHECK(took >= 300ms);
    CHECK(took < 2000ms);
}

TEST_CASE("Other errors are returned without waiting", "[block_device_wait]") {
    TempDir dir;
    const std::string file = dir.path + "/file";
    std::ofstream(file) << "x";

    const auto start = std::chrono::steady_clock::now();
    const int fd = OpenWhenPresent(file + "/p2", 5000ms, 20ms);
    const auto took = std::chrono::steady_clock::now() - start;

    CHECK(fd == -ENOTDIR);
    CHECK(took < 1000ms);
}
