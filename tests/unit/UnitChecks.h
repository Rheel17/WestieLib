#pragma once

#include "platform/TextNormalizer.h"

namespace westie::tests {

void check_match_words(const platform::TextNormalizer& normalizer);
void check_title_parts(const platform::TextNormalizer& normalizer);
void check_names(const platform::TextNormalizer& normalizer);
void check_judgements(const platform::TextNormalizer& normalizer);
void check_log_texts();
void check_run_phases();
void check_search_timeout();
void check_library();
void check_downloads_to_queue();
void check_file_rules();
void check_unavailable();
void check_match_choices();
void check_error_texts();

}
