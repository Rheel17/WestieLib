#include "core/matching/ExcludeTracks.h"

#include "core/log/LogLevel.h"
#include "core/log/LogSubject.h"
#include "core/state/MatchReview.h"

namespace westie::core {

namespace {

void log_each(Log& log, const State& state, const std::vector<std::string>& tracks, const char* text) {
    for (const std::string& track : tracks) {
        log.write(LogLevel::Info, text, track_subject(state, track));
    }
}

}

bool can_exclude(const State& state, const Track& track) {
    if (!track.file.empty()) {
        return false;
    }
    bool unwanted = track.status == TrackStatus::Failed && (track.failure == TrackFailure::NoMatch || track.failure == TrackFailure::Missing);
    return unwanted || (track.status == TrackStatus::Pending && needs_review(state, track));
}

std::vector<std::string> exclude_tracks(State& state, const std::vector<std::string>& tracks) {
    std::vector<std::string> excluded;
    for (const std::string& key : tracks) {
        auto track = state.tracks.find(key);
        if (track != state.tracks.end() && can_exclude(state, track->second)) {
            track->second.status = TrackStatus::Excluded;
            excluded.push_back(key);
        }
    }
    return excluded;
}

// Waiting without its failure, so the next run matches it again, or it needs review again
std::vector<std::string> include_tracks(State& state, const std::vector<std::string>& tracks) {
    std::vector<std::string> included;
    for (const std::string& key : tracks) {
        auto track = state.tracks.find(key);
        if (track != state.tracks.end() && track->second.status == TrackStatus::Excluded) {
            track->second.status = TrackStatus::Pending;
            track->second.failure = TrackFailure::None;
            track->second.error.clear();
            included.push_back(key);
        }
    }
    return included;
}

void exclude_tracks(Library& library, Log& log, const std::vector<std::string>& tracks) {
    std::vector<std::string> excluded;
    library.update([&](State& state) { excluded = exclude_tracks(state, tracks); });
    log_each(log, *library.snapshot(), excluded, "Excluded from updates");
}

void include_tracks(Library& library, Log& log, const std::vector<std::string>& tracks) {
    std::vector<std::string> included;
    library.update([&](State& state) { included = include_tracks(state, tracks); });
    log_each(log, *library.snapshot(), included, "Included in updates again");
}

}
