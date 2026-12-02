#pragma once

#include <variant>

#include "core/library/FilesMissing.h"
#include "core/log/LogLine.h"
#include "core/matching/CandidateSearchResults.h"
#include "core/playlists/PlaylistLookedUp.h"
#include "core/sync/DownloadEvents.h"
#include "core/sync/PlaylistFetched.h"
#include "core/sync/PlaylistFetchFailed.h"
#include "core/sync/PlaylistFetching.h"
#include "core/sync/PlaylistPageFetched.h"
#include "core/sync/SyncFinished.h"
#include "core/sync/SyncQueued.h"
#include "core/sync/TrackMatching.h"
#include "core/sync/TrackStatusChanged.h"
#include "core/sync/TracksMerged.h"
#include "core/sync/TracksQueued.h"
#include "core/tools/ToolStatus.h"
#include "core/tools/ToolsChecked.h"
#include "core/tools/ToolsRunChanged.h"

namespace westie::core {

using CoreEvent = std::variant<
        ToolsRunChanged, ToolStatus, ToolsChecked, PlaylistLookedUp, SyncQueued, PlaylistFetching, PlaylistPageFetched, PlaylistFetched, PlaylistFetchFailed,
        TracksQueued, TrackMatching, DownloadsQueued, TrackDownloading, TrackProgress, DownloadsWaiting, TrackStatusChanged, TracksMerged, SyncFinished, CandidateSearchResults,
        FilesMissing, LogLine>;

}
