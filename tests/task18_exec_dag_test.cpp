#include "harness/environment.h"
#include "tools/dependency_dag.h"
#include "tools/exec_tool.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

using namespace edu_schedule;

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "[FAIL] task18_exec_dag_test: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

#ifdef _WIN32
std::string wideToUtf8(std::wstring_view wide) {
    if (wide.empty()) return {};
    const int needed = WideCharToMultiByte(
        CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<std::size_t>(needed), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

std::vector<std::string> getUtf8Args() {
    std::vector<std::string> args;
    const wchar_t* p = GetCommandLineW();
    while (*p != L'\0') {
        while (*p == L' ' || *p == L'\t') ++p;
        if (*p == L'\0') break;
        std::wstring current;
        bool inQuotes = false;
        while (*p != L'\0') {
            if (!inQuotes && (*p == L' ' || *p == L'\t')) break;
            if (*p == L'\\') {
                std::size_t bs = 0;
                while (*p == L'\\') { ++bs; ++p; }
                if (*p == L'"') {
                    current.append(bs / 2, L'\\');
                    if (bs % 2 == 1) {
                        current.push_back(L'"');
                        ++p;
                    } else {
                        inQuotes = !inQuotes;
                        ++p;
                    }
                } else {
                    current.append(bs, L'\\');
                }
            } else if (*p == L'"') {
                inQuotes = !inQuotes;
                ++p;
            } else {
                current.push_back(*p++);
            }
        }
        args.push_back(wideToUtf8(current));
    }
    return args;
}
#endif

int runHelperMode(int argc, char* argv[]) {
#ifdef _WIN32
    const auto utf8Args = getUtf8Args();
    const std::string_view mode = utf8Args.size() >= 2 ? std::string_view(utf8Args[1]) : std::string_view(argv[1]);
    const std::string arg2 = utf8Args.size() >= 3 ? utf8Args[2] : (argc >= 3 ? std::string(argv[2]) : std::string{});
#else
    const std::string_view mode = argv[1];
    const std::string arg2 = argc >= 3 ? std::string(argv[2]) : std::string{};
#endif
    if (mode == "--helper-echo") {
        std::cout << "OUT:" << arg2 << std::flush;
        std::cerr << "ERR:" << arg2 << std::flush;
        return 0;
    }
    if (mode == "--helper-exit") {
        const int code = !arg2.empty() ? std::atoi(arg2.c_str()) : 1;
        std::cerr << "exiting with code " << code << std::flush;
        return code;
    }
    if (mode == "--helper-sleep") {
        const int ms = !arg2.empty() ? std::atoi(arg2.c_str()) : 2000;
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        std::cout << "awake" << std::flush;
        return 0;
    }
    if (mode == "--helper-flood") {
        const std::size_t count = !arg2.empty() ? static_cast<std::size_t>(std::stoul(arg2)) : 4096;
        std::cout << std::string(count, 'X') << std::flush;
        return 0;
    }
    if (mode == "--helper-cwd") {
        const auto u8 = std::filesystem::current_path().u8string();
        std::cout << std::string(reinterpret_cast<const char*>(u8.data()), u8.size()) << std::flush;
        return 0;
    }
    return 2;
}

void testDependencyDag() {
    DependencyDAG dag;
    check(!dag.addTask(""), "Empty task ID must be rejected");
    check(dag.addTask("T1"), "Add T1");
    check(!dag.addTask("T1"), "Duplicate T1 must be rejected");
    check(dag.addTask("T2"), "Add T2");
    check(dag.addTask("T3"), "Add T3");
    check(dag.containsTask("T1") && dag.containsTask("T2") && !dag.containsTask("T4"),
          "containsTask contract");

    check(!dag.addDependency("T1", "T1"), "Self-dependency must be rejected");
    check(!dag.addDependency("T1", "MISSING"), "Missing dependent must be rejected");
    check(!dag.addDependency("MISSING", "T1"), "Missing prerequisite must be rejected");
    check(dag.addDependency("T1", "T2"), "T1 -> T2");
    check(!dag.addDependency("T1", "T2"), "Duplicate edge must be rejected");
    check(!dag.addDependency("T2", "T1"), "Direct 2-node cycle must be rejected");
    check(dag.addDependency("T2", "T3"), "T2 -> T3");

    check(dag.dependentsOf("T1").size() == 1 && dag.dependentsOf("T1")[0] == "T2",
          "dependentsOf(T1)");
    check(dag.dependentsOf("T2").size() == 1 && dag.dependentsOf("T2")[0] == "T3",
          "dependentsOf(T2)");
    check(dag.dependentsOf("UNKNOWN").empty(), "dependentsOf(UNKNOWN) must be empty");

    Task a;
    a.id = "A";
    a.title = "Task A";
    Task b;
    b.id = "B";
    b.title = "Task B";
    b.dependencies = {"A"};
    const auto built = DependencyDAG::fromTasks({a, b});
    check(built.dependentsOf("A").size() == 1 && built.dependentsOf("A")[0] == "B",
          "fromTasks must map prerequisite -> dependent");

    bool threwMissing = false;
    try {
        Task broken;
        broken.id = "C";
        broken.dependencies = {"NO_SUCH_TASK"};
        (void)DependencyDAG::fromTasks({broken});
    } catch (const std::invalid_argument&) {
        threwMissing = true;
    }
    check(threwMissing, "fromTasks must throw on missing prerequisite");

    bool threwDuplicate = false;
    try {
        (void)DependencyDAG::fromTasks({a, a});
    } catch (const std::invalid_argument&) {
        threwDuplicate = true;
    }
    check(threwDuplicate, "fromTasks must throw on duplicate task IDs");
}

void testExecTool(const std::filesystem::path& selfExecutable) {
    bool threwNull = false;
    try {
        ExecTool bad(nullptr);
        (void)bad;
    } catch (const std::invalid_argument&) {
        threwNull = true;
    }
    check(threwNull, "ExecTool must reject null environment");

    // Native environment must deny ExecTool
    auto nativeEnv = std::make_shared<NativeEnvironment>();
    ExecTool nativeExec(nativeEnv);
    check(nativeExec.name() == "exec", "ExecTool name must be exec");
    check(!nativeExec.execute(R"({"command":"workspace_info"})").success,
          "ExecTool must be disabled outside SandboxEnvironment");

    const auto baseTmp =
        std::filesystem::temp_directory_path() / "eduschedule_task18_exec_sandbox";
    const auto sandboxRoot = baseTmp / "ws";
    const auto subDir = sandboxRoot / "sub";
    const auto siblingOutside = baseTmp / "ws_evil";
    std::error_code ec;
    std::filesystem::remove_all(baseTmp, ec);
    std::filesystem::create_directories(subDir, ec);
    std::filesystem::create_directories(siblingOutside, ec);

    auto sandboxEnv = std::make_shared<SandboxEnvironment>(sandboxRoot);
    sandboxEnv->setup();
    {
        std::ofstream f(sandboxRoot / "hello.txt", std::ios::binary);
        f << "hello";
    }

    ExecLimits limits;
    limits.timeout = std::chrono::milliseconds(3000);
    limits.maxOutputBytes = 256;

    ExecTool execTool(sandboxEnv, {}, limits);
    execTool.allowProgram("helper", selfExecutable);
    execTool.allowProgram("ghost", sandboxRoot / "does_not_exist_bin");

    // 1. Built-in sandbox operations remain backward-compatible
    const auto wsInfo = execTool.execute(R"({"command":"workspace_info"})");
    check(wsInfo.success && !wsInfo.message.empty(), "workspace_info must succeed");

    const auto listOk = execTool.execute(R"({"command":"list_files","path":"."})");
    check(listOk.success && listOk.message.find("hello.txt") != std::string::npos,
          "list_files must list files inside sandbox");

    check(!execTool.execute(R"({"command":"list_files","path":".."})").success,
          "list_files must reject path traversal");

    // 2. Allowed command + stdout/stderr capture + Vietnamese UTF-8
    const std::string vnText = "Lịch học OOP — Học kỳ 2026!";
    const nlohmann::json echoReq = {
        {"command", "run"},
        {"program", "helper"},
        {"args", {"--helper-echo", vnText}}
    };
    const auto echoRes = execTool.execute(echoReq.dump());
    check(echoRes.success, "Allowed helper echo must succeed: " + echoRes.message);
    const auto echoJson = nlohmann::json::parse(echoRes.message);
    check(echoJson["exit_code"] == 0 && echoJson["timed_out"] == false && echoJson["truncated"] == false,
          "Echo metadata mismatch");
    check(echoJson["stdout"] == ("OUT:" + vnText), "UTF-8 stdout mismatch");
    check(echoJson["stderr"] == ("ERR:" + vnText), "UTF-8 stderr mismatch");

    // 3. Denied command (Default-Deny)
    const auto deniedProg = execTool.execute(R"({"command":"run","program":"cmd","args":["/c","dir"]})");
    check(!deniedProg.success && deniedProg.message.find("not allowlisted") != std::string::npos,
          "Unlisted program must be denied with clear message");

    const auto rawShell = execTool.execute(R"({"command":"rm -rf /"})");
    check(!rawShell.success, "Raw shell string must be rejected");

    // 4. Invalid arguments & malformed JSON
    check(!execTool.execute("not json").success, "Malformed JSON must fail");
    check(!execTool.execute(R"({"path":"."})").success, "Missing command must fail");
    check(!execTool.execute(R"({"command":"run","program":"helper","args":"not-array"})").success,
          "Non-array args must fail");
    check(!execTool.execute(R"({"command":"run","program":"helper","args":[123]})").success,
          "Non-string arg element must fail");
    check(!execTool.execute(R"({"command":"run","program":"helper","timeout_ms":0})").success,
          "Zero timeout_ms must fail");

    // 5. Nonexistent executable
    const auto ghostRes = execTool.execute(R"({"command":"run","program":"ghost","args":[]})");
    check(!ghostRes.success && ghostRes.message.find("does not exist") != std::string::npos,
          "Nonexistent executable must fail cleanly");

    // 6. Nonzero exit code
    const auto nonZeroRes = execTool.execute(R"({"command":"run","program":"helper","args":["--helper-exit","7"]})");
    check(!nonZeroRes.success, "Nonzero exit code must produce success=false");
    const auto nonZeroJson = nlohmann::json::parse(nonZeroRes.message);
    check(nonZeroJson["exit_code"] == 7 && nonZeroJson["timed_out"] == false,
          "Nonzero exit code must be captured");
    check(nonZeroJson["stderr"].get<std::string>().find("7") != std::string::npos,
          "Stderr must be captured on nonzero exit");

    // 7. Timeout enforcement
    const auto timeoutRes = execTool.execute(
        R"({"command":"run","program":"helper","args":["--helper-sleep","2500"],"timeout_ms":200})");
    check(!timeoutRes.success, "Timed out subprocess must produce success=false");
    const auto timeoutJson = nlohmann::json::parse(timeoutRes.message);
    check(timeoutJson["timed_out"] == true, "timed_out flag must be true");

    // 8. Output limit enforcement
    const auto floodRes = execTool.execute(
        R"({"command":"run","program":"helper","args":["--helper-flood","1024"]})");
    check(floodRes.success, "Flood subprocess exited 0");
    const auto floodJson = nlohmann::json::parse(floodRes.message);
    check(floodJson["truncated"] == true, "Output exceeding limit must set truncated=true");
    check(floodJson["stdout"].get<std::string>().size() == 256,
          "Captured stdout must be capped at maxOutputBytes");

    // 9. Workspace restriction for cwd (valid sub-directory vs outside & sibling-prefix)
    const auto validCwd = execTool.execute(
        R"({"command":"run","program":"helper","args":["--helper-cwd"],"cwd":"sub"})");
    check(validCwd.success, "Subdirectory inside sandbox must be allowed as cwd");
    const auto validCwdJson = nlohmann::json::parse(validCwd.message);
    check(validCwdJson["stdout"].get<std::string>().find("sub") != std::string::npos,
          "Child working directory must match requested sandbox subdir");

    const auto outsideCwd = execTool.execute(
        R"({"command":"run","program":"helper","args":["--helper-cwd"],"cwd":".."})");
    check(!outsideCwd.success, "Parent directory outside sandbox must be rejected");

    const nlohmann::json siblingCwdReq = {
        {"command", "run"},
        {"program", "helper"},
        {"args", {"--helper-cwd"}},
        {"cwd", siblingOutside.string()}
    };
    check(!execTool.execute(siblingCwdReq.dump()).success,
          "Sibling-prefix directory outside sandbox must be rejected");

    std::filesystem::remove_all(baseTmp, ec);
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc >= 2 && std::string_view(argv[1]).starts_with("--helper-")) {
        return runHelperMode(argc, argv);
    }
    const auto selfExe = std::filesystem::weakly_canonical(std::filesystem::path(argv[0]));
    testDependencyDag();
    testExecTool(selfExe);
    std::cout << "[PASS] task18_exec_dag_test\n";
    return 0;
}
