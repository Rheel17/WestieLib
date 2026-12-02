#include "core/library/WaitForNextUpdate.h"

#include <memory>

#include "core/library/MissingFiles.h"
#include "core/log/LogLevel.h"
#include "core/log/LogSubject.h"

namespace westie::core {

void wait_for_next_update(Library& library, Log& log, const std::vector<std::string>& tracks) {
    std::vector<std::string> waiting;
    library.update([&](State& state) { waiting = wait_for_next_update(state, tracks); });
    std::shared_ptr<const State> state = library.snapshot();
    for (const std::string& track : waiting) {
        log.write(LogLevel::Info, "Downloads again on the next update", track_subject(*state, track));
    }
}

}
