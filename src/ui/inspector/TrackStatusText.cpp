#include "ui/inspector/TrackStatusText.h"

#include "ResourceIds.h"

namespace westie::ui {

int status_icon(StatusTab status) {
    switch (status) {
    case StatusTab::Synced:      return IDI_SYNCED;
    case StatusTab::NeedsReview: return IDI_WARN;
    case StatusTab::Failed:      return IDI_FAILED;
    case StatusTab::Removed:     return IDI_REMOVED;
    case StatusTab::Kept:        return IDI_KEPT;
    case StatusTab::Excluded:    return IDI_EXCLUDED;
    default:                     return IDI_WAITING;
    }
}

const wchar_t* status_explanation(StatusTab status, core::TrackFailure failure) {
    if (status == StatusTab::Failed && failure == core::TrackFailure::NoMatch) {
        return L"No match found.";
    }
    if (status == StatusTab::Failed && failure == core::TrackFailure::Missing) {
        return L"Its file is gone from the library folder.";
    }
    switch (status) {
    case StatusTab::Synced:   return L"The file is in the library and tagged.";
    case StatusTab::Failed:   return L"Retried on the next update.";
    case StatusTab::Removed:  return L"No longer in any playlist. The file is still in the library.";
    case StatusTab::Kept:     return L"No longer in any playlist, but kept.";
    case StatusTab::Excluded: return L"Updates don't search for it or download it.";
    // Needs review shows its doubts instead (doubt_list)
    default: return L"Downloads on the next update.";
    }
}

const wchar_t* failure_reason(core::TrackFailure failure) {
    switch (failure) {
    case core::TrackFailure::NoMatch:  return L"No match on YouTube Music";
    case core::TrackFailure::Search:   return L"Couldn't search YouTube Music";
    case core::TrackFailure::Download: return L"Couldn't download";
    case core::TrackFailure::Missing:  return L"File missing";
    default:                           return L"";
    }
}

}
