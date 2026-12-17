#include "exec_tool.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace edu_schedule {
namespace {

using json = nlohmann::json;
constexpr std::size_t kMaxListedEntries = 100;

std::filesystem::path pathFromUtf8(std::string_view text) {
    return std::filesystem::path(
        std::u8string_view(reinterpret_cast<const char8_t*>(text.data()), text.size()));
}

std::string pathToUtf8(const std::filesystem::path& path) {
    const auto u8 = path.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

ToolResult listFiles(const IEnvironment& environment, const json& request) {
    const auto root = environment.getWorkingDir();
    const auto relative = request.value("path", std::string("."));
    const std::filesystem::path requestedPath = pathFromUtf8(relative);
    const auto target = requestedPath.is_absolute() ? requestedPath : root / requestedPath;

    if (!environment.isPathAllowed(target)) {
        return {false, "Path is outside the sandbox."};
    }

    std::error_code ec;
    if (!std::filesystem::is_directory(target, ec) || ec) {
        return {false, "Requested path is not an accessible directory."};
    }

    std::ostringstream output;
    std::size_t count = 0;
    for (std::filesystem::directory_iterator it(target, ec), end; !ec && it != end; it.increment(ec)) {
        if (count == kMaxListedEntries) {
            output << "... (listing capped at " << kMaxListedEntries << " entries)\n";
            break;
        }
        output << pathToUtf8(it->path().filename()) << '\n';
        ++count;
    }
    if (ec) {
        return {false, "Could not list directory: " + ec.message()};
    }
    return {true, output.str()};
}

struct ProcessResult {
    bool launched = false;
    int exitCode = -1;
    bool timedOut = false;
    bool truncated = false;
    std::string stdoutData;
    std::string stderrData;
    std::string launchError;
};

#ifdef _WIN32

struct WinHandle {
    HANDLE handle = nullptr;
    WinHandle() = default;
    explicit WinHandle(HANDLE h) noexcept : handle(h) {}
    ~WinHandle() { reset(); }
    WinHandle(const WinHandle&) = delete;
    WinHandle& operator=(const WinHandle&) = delete;
    WinHandle(WinHandle&& other) noexcept : handle(other.handle) { other.handle = nullptr; }
    WinHandle& operator=(WinHandle&& other) noexcept {
        if (this != &other) {
            reset();
            handle = other.handle;
            other.handle = nullptr;
        }
        return *this;
    }
    void reset(HANDLE h = nullptr) noexcept {
        if (handle != nullptr && handle != INVALID_HANDLE_VALUE) {
            CloseHandle(handle);
        }
        handle = h;
    }
    [[nodiscard]] bool valid() const noexcept {
        return handle != nullptr && handle != INVALID_HANDLE_VALUE;
    }
};

std::wstring utf8ToWide(std::string_view text) {
    if (text.empty()) return {};
    const int needed = MultiByteToWideChar(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring wide(static_cast<std::size_t>(needed), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), needed);
    return wide;
}

// Quy tắc trích dẫn tham số chuẩn CreateProcessW (CommandLineToArgvW), không đi qua cmd.exe.
std::wstring quoteWinArg(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        return arg;
    }
    std::wstring out;
    out.push_back(L'"');
    for (std::size_t i = 0; i < arg.size(); ++i) {
        std::size_t backslashes = 0;
        while (i < arg.size() && arg[i] == L'\\') {
            ++backslashes;
            ++i;
        }
        if (i == arg.size()) {
            out.append(backslashes * 2, L'\\');
            break;
        }
        if (arg[i] == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
            out.push_back(L'"');
        } else {
            out.append(backslashes, L'\\');
            out.push_back(arg[i]);
        }
    }
    out.push_back(L'"');
    return out;
}

void drainWinPipe(HANDLE pipe, std::string& out, std::size_t maxBytes, bool& truncated) {
    char buffer[4096];
    DWORD bytesRead = 0;
    while (ReadFile(pipe, buffer, sizeof(buffer), &bytesRead, nullptr) && bytesRead > 0) {
        if (out.size() < maxBytes) {
            const std::size_t remaining = maxBytes - out.size();
            const std::size_t toCopy = std::min<std::size_t>(remaining, bytesRead);
            out.append(buffer, toCopy);
            if (toCopy < bytesRead) {
                truncated = true;
            }
        } else {
            truncated = true;
        }
    }
}

ProcessResult runSubprocess(
    const std::filesystem::path& executable,
    const std::vector<std::string>& args,
    const std::filesystem::path& workingDir,
    std::chrono::milliseconds timeout,
    std::size_t maxOutputBytes) {
    ProcessResult result;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = nullptr;

    HANDLE rawOutRead = nullptr, rawOutWrite = nullptr;
    HANDLE rawErrRead = nullptr, rawErrWrite = nullptr;
    if (!CreatePipe(&rawOutRead, &rawOutWrite, &sa, 0)) {
        result.launchError = "Failed to create stdout pipe.";
        return result;
    }
    WinHandle outRead(rawOutRead), outWrite(rawOutWrite);

    if (!CreatePipe(&rawErrRead, &rawErrWrite, &sa, 0)) {
        result.launchError = "Failed to create stderr pipe.";
        return result;
    }
    WinHandle errRead(rawErrRead), errWrite(rawErrWrite);

    SetHandleInformation(outRead.handle, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(errRead.handle, HANDLE_FLAG_INHERIT, 0);

    WinHandle nulIn(CreateFileW(
        L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
        &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));

    const std::wstring appWide = executable.wstring();
    std::wstring cmdLine = quoteWinArg(appWide);
    for (const auto& arg : args) {
        cmdLine.push_back(L' ');
        cmdLine += quoteWinArg(utf8ToWide(arg));
    }
    const std::wstring cwdWide = workingDir.wstring();

    STARTUPINFOW si{};
    si.cb = sizeof(STARTUPINFOW);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = nulIn.valid() ? nulIn.handle : nullptr;
    si.hStdOutput = outWrite.handle;
    si.hStdError = errWrite.handle;

    PROCESS_INFORMATION pi{};
    std::vector<wchar_t> mutableCmd(cmdLine.begin(), cmdLine.end());
    mutableCmd.push_back(L'\0');

    const BOOL ok = CreateProcessW(
        appWide.c_str(),
        mutableCmd.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        cwdWide.c_str(),
        &si,
        &pi);

    // Đóng phía write của pipe trong parent ngay sau CreateProcessW để ReadFile gặp EOF khi child kết thúc.
    outWrite.reset();
    errWrite.reset();
    nulIn.reset();

    if (!ok) {
        const DWORD errCode = GetLastError();
        result.launchError = "CreateProcessW failed with error code " + std::to_string(errCode);
        return result;
    }

    WinHandle procHandle(pi.hProcess);
    WinHandle threadHandle(pi.hThread);
    result.launched = true;

    bool outTrunc = false;
    bool errTrunc = false;
    std::thread outReader([&] {
        drainWinPipe(outRead.handle, result.stdoutData, maxOutputBytes, outTrunc);
    });
    std::thread errReader([&] {
        drainWinPipe(errRead.handle, result.stderrData, maxOutputBytes, errTrunc);
    });

    const DWORD waitMs = static_cast<DWORD>(std::min<long long>(
        timeout.count(), static_cast<long long>(INFINITE - 1)));
    const DWORD waitStatus = WaitForSingleObject(procHandle.handle, waitMs);
    if (waitStatus == WAIT_TIMEOUT) {
        result.timedOut = true;
        TerminateProcess(procHandle.handle, 124);
        WaitForSingleObject(procHandle.handle, 3000);
    }

    DWORD exitCode = 1;
    if (GetExitCodeProcess(procHandle.handle, &exitCode)) {
        result.exitCode = static_cast<int>(exitCode);
    }

    outReader.join();
    errReader.join();
    result.truncated = outTrunc || errTrunc;
    return result;
}

#else

struct PosixFd {
    int fd = -1;
    PosixFd() = default;
    explicit PosixFd(int value) noexcept : fd(value) {}
    ~PosixFd() { reset(); }
    PosixFd(const PosixFd&) = delete;
    PosixFd& operator=(const PosixFd&) = delete;
    void reset(int value = -1) noexcept {
        if (fd >= 0) {
            ::close(fd);
        }
        fd = value;
    }
};

ProcessResult runSubprocess(
    const std::filesystem::path& executable,
    const std::vector<std::string>& args,
    const std::filesystem::path& workingDir,
    std::chrono::milliseconds timeout,
    std::size_t maxOutputBytes) {
    ProcessResult result;

    int outPipe[2]{-1, -1};
    int errPipe[2]{-1, -1};
    if (::pipe(outPipe) != 0) {
        result.launchError = "Failed to create stdout pipe.";
        return result;
    }
    PosixFd outRead(outPipe[0]), outWrite(outPipe[1]);

    if (::pipe(errPipe) != 0) {
        result.launchError = "Failed to create stderr pipe.";
        return result;
    }
    PosixFd errRead(errPipe[0]), errWrite(errPipe[1]);

    const std::string execPath = executable.string();
    const std::string cwdStr = workingDir.string();

    std::vector<std::string> argvStorage;
    argvStorage.reserve(args.size() + 1);
    argvStorage.push_back(execPath);
    for (const auto& a : args) {
        argvStorage.push_back(a);
    }
    std::vector<char*> argvPtrs;
    argvPtrs.reserve(argvStorage.size() + 1);
    for (auto& s : argvStorage) {
        argvPtrs.push_back(s.data());
    }
    argvPtrs.push_back(nullptr);

    const pid_t pid = ::fork();
    if (pid < 0) {
        result.launchError = "fork() failed.";
        return result;
    }

    if (pid == 0) {
        const int devNull = ::open("/dev/null", O_RDONLY);
        if (devNull >= 0) {
            ::dup2(devNull, STDIN_FILENO);
            ::close(devNull);
        }
        ::dup2(outWrite.fd, STDOUT_FILENO);
        ::dup2(errWrite.fd, STDERR_FILENO);
        outRead.reset();
        outWrite.reset();
        errRead.reset();
        errWrite.reset();

        if (::chdir(cwdStr.c_str()) != 0) {
            ::_exit(126);
        }
        ::execv(execPath.c_str(), argvPtrs.data());
        ::_exit(127);
    }

    outWrite.reset();
    errWrite.reset();
    result.launched = true;

    ::fcntl(outRead.fd, F_SETFL, ::fcntl(outRead.fd, F_GETFL, 0) | O_NONBLOCK);
    ::fcntl(errRead.fd, F_SETFL, ::fcntl(errRead.fd, F_GETFL, 0) | O_NONBLOCK);

    const auto deadline = std::chrono::steady_clock::now() + timeout;
    bool outOpen = true;
    bool errOpen = true;
    bool childDone = false;
    int status = 0;

    auto drainFd = [&](int fd, std::string& target, bool& isOpen) {
        char buf[4096];
        while (true) {
            const ssize_t n = ::read(fd, buf, sizeof(buf));
            if (n > 0) {
                const auto count = static_cast<std::size_t>(n);
                if (target.size() < maxOutputBytes) {
                    const std::size_t toCopy = std::min(maxOutputBytes - target.size(), count);
                    target.append(buf, toCopy);
                    if (toCopy < count) result.truncated = true;
                } else {
                    result.truncated = true;
                }
            } else if (n == 0) {
                isOpen = false;
                break;
            } else {
                if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                isOpen = false;
                break;
            }
        }
    };

    while (outOpen || errOpen || !childDone) {
        if (!childDone) {
            const pid_t r = ::waitpid(pid, &status, WNOHANG);
            if (r == pid) {
                childDone = true;
            }
        }

        const auto now = std::chrono::steady_clock::now();
        if (!childDone && now >= deadline) {
            result.timedOut = true;
            ::kill(pid, SIGKILL);
            ::waitpid(pid, &status, 0);
            childDone = true;
            if (outOpen) drainFd(outRead.fd, result.stdoutData, outOpen);
            if (errOpen) drainFd(errRead.fd, result.stderrData, errOpen);
            break;
        }

        if (!outOpen && !errOpen) {
            if (childDone) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        struct pollfd fds[2];
        nfds_t nfds = 0;
        int outIdx = -1, errIdx = -1;
        if (outOpen) {
            outIdx = static_cast<int>(nfds);
            fds[nfds++] = {outRead.fd, POLLIN | POLLHUP, 0};
        }
        if (errOpen) {
            errIdx = static_cast<int>(nfds);
            fds[nfds++] = {errRead.fd, POLLIN | POLLHUP, 0};
        }

        int waitMs = 20;
        if (!childDone) {
            const auto rem = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();
            waitMs = static_cast<int>(std::clamp<long long>(rem, 1, 50));
        }

        const int ready = ::poll(fds, nfds, waitMs);
        if (ready > 0) {
            if (outIdx >= 0 && (fds[outIdx].revents & (POLLIN | POLLHUP | POLLERR))) {
                drainFd(outRead.fd, result.stdoutData, outOpen);
            }
            if (errIdx >= 0 && (fds[errIdx].revents & (POLLIN | POLLHUP | POLLERR))) {
                drainFd(errRead.fd, result.stderrData, errOpen);
            }
        }
    }

    if (WIFEXITED(status)) {
        result.exitCode = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result.exitCode = 128 + WTERMSIG(status);
    }
    return result;
}

#endif

} // namespace

ExecTool::ExecTool(
    std::shared_ptr<const IEnvironment> environment,
    std::unordered_map<std::string, std::filesystem::path> allowedPrograms,
    ExecLimits limits)
    : environment_(std::move(environment)),
      allowedPrograms_(std::move(allowedPrograms)),
      limits_(limits) {
    if (!environment_) {
        throw std::invalid_argument("ExecTool requires an environment");
    }
    if (limits_.timeout <= std::chrono::milliseconds{0}) {
        throw std::invalid_argument("ExecTool timeout must be positive");
    }
    if (limits_.maxOutputBytes == 0) {
        throw std::invalid_argument("ExecTool maxOutputBytes must be positive");
    }
}

void ExecTool::allowProgram(std::string alias, std::filesystem::path executablePath) {
    if (alias.empty() || executablePath.empty()) {
        throw std::invalid_argument("Program alias and executable path must be non-empty");
    }
    allowedPrograms_.insert_or_assign(std::move(alias), std::move(executablePath));
}

bool ExecTool::isProgramAllowed(std::string_view alias) const {
    return allowedPrograms_.contains(std::string(alias));
}

std::string_view ExecTool::name() const noexcept { return "exec"; }

std::string_view ExecTool::description() const noexcept {
    return "Runs allowlisted sandbox operations (workspace_info, list_files) or allowlisted "
           "programs without a shell: {\"command\":\"run\",\"program\":\"ALIAS\",\"args\":[...],\"cwd\":\".\"}.";
}

std::string_view ExecTool::schema() const noexcept {
    return R"({
  "type": "object",
  "required": ["command"],
  "properties": {
    "command": {"type": "string"},
    "path": {"type": "string"},
    "program": {"type": "string"},
    "args": {"type": "array", "items": {"type": "string"}},
    "cwd": {"type": "string"},
    "timeout_ms": {"type": "integer", "minimum": 1}
  }
})";
}

