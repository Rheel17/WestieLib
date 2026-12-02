#pragma once

#include <string>
#include <vector>

#include "core/library/Library.h"
#include "core/log/Log.h"
#include "core/state/State.h"

namespace westie::core {

// No match was found for it, its match needs review, or its file is missing, and it has no file
bool can_exclude(const State& state, const Track& track);
// The tracks each changes; the others are left as they are
std::vector<std::string> exclude_tracks(State& state, const std::vector<std::string>& tracks);
std::vector<std::string> include_tracks(State& state, const std::vector<std::string>& tracks);
void exclude_tracks(Library& library, Log& log, const std::vector<std::string>& tracks);
void include_tracks(Library& library, Log& log, const std::vector<std::string>& tracks);

}
