#pragma once

#include "ol/text.hpp"

/* Simplified Chinese display-only translation layer. Internal row IDs, saved settings keys
 * and HTTP API payloads stay untouched so upstream compatibility and tests are preserved. */

namespace ol {

/* Exact or ASCII-case-insensitive lookup; returns `text` unchanged if not found. */
const char *zh(const char *text);

/* Writes translated text to `out`, handling exact matches, trailing " (N)" counts,
 * "Search: " prefixes and "A > B" breadcrumb headings. */
void writeZh(TextWriter &out, const char *text);

} // namespace ol
