#include "stdafx.h"
#include "http_client.h"
#include <cstdio>
#include <vector>

namespace pod_http {

namespace {

std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    if (len <= 0) return {};
    std::wstring w(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], len);
    return w;
}

std::string format_win32_error(DWORD err) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "WinHTTP error %lu", (unsigned long)err);
    return buf;
}

struct WinHttpHandle {
    HINTERNET h = nullptr;
    WinHttpHandle() = default;
    explicit WinHttpHandle(HINTERNET handle) : h(handle) {}
    ~WinHttpHandle() { if (h) WinHttpCloseHandle(h); }
    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;
    operator HINTERNET() const { return h; }
};

bool open_request(const std::string& url,
                  WinHttpHandle& session,
                  WinHttpHandle& connect,
                  WinHttpHandle& request,
                  uint32_t& status_code,
                  uint64_t& content_length,
                  std::string& error_out) {
    std::wstring wurl = utf8_to_wide(url);
    if (wurl.empty()) { error_out = "Empty or invalid URL"; return false; }

    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256]{};
    wchar_t path[2048]{};
    wchar_t extra[2048]{};
    uc.lpszHostName = host;
    uc.dwHostNameLength = _countof(host);
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = _countof(path);
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = _countof(extra);

    if (!WinHttpCrackUrl(wurl.c_str(), (DWORD)wurl.size(), 0, &uc)) {
        error_out = "Invalid URL: " + format_win32_error(GetLastError());
        return false;
    }

    std::wstring full_path = path;
    full_path += extra;
    if (full_path.empty()) full_path = L"/";

    session.h = WinHttpOpen(L"foo_podcasts/1.0 (foobar2000)",
                            WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                            WINHTTP_NO_PROXY_NAME,
                            WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session.h) {
        session.h = WinHttpOpen(L"foo_podcasts/1.0 (foobar2000)",
                                WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                WINHTTP_NO_PROXY_NAME,
                                WINHTTP_NO_PROXY_BYPASS, 0);
    }
    if (!session.h) {
        error_out = format_win32_error(GetLastError());
        return false;
    }

    WinHttpSetTimeouts(session.h, 10000, 15000, 15000, 30000);

    connect.h = WinHttpConnect(session.h, host, uc.nPort, 0);
    if (!connect.h) {
        error_out = format_win32_error(GetLastError());
        return false;
    }

    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    request.h = WinHttpOpenRequest(connect.h, L"GET", full_path.c_str(),
                                   nullptr, WINHTTP_NO_REFERER,
                                   WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!request.h) {
        error_out = format_win32_error(GetLastError());
        return false;
    }

    DWORD redirect_policy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(request.h, WINHTTP_OPTION_REDIRECT_POLICY, &redirect_policy, sizeof(redirect_policy));

    DWORD decompress = WINHTTP_DECOMPRESSION_FLAG_GZIP | WINHTTP_DECOMPRESSION_FLAG_DEFLATE;
    WinHttpSetOption(request.h, WINHTTP_OPTION_DECOMPRESSION, &decompress, sizeof(decompress));

    if (!WinHttpSendRequest(request.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
        error_out = format_win32_error(GetLastError());
        return false;
    }

    if (!WinHttpReceiveResponse(request.h, nullptr)) {
        error_out = format_win32_error(GetLastError());
        return false;
    }

    DWORD sc = 0;
    DWORD sc_size = sizeof(sc);
    if (WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &sc, &sc_size, WINHTTP_NO_HEADER_INDEX)) {
        status_code = sc;
    }

    wchar_t cl_buf[64]{};
    DWORD cl_size = sizeof(cl_buf);
    if (WinHttpQueryHeaders(request.h, WINHTTP_QUERY_CONTENT_LENGTH,
                            WINHTTP_HEADER_NAME_BY_INDEX, cl_buf, &cl_size, WINHTTP_NO_HEADER_INDEX)) {
        content_length = _wcstoui64(cl_buf, nullptr, 10);
    } else {
        content_length = 0;
    }

    return true;
}

} // namespace

