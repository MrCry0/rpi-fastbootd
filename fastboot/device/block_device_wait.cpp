/*
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 */

#include "block_device_wait.h"

#include <cerrno>
#include <fcntl.h>
#include <thread>
#include <unistd.h>

namespace rpi::block_device {

int OpenWhenPresent(const std::string& path, std::chrono::milliseconds timeout,
                    std::chrono::milliseconds interval) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    for (;;) {
        int fd = TEMP_FAILURE_RETRY(open(path.c_str(), O_RDONLY | O_CLOEXEC));
        if (fd >= 0) {
            return fd;
        }
        const int err = errno;
        if (err != ENOENT && err != ENXIO && err != ENODEV) {
            return -err;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            return -err;
        }
        std::this_thread::sleep_for(interval);
    }
}

}  // namespace rpi::block_device
