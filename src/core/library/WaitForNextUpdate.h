#pragma once

#include <string>
#include <vector>

#include "core/library/Library.h"
#include "core/log/Log.h"

namespace westie::core {

void wait_for_next_update(Library& library, Log& log, const std::vector<std::string>& tracks);

}