Response get(const std::string& url,
             const std::function<bool()>& should_abort,
             size_t max_bytes) {
    Response resp;
    WinHttpHandle session, connect, request;
    uint64_t content_length = 0;

    if (!open_request(url, session, connect, request, resp.status_code, content_length, resp.error)) {
        return resp;
    }

    if (resp.status_code < 200 || resp.status_code >= 300) {
        resp.error = "HTTP status " + std::to_string(resp.status_code);
        return resp;
    }

    std::vector<char> buf(65536);
    while (true) {
        if (should_abort && should_abort()) {
            resp.error = "Aborted";
            return resp;
        }
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(request.h, &avail)) {
            resp.error = format_win32_error(GetLastError());
            return resp;
        }
        if (avail == 0) break;
        if (avail > buf.size()) buf.resize(avail);
        DWORD read_bytes = 0;
        if (!WinHttpReadData(request.h, buf.data(), avail, &read_bytes)) {
            resp.error = format_win32_error(GetLastError());
            return resp;
        }
        if (read_bytes == 0) break;
        if (resp.body.size() + read_bytes > max_bytes) {
            resp.error = "Response too large";
            return resp;
        }
        resp.body.append(buf.data(), read_bytes);
    }

    resp.ok = true;
    resp.final_url = url;
    return resp;
}

bool download_file(const std::string& url,
                   const std::string& dest_path_utf8,
                   const std::function<bool(uint64_t, uint64_t)>& progress_cb,
                   std::string& error_out) {
    WinHttpHandle session, connect, request;
    uint32_t status_code = 0;
    uint64_t content_length = 0;

    if (!open_request(url, session, connect, request, status_code, content_length, error_out)) {
        return false;
    }
    if (status_code < 200 || status_code >= 300) {
        error_out = "HTTP status " + std::to_string(status_code);
        return false;
    }

    std::wstring wdest = utf8_to_wide(dest_path_utf8);
    std::wstring wtmp = wdest + L".part";

    HANDLE hFile = CreateFileW(wtmp.c_str(), GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        error_out = "Cannot create output file";
        return false;
    }

    bool ok = true;
    uint64_t total_read = 0;
    std::vector<char> buf(65536);

    while (true) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(request.h, &avail)) {
            error_out = format_win32_error(GetLastError());
            ok = false;
            break;
        }
        if (avail == 0) break;
        DWORD to_read = (avail > buf.size()) ? (DWORD)buf.size() : avail;
        DWORD read_bytes = 0;
        if (!WinHttpReadData(request.h, buf.data(), to_read, &read_bytes)) {
            error_out = format_win32_error(GetLastError());
            ok = false;
            break;
        }
        if (read_bytes == 0) break;

        DWORD written = 0;
        if (!WriteFile(hFile, buf.data(), read_bytes, &written, nullptr) || written != read_bytes) {
            error_out = "Disk write failed";
            ok = false;
            break;
        }
        total_read += read_bytes;
        if (progress_cb && !progress_cb(total_read, content_length)) {
            error_out = "Download cancelled";
            ok = false;
            break;
        }
    }

    CloseHandle(hFile);

    if (ok) {
        if (!MoveFileExW(wtmp.c_str(), wdest.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) {
            error_out = "Failed to finalize downloaded file";
            DeleteFileW(wtmp.c_str());
            return false;
        }
        return true;
    } else {
        DeleteFileW(wtmp.c_str());
        return false;
    }
}

std::string url_encode(const std::string& s) {
    static const char hex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(s.size() * 3);
    for (unsigned char c : s) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<char>(c));
        } else if (c == ' ') {
            out.push_back('+');
        } else {
            out.push_back('%');
            out.push_back(hex[(c >> 4) & 0xF]);
            out.push_back(hex[c & 0xF]);
        }
    }
    return out;
}

} // namespace pod_http
