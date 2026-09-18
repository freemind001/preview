#include "ActiveWindow.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <iostream>
#include <signal.h>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {
    long long now_ms() {
        using namespace std::chrono;
        return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    }

    std::string to_lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
        return s;
    }

    std::string trim(const std::string &s) {
        size_t b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return "";
        size_t e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    // Runs argv[0] with the rest as arguments, capturing stdout, with a
    // hard wall-clock timeout - a hung child (e.g. a DBus call that never
    // answers) is SIGKILLed rather than left to block this process
    // indefinitely. Returns empty string on any failure, including timeout.
    std::string run_with_timeout(const std::vector<std::string> &argv, int timeout_ms) {
        if (argv.empty()) return "";

        int pipefd[2];
        if (pipe(pipefd) != 0) return "";

        pid_t pid = fork();
        if (pid < 0) {
            close(pipefd[0]);
            close(pipefd[1]);
            return "";
        }

        if (pid == 0) {
            // child
            close(pipefd[0]);
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[1]);

            std::vector<char *> c_argv;
            c_argv.reserve(argv.size() + 1);
            for (const auto &a: argv) c_argv.push_back(const_cast<char *>(a.c_str()));
            c_argv.push_back(nullptr);

            execvp(c_argv[0], c_argv.data());
            _exit(127); // exec failed
        }

        // parent
        close(pipefd[1]);

        int waited_ms = 0;
        int status = 0;
        pid_t r = 0;
        while (waited_ms < timeout_ms) {
            r = waitpid(pid, &status, WNOHANG);
            if (r == pid) break;
            usleep(5000); // 5ms
            waited_ms += 5;
        }

        std::string output;
        if (r != pid) {
            // still running - timed out, kill it
            kill(pid, SIGKILL);
            waitpid(pid, &status, 0); // reap, avoid a zombie
            close(pipefd[0]);
            return "";
        }

        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            char buf[256];
            ssize_t n;
            while ((n = read(pipefd[0], buf, sizeof(buf))) > 0) {
                output.append(buf, n);
            }
        }
        close(pipefd[0]);
        return output;
    }
}

void ActiveWindow::configure(const std::string &tool, const std::string &user,
                              int timeout_ms, int cache_ms) {
    tool_ = tool;
    user_ = user;
    timeout_ms_ = timeout_ms;
    cache_ms_ = cache_ms;
}

bool ActiveWindow::resolve_uid() {
    uid_.clear();
    if (trim(user_).empty()) return false;

    std::string out = run_with_timeout({"id", "-u", user_}, 2000);
    uid_ = trim(out);
    return !uid_.empty();
}

std::string ActiveWindow::get_active_window_class() const {
    std::vector<std::string> argv;
    if (!uid_.empty()) {
        argv = {
            "runuser", "-u", user_, "--",
            "env",
            "XDG_RUNTIME_DIR=/run/user/" + uid_,
            "DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/" + uid_ + "/bus",
            tool_, "getactivewindow", "getwindowclassname"
        };
    } else {
        argv = {tool_, "getactivewindow", "getwindowclassname"};
    }

    std::string out = run_with_timeout(argv, timeout_ms_);
    return to_lower(trim(out));
}

std::string ActiveWindow::get_active_window_class_cached() const {
    long long now = now_ms();
    if (now - cached_at_ms_ >= cache_ms_) {
        cached_class_ = get_active_window_class();
        cached_at_ms_ = now;
    }
    return cached_class_;
}

bool ActiveWindow::is_excluded(const std::string &exclude_list) const {
    std::string trimmed = trim(exclude_list);
    if (trimmed.empty()) return false;

    std::string active = get_active_window_class_cached();
    if (active.empty()) return true; // couldn't tell - fail closed

    std::stringstream ss(exclude_list);
    std::string part;
    while (std::getline(ss, part, ',')) {
        std::string p = to_lower(trim(part));
        if (!p.empty() && active.find(p) != std::string::npos) return true;
    }
    return false;
}
