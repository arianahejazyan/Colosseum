#include "colosseum/auth/token_store.h"
#include <cerrno>
#include <cstdlib>
#include <string>
#include <system_error>
#include "colosseum/util/error.h"

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <pwd.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace colosseum::auth {

namespace fs = std::filesystem;

namespace {

// Room for a trailing newline or stray whitespace in a hand-edited file.
constexpr std::size_t max_file_size = max_token_size + 64;

bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

[[noreturn]] void fail(std::string_view action, const fs::path& path, int code) {
    throw Error("cannot " + std::string(action) + " '" + path.string() + "': " +
                std::system_category().message(code));
}

[[noreturn]] void fail_file_too_long(const fs::path& path) {
    throw InputError("the token in '" + path.string() + "' is longer than " +
                     std::to_string(max_token_size) + " characters");
}

fs::path temp_path(const fs::path& path) {
    fs::path temp = path;
    temp += ".tmp";
    return temp;
}

// ---------------------------------------------------------------- Windows
#ifdef _WIN32

fs::path config_dir() {
    // Local, not roaming, app data: the token is not copied to other machines.
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    if (!local || !*local) throw Error("cannot find the user's app data folder: LOCALAPPDATA is not set");
    return fs::path(local) / "colosseum";
}

// Files under the user's profile are private to that user by default, so the
// inherited permissions are kept.
void ensure_dir(const fs::path& dir) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) fail("create", dir, ec.value());
}

void write_file(const fs::path& path, const Secret& token) {
    const fs::path temp = temp_path(path);
    const HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) fail("create", temp, static_cast<int>(GetLastError()));

    DWORD written = 0;
    const bool ok = WriteFile(file, token.c_str(), static_cast<DWORD>(token.size()), &written, nullptr) &&
                    written == token.size() && WriteFile(file, "\n", 1, &written, nullptr) &&
                    FlushFileBuffers(file);
    const DWORD code = GetLastError();
    CloseHandle(file);
    if (!ok) {
        DeleteFileW(temp.c_str());
        fail("write", temp, static_cast<int>(code));
    }
    if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const DWORD move_code = GetLastError();
        DeleteFileW(temp.c_str());
        fail("write", path, static_cast<int>(move_code));
    }
}

std::optional<Secret> read_file(const fs::path& path) {
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD code = GetLastError();
        if (code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND) return std::nullopt;
        fail("read", path, static_cast<int>(code));
    }

    Secret content(max_file_size);
    char c = 0;
    DWORD n = 0;
    bool too_long = false;
    bool ok = true;
    while ((ok = ReadFile(file, &c, 1, &n, nullptr)) && n == 1) {
        if (!content.push_back(c)) { too_long = true; break; }
    }
    const DWORD code = GetLastError();
    secure_wipe(&c, sizeof c);
    CloseHandle(file);
    if (!ok) fail("read", path, static_cast<int>(code));
    if (too_long) fail_file_too_long(path);
    return content;
}

bool remove_file(const fs::path& path) {
    if (DeleteFileW(path.c_str())) return true;
    const DWORD code = GetLastError();
    if (code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND) return false;
    fail("delete", path, static_cast<int>(code));
}

// ---------------------------------------------------------------- POSIX
#else

fs::path home_dir() {
    if (const char* home = std::getenv("HOME"); home && *home) return home;
    if (const passwd* pw = getpwuid(getuid()); pw && pw->pw_dir && *pw->pw_dir) return pw->pw_dir;
    throw Error("cannot find the home directory: HOME is not set");
}

fs::path config_dir() {
#ifdef __APPLE__
    return home_dir() / "Library" / "Application Support" / "colosseum";
#else
    // The XDG spec says a relative XDG_CONFIG_HOME is invalid and must be ignored.
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg == '/') return fs::path(xdg) / "colosseum";
    return home_dir() / ".config" / "colosseum";
#endif
}

// The colosseum folder is private (0700) even if the umask would allow more.
void ensure_dir(const fs::path& dir) {
    std::error_code ec;
    fs::create_directories(dir.parent_path(), ec);
    if (ec) fail("create", dir.parent_path(), ec.value());
    if (mkdir(dir.c_str(), 0700) != 0 && errno != EEXIST) fail("create", dir, errno);
    if (chmod(dir.c_str(), 0700) != 0) fail("secure", dir, errno);
}

