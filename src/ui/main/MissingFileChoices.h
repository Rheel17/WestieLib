#pragma once

#include <string>
#include <vector>

#include "core/state/State.h"

namespace westie::ui {

class MissingFileChoices {
public:
    void add(const std::vector<std::string>& tracks);
    bool any_waiting() const;
    std::vector<std::string> take(const core::State& state);

private:
    std::vector<std::string> waiting_;
};

}
