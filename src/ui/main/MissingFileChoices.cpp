#include "ui/main/MissingFileChoices.h"

#include <algorithm>
#include <utility>

namespace westie::ui {

void MissingFileChoices::add(const std::vector<std::string>& tracks) {
    for (const std::string& track : tracks) {
        if (!std::ranges::contains(waiting_, track)) {
            waiting_.push_back(track);
        }
    }
}

bool MissingFileChoices::any_waiting() const {
    return !waiting_.empty();
}

std::vector<std::string> MissingFileChoices::take(const core::State& state) {
    std::vector<std::string> tracks = std::exchange(waiting_, {});
    // Retry, Exclude or a removed playlist may have decided on some meanwhile
    std::erase_if(tracks, [&](const std::string& key) {
        auto track = state.tracks.find(key);
        return track == state.tracks.end() || track->second.status != core::TrackStatus::Failed || track->second.failure != core::TrackFailure::Missing;
    });
    return tracks;
}

}
