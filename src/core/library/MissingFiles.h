#pragma once

#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "core/state/State.h"

namespace westie::core {

enum class MissingOutcome { Missing, Waiting, Gone };

struct MissingFile {
    std::string track{};
    std::filesystem::path file{};
    MissingOutcome outcome = MissingOutcome::Missing;
};

std::vector<MissingFile> forget_missing_files(State& state, const std::set<std::filesystem::path>& missing);
std::vector<std::string> tracks_missing_files(const State& state);
std::vector<std::string> wait_for_next_update(State& state, const std::vector<std::string>& tracks);

}
