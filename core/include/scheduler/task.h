#pragma once

#include <functional>
#include <string>
#include <vector>

namespace scheduler {

struct Task {
    std::string id;
    std::vector<std::string> dependencies;
    std::function<bool()> work;  // Returns true on success, false on failure.
};

}  // namespace scheduler