bool write_all(int fd, const char* data, std::size_t size) {
    while (size > 0) {
        const ssize_t n = write(fd, data, size);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        data += n;
        size -= static_cast<std::size_t>(n);
    }
    return true;
}

// Writes a fresh 0600 file next to the target and renames it into place, so a
// crash never leaves a half-written token and the file is never readable by
// others, not even for a moment. O_EXCL and O_NOFOLLOW refuse planted links.
void write_file(const fs::path& path, const Secret& token) {
    const fs::path temp = temp_path(path);
    unlink(temp.c_str()); // A leftover from an interrupted run.
    const int fd = open(temp.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) fail("create", temp, errno);

    const bool ok = write_all(fd, token.c_str(), token.size()) && write_all(fd, "\n", 1) && fsync(fd) == 0;
    const int code = errno;
    if (close(fd) != 0 || !ok) {
        unlink(temp.c_str());
        fail("write", temp, ok ? errno : code);
    }
    if (rename(temp.c_str(), path.c_str()) != 0) {
        const int rename_code = errno;
        unlink(temp.c_str());
        fail("write", path, rename_code);
    }
}

std::optional<Secret> read_file(const fs::path& path) {
    const int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) {
        if (errno == ENOENT) return std::nullopt;
        if (errno == ELOOP) {
            throw Error("refusing to use '" + path.string() + "' because it is a symbolic link; "
                        "run 'colosseum login' again to replace it");
        }
        fail("read", path, errno);
    }

    struct stat info{};
    if (fstat(fd, &info) != 0) {
        const int code = errno;
        close(fd);
        fail("read", path, code);
    }
    // Like ssh with private keys: a token others can read may already be leaked.
    if (!S_ISREG(info.st_mode) || info.st_uid != getuid() || (info.st_mode & 077) != 0) {
        close(fd);
        throw Error("refusing to use '" + path.string() + "' because other users can read it or it is not "
                    "your own regular file; run 'chmod 600 " + path.string() + "', or 'colosseum login' again");
    }

    Secret content(max_file_size);
    char c = 0;
    bool too_long = false;
    ssize_t n = 0;
    while ((n = read(fd, &c, 1)) == 1 || (n < 0 && errno == EINTR)) {
        if (n == 1 && !content.push_back(c)) { too_long = true; break; }
    }
    const int code = errno;
    secure_wipe(&c, sizeof c);
    close(fd);
    if (n < 0) fail("read", path, code);
    if (too_long) fail_file_too_long(path);
    return content;
}

bool remove_file(const fs::path& path) {
    if (unlink(path.c_str()) == 0) return true;
    if (errno == ENOENT) return false;
    fail("delete", path, errno);
}

#endif

} // namespace

fs::path token_path() {
    return config_dir() / "token";
}

void clean_token(Secret& token) {
    while (!token.empty() && is_space(token.view().back())) token.pop_back();
    std::size_t leading = 0;
    while (leading < token.size() && is_space(token.view()[leading])) ++leading;
    token.erase_front(leading);

    if (token.empty()) throw InputError("the token is empty");
    for (const char c : token.view()) {
        if (c < '!' || c > '~') {
            throw InputError("the token contains spaces, control characters or non-ASCII characters");
        }
    }
}

void save_token(const Secret& token) {
    const fs::path path = token_path();
    ensure_dir(path.parent_path());
    write_file(path, token);
}

std::optional<Secret> load_token() {
    if (const char* value = std::getenv(token_variable); value && *value) {
        const std::string_view view(value);
        Secret token(max_token_size);
        for (const char c : view) {
            if (!token.push_back(c)) {
                throw InputError(std::string(token_variable) + " is longer than " +
                                 std::to_string(max_token_size) + " characters");
            }
        }
        clean_token(token);
        return token;
    }

    const fs::path path = token_path();
    auto token = read_file(path);
    if (!token) return std::nullopt;
    try {
        clean_token(*token);
    } catch (const InputError& e) {
        throw InputError(std::string(e.what()) + " (in '" + path.string() + "')");
    }
    return token;
}

bool delete_token() {
    return remove_file(token_path());
}

} // namespace colosseum::auth
