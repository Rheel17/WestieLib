#include "core/library/MissingFiles.h"

#include <algorithm>

#include "core/json/Utf8Path.h"

namespace westie::core {

std::vector<MissingFile> forget_missing_files(State& state, const std::set<std::filesystem::path>& missing) {
    std::vector<MissingFile> forgotten;
    for (auto entry = state.tracks.begin(); entry != state.tracks.end();) {
        Track& track = entry->second;
        if (track.file.empty() || !missing.contains(track.file)) {
            ++entry;
            continue;
        }
        // Out of the playlists, there's nothing left to keep or remove
        if (track.status == TrackStatus::Orphaned || track.status == TrackStatus::Kept) {
            forgotten.push_back({.track = entry->first, .file = track.file, .outcome = MissingOutcome::Gone});
            for (const std::string& source : track.sources) {
                state.sources.erase(source);
            }
            entry = state.tracks.erase(entry);
            continue;
        }
        // One that waits to download already does so anyway; the user decides whether a downloaded one comes back
        bool downloaded = track.status == TrackStatus::Downloaded;
        forgotten.push_back({.track = entry->first, .file = track.file, .outcome = downloaded ? MissingOutcome::Missing : MissingOutcome::Waiting});
        if (downloaded) {
            track.status = TrackStatus::Failed;
            track.failure = TrackFailure::Missing;
            track.error = to_utf8(track.file);
        }
        track.file.clear();
        track.ytm_id.clear();
        ++entry;
    }
    return forgotten;
}

std::vector<std::string> tracks_missing_files(const State& state) {
    std::vector<std::string> tracks;
    for (const auto& [key, track] : state.tracks) {
        if (track.status == TrackStatus::Failed && track.failure == TrackFailure::Missing) {
            tracks.push_back(key);
        }
    }
    return tracks;
}

std::vector<std::string> wait_for_next_update(State& state, const std::vector<std::string>& tracks) {
    std::vector<std::string> waiting;
    for (const std::string& key : tracks) {
        auto track = state.tracks.find(key);
        if (track == state.tracks.end() || track->second.status != TrackStatus::Failed || track->second.failure != TrackFailure::Missing ||
            std::ranges::contains(waiting, key)) {
            continue;
        }
        track->second.status = TrackStatus::Pending;
        track->second.failure = TrackFailure::None;
        track->second.error.clear();
        waiting.push_back(key);
    }
    return waiting;
}

}
