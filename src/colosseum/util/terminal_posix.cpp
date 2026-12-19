#ifndef _WIN32

#include "colosseum/util/terminal.h"
#include <cerrno>
#include <csignal>
#include <iostream>
#include <iterator>
#include <string>
#include <signal.h>
#include <termios.h>
#include <unistd.h>
#include "colosseum/util/error.h"

namespace colosseum {

namespace {

constexpr int restoring_signals[] = {SIGINT, SIGTERM, SIGHUP, SIGQUIT};

termios saved_termios;
struct sigaction saved_actions[std::size(restoring_signals)];
bool handled[std::size(restoring_signals)];
volatile std::sig_atomic_t echo_hidden = 0;

// Puts the terminal back before the signal ends the process, so the user's
// shell is not left without echo.
extern "C" void restore_and_reraise(int signal) {
    if (echo_hidden) {
        tcsetattr(STDIN_FILENO, TCSANOW, &saved_termios);
        echo_hidden = 0;
        (void)!write(STDERR_FILENO, "\n", 1);
    }
    for (std::size_t i = 0; i < std::size(restoring_signals); ++i) {
        if (restoring_signals[i] == signal) sigaction(signal, &saved_actions[i], nullptr);
    }
    raise(signal);
}

class HiddenEcho {
public:
    HiddenEcho() {
        if (tcgetattr(STDIN_FILENO, &saved_termios) != 0) {
            throw Error("cannot read the terminal settings");
        }

        for (std::size_t i = 0; i < std::size(restoring_signals); ++i) {
            struct sigaction current{};
            sigaction(restoring_signals[i], nullptr, &current);
            // A signal the parent chose to ignore stays ignored.
            handled[i] = current.sa_handler != SIG_IGN;
            if (!handled[i]) continue;

            struct sigaction action{};
            action.sa_handler = restore_and_reraise;
            sigemptyset(&action.sa_mask);
            sigaction(restoring_signals[i], &action, &saved_actions[i]);
        }

        termios hidden = saved_termios;
        hidden.c_lflag &= ~static_cast<tcflag_t>(ECHO);
        hidden.c_lflag |= ECHONL;
        echo_hidden = 1;
        // TCSAFLUSH drops anything typed before the prompt appeared.
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &hidden) != 0) {
            echo_hidden = 0;
            restore_handlers();
            throw Error("cannot hide terminal input");
        }
    }

    ~HiddenEcho() {
        tcsetattr(STDIN_FILENO, TCSANOW, &saved_termios);
        echo_hidden = 0;
        restore_handlers();
    }

    HiddenEcho(const HiddenEcho&) = delete;
    HiddenEcho& operator=(const HiddenEcho&) = delete;

private:
    static void restore_handlers() {
        for (std::size_t i = 0; i < std::size(restoring_signals); ++i) {
            if (handled[i]) sigaction(restoring_signals[i], &saved_actions[i], nullptr);
        }
    }
};

// Returns false at end of input. Reads one byte at a time so the secret never
// sits in a stdio buffer that cannot be wiped.
bool read_byte(char& c) {
    while (true) {
        const ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n == 1) return true;
        if (n == 0) return false;
        if (errno != EINTR) throw Error("cannot read standard input");
    }
}

Secret read_line(std::size_t max_size) {
    Secret line(max_size);
    bool too_long = false;
    char c = 0;
    while (read_byte(c) && c != '\n') {
        if (!line.push_back(c)) too_long = true;
    }
    secure_wipe(&c, sizeof c);
    if (too_long) {
        throw InputError("the token is longer than " + std::to_string(max_size) + " characters");
    }
    return line;
}

bool stdin_is_terminal() {
    return isatty(STDIN_FILENO) == 1;
}

} // namespace

Secret read_secret_line(std::string_view prompt, std::size_t max_size) {
    if (!stdin_is_terminal()) return read_line(max_size);

    std::cerr << prompt << std::flush;
    const HiddenEcho hidden;
    return read_line(max_size);
}

} // namespace colosseum

#endif
