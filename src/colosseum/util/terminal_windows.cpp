#ifdef _WIN32

#include "colosseum/util/terminal.h"
#include <iostream>
#include <iterator>
#include <string>
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "colosseum/util/error.h"

namespace colosseum {

namespace {

HANDLE saved_handle = nullptr;
DWORD saved_mode = 0;

// Runs on its own thread when Ctrl+C or Ctrl+Break arrives, before the default
// handler ends the process, so the console is not left without echo.
BOOL WINAPI restore_console(DWORD) {
    SetConsoleMode(saved_handle, saved_mode);
    return FALSE;
}

class HiddenEcho {
public:
    explicit HiddenEcho(HANDLE input) {
        if (!GetConsoleMode(input, &saved_mode)) throw Error("cannot read the console settings");
        saved_handle = input;
        SetConsoleCtrlHandler(restore_console, TRUE);
        if (!SetConsoleMode(input, saved_mode & ~static_cast<DWORD>(ENABLE_ECHO_INPUT))) {
            SetConsoleCtrlHandler(restore_console, FALSE);
            throw Error("cannot hide console input");
        }
    }

    ~HiddenEcho() {
        SetConsoleMode(saved_handle, saved_mode);
        SetConsoleCtrlHandler(restore_console, FALSE);
        // The Enter key was not echoed either.
        std::cerr << '\n';
    }

    HiddenEcho(const HiddenEcho&) = delete;
    HiddenEcho& operator=(const HiddenEcho&) = delete;
};

HANDLE input_handle() {
    return GetStdHandle(STD_INPUT_HANDLE);
}

// Returns false at end of input. Reads one byte at a time so the secret never
// sits in a stdio buffer that cannot be wiped.
bool read_byte(HANDLE input, char& c) {
    DWORD n = 0;
    if (!ReadFile(input, &c, 1, &n, nullptr)) {
        if (GetLastError() == ERROR_BROKEN_PIPE) return false;
        throw Error("cannot read standard input");
    }
    return n == 1;
}

Secret read_line(HANDLE input, std::size_t max_size) {
    Secret line(max_size);
    bool too_long = false;
    char c = 0;
    while (read_byte(input, c) && c != '\n') {
        if (!line.push_back(c)) too_long = true;
    }
    secure_wipe(&c, sizeof c);
    if (too_long) {
        throw InputError("the token is longer than " + std::to_string(max_size) + " characters");
    }
    return line;
}

bool stdin_is_terminal() {
    DWORD mode = 0;
    return GetConsoleMode(input_handle(), &mode) != 0;
}

} // namespace

Secret read_secret_line(std::string_view prompt, std::size_t max_size) {
    const HANDLE input = input_handle();
    if (input == nullptr || input == INVALID_HANDLE_VALUE) throw Error("there is no standard input");
    if (!stdin_is_terminal()) return read_line(input, max_size);

    std::cerr << prompt << std::flush;
    const HiddenEcho hidden(input);
    return read_line(input, max_size);
}

} // namespace colosseum

#endif
