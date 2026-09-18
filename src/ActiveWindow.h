#pragma once

#include <string>

// Per-application exclusion via kdotool (KWin's active-window query over
// DBus) - same design as the Pascal fork, ported: this daemon runs as
// root (see resources/easy-switcher.service - no User=), so reaching a
// logged-in user's *session* DBus bus needs an explicit hop via runuser
// with the session env vars set by hand. See docs/AUTO-MODE.md for why.
class ActiveWindow {
public:
    // tool: binary to run (default "kdotool"). user: login username whose
    // session to query - REQUIRED for this to work at all, given the
    // daemon runs as root (empty = falls back to calling tool directly,
    // only correct if this daemon itself somehow runs as that user).
    void configure(const std::string &tool, const std::string &user,
                    int timeout_ms, int cache_ms);

    // Resolves `user`'s uid once via `id -u` (not getpwnam - keeps this
    // dependency-free rather than linking anything extra). Call once at
    // startup; logs clearly which situation was detected either way.
    bool resolve_uid();

    // True if exclude_list (comma-separated substrings) matches the
    // active window's class. Empty exclude_list -> always false, and no
    // subprocess is ever spawned. Any failure to determine the active
    // window (tool missing, timeout, wrong bus, etc) fails CLOSED - i.e.
    // returns true - since this check exists for safety, not convenience.
    bool is_excluded(const std::string &exclude_list) const;

private:
    std::string tool_ = "kdotool";
    std::string user_;
    std::string uid_;
    int timeout_ms_ = 200;
    int cache_ms_ = 400;

    mutable std::string cached_class_;
    mutable long long cached_at_ms_ = 0;

    std::string get_active_window_class() const;
    std::string get_active_window_class_cached() const;
};
