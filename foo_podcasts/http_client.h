#pragma once

#include <string>
#include <functional>
#include <cstdint>

namespace pod_http {

struct Response {
    bool ok = false;
    uint32_t status_code = 0;
    std::string body;
    std::string error;
    std::string final_url;
};

// Fetch an HTTP/HTTPS URL into memory (up to max_bytes, default 16 MB).
Response get(const std::string& url,
             const std::function<bool()>& should_abort = nullptr,
             size_t max_bytes = 16 * 1024 * 1024);

// Download an HTTP/HTTPS URL directly to a local file (UTF-8 path).
// progress_cb(bytes_downloaded, total_bytes_or_0) returns false to abort.
bool download_file(const std::string& url,
                   const std::string& dest_path_utf8,
                   const std::function<bool(uint64_t, uint64_t)>& progress_cb,
                   std::string& error_out);

std::string url_encode(const std::string& s);

} // namespace pod_http
