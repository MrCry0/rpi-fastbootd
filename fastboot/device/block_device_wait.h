/*
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 */

#pragma once

#include <chrono>
#include <string>

namespace rpi::block_device {

// Opens path read-only, waiting up to timeout for it to appear: until then
// open() fails with ENOENT (no node), ENXIO or ENODEV (a node whose
// partition is gone). Any other error is returned at once.
//
// Returns the descriptor, which the caller closes, or -errno of the last
// attempt.
int OpenWhenPresent(const std::string& path, std::chrono::milliseconds timeout,
                    std::chrono::milliseconds interval = std::chrono::milliseconds(100));

}  // namespace rpi::block_device