ToolResult ExecTool::execute(std::string_view input) {
    if (!environment_->isSandbox()) {
        return {false, "ExecTool is disabled outside SandboxEnvironment."};
    }

    try {
        const auto request = json::parse(input);
        if (!request.is_object() || !request.contains("command")
            || !request["command"].is_string()) {
            return {false, "Expected JSON object with a string command."};
        }

        const auto command = request["command"].get<std::string>();
        if (command == "workspace_info") {
            return {true, pathToUtf8(environment_->getWorkingDir())};
        }
        if (command == "list_files") {
            if (request.contains("path") && !request["path"].is_string()) {
                return {false, "path must be a string."};
            }
            return listFiles(*environment_, request);
        }

        std::string programAlias;
        if (command == "run") {
            if (!request.contains("program") || !request["program"].is_string()
                || request["program"].get<std::string>().empty()) {
                return {false, "Command 'run' requires a non-empty string field 'program'."};
            }
            programAlias = request["program"].get<std::string>();
        } else if (allowedPrograms_.contains(command)) {
            programAlias = command;
        } else {
            return {false, "Command is not allowlisted: " + command};
        }

        const auto progIt = allowedPrograms_.find(programAlias);
        if (progIt == allowedPrograms_.end()) {
            return {false, "Program is not allowlisted: " + programAlias};
        }

        std::vector<std::string> args;
        if (request.contains("args")) {
            if (!request["args"].is_array()) {
                return {false, "Field 'args' must be an array of strings."};
            }
            for (const auto& item : request["args"]) {
                if (!item.is_string()) {
                    return {false, "Every element of 'args' must be a string."};
                }
                const auto value = item.get<std::string>();
                if (value.find('\0') != std::string::npos) {
                    return {false, "Arguments cannot contain NUL characters."};
                }
                args.push_back(value);
            }
        }

        std::chrono::milliseconds effectiveTimeout = limits_.timeout;
        if (request.contains("timeout_ms")) {
            if (!request["timeout_ms"].is_number_integer()) {
                return {false, "Field 'timeout_ms' must be a positive integer."};
            }
            const long long requestedMs = request["timeout_ms"].get<long long>();
            if (requestedMs <= 0) {
                return {false, "Field 'timeout_ms' must be positive."};
            }
            effectiveTimeout = std::min(limits_.timeout, std::chrono::milliseconds{requestedMs});
        }

        std::filesystem::path targetCwd = environment_->getWorkingDir();
        if (request.contains("cwd")) {
            if (!request["cwd"].is_string()) {
                return {false, "Field 'cwd' must be a string."};
            }
            const auto cwdRel = pathFromUtf8(request["cwd"].get<std::string>());
            targetCwd = cwdRel.is_absolute() ? cwdRel : (targetCwd / cwdRel);
        }

        if (!environment_->isPathAllowed(targetCwd)) {
            return {false, "Working directory is outside the sandbox."};
        }

        std::error_code ec;
        if (!std::filesystem::is_directory(targetCwd, ec) || ec) {
            return {false, "Working directory does not exist or is not a directory."};
        }

        const auto& exePath = progIt->second;
        if (!std::filesystem::exists(exePath, ec) || !std::filesystem::is_regular_file(exePath, ec)) {
            return {false, "Allowlisted executable does not exist: " + pathToUtf8(exePath)};
        }

        const ProcessResult proc = runSubprocess(
            exePath, args, targetCwd, effectiveTimeout, limits_.maxOutputBytes);
        if (!proc.launched) {
            return {false, "Failed to launch program '" + programAlias + "': " + proc.launchError};
        }

        const json payload = {
            {"program", programAlias},
            {"exit_code", proc.exitCode},
            {"timed_out", proc.timedOut},
            {"truncated", proc.truncated},
            {"stdout", proc.stdoutData},
            {"stderr", proc.stderrData}
        };
        const bool ok = !proc.timedOut && proc.exitCode == 0;
        return {ok, payload.dump(-1, ' ', false, json::error_handler_t::replace)};
    } catch (const json::exception& error) {
        return {false, std::string("Invalid request: ") + error.what()};
    } catch (const std::filesystem::filesystem_error& error) {
        return {false, std::string("Filesystem error: ") + error.what()};
    }
}

} // namespace edu_schedule
