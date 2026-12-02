#pragma once

namespace westie::ui {

enum class StatusTab { All, Synced, Waiting, NeedsReview, Failed, Removed, Kept, Excluded, Duplicates };

struct StatusCounts {
    int all = 0;
    int synced = 0;
    int waiting = 0;
    int needs_review = 0;
    int failed = 0;
    int removed = 0;
    int kept = 0;
    int excluded = 0;
    // Not a status: a duplicate counts under its track's status too
    int duplicates = 0;
};

}
