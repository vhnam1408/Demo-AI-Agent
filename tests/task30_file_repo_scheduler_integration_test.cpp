#include "agent/ToolRegistry.h"
#include "models/TaskRepository.h"
#include "scheduler/constraint_validator.h"
#include "scheduler/priority_strategy.h"
#include "scheduler/scheduler.h"
#include "tools/ConflictCheckerTool.h"
#include "tools/ScheduleProposalStore.h"
#include "tools/ScheduleSolverTool.h"
#include "tools/file_tool.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>
#include <vector>

using namespace edu_schedule;

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "[FAIL] task30_file_repo_scheduler_integration_test: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

TimePoint utc(int year, unsigned month, unsigned day, int hour, int minute = 0) {
    const auto ymd = std::chrono::year{year} / std::chrono::month{month} / std::chrono::day{day};
    return std::chrono::sys_days{ymd} + std::chrono::hours{hour} + std::chrono::minutes{minute};
}

} // namespace

int main() {
    const auto baseTmp = std::filesystem::temp_directory_path() / "eduschedule_task30_test";
    const auto wsDir = baseTmp / "workspace";
    const auto siblingDir = baseTmp / "workspace_evil";
    std::error_code ec;
    std::filesystem::remove_all(baseTmp, ec);
    std::filesystem::create_directories(wsDir, ec);
    std::filesystem::create_directories(siblingDir, ec);

    // 1. Register FileTool (read_file, write_file) via ToolRegistry
    ToolRegistry registry;
    registry.registerTool(std::make_unique<WriteFileTool>(wsDir));
    registry.registerTool(std::make_unique<ReadFileTool>(wsDir));
    registry.allowTool("write_file");
    registry.allowTool("read_file");

    // Write tasks JSON into workspace
    const nlohmann::json taskSpec = {
        {"tasks", {
            {{"id", "T1"}, {"title", "Study OOP"}, {"course_id", "CSC10003"}, {"estimated_minutes", 90}, {"dependencies", nlohmann::json::array()}},
            {{"id", "T2"}, {"title", "Build Project"}, {"course_id", "CSC10003"}, {"estimated_minutes", 120}, {"dependencies", {"T1"}}}
        }}
    };
    const nlohmann::json writeReq = {
        {"path", "data/tasks.json"},
        {"content", taskSpec.dump(2)}
    };
    const auto writeRes = registry.execute("write_file", writeReq.dump());
    check(writeRes.success, "write_file inside workspace must succeed");

    // Negative: path traversal & sibling-prefix attack must be denied
    const auto traverseRes = registry.execute("write_file",
        R"({"path":"../outside.txt","content":"bad"})");
    check(!traverseRes.success, "write_file must reject ../ traversal");

    const nlohmann::json siblingWriteReq = {
        {"path", (siblingDir / "escaped.txt").string()},
        {"content", "sibling bypass attempt"}
    };
    check(!registry.execute("write_file", siblingWriteReq.dump()).success,
          "write_file must reject sibling-prefix directory outside workspace");

    {
        std::ofstream f(siblingDir / "secret.txt", std::ios::binary);
        f << "secret";
    }
    const nlohmann::json siblingReadReq = {
        {"path", (siblingDir / "secret.txt").string()}
    };
    check(!registry.execute("read_file", siblingReadReq.dump()).success,
          "read_file must reject sibling-prefix directory outside workspace");

    // Positive: Unicode Vietnamese path + append inside workspace
    const nlohmann::json unicodeWrite = {
        {"path", "ghi_chú_học_tập.txt"},
        {"content", "Môn OOP\n"},
        {"append", false}
    };
    check(registry.execute("write_file", unicodeWrite.dump()).success,
          "write_file must support UTF-8 Unicode filename");
    const nlohmann::json unicodeAppend = {
        {"path", "ghi_chú_học_tập.txt"},
        {"content", "Môn CSDL\n"},
        {"append", true}
    };
    check(registry.execute("write_file", unicodeAppend.dump()).success,
          "write_file append must succeed");
    const auto unicodeRead = registry.execute("read_file", R"({"path":"ghi_chú_học_tập.txt"})");
    check(unicodeRead.success && unicodeRead.message == "Môn OOP\nMôn CSDL\n",
          "read_file must preserve UTF-8 content and append order");

    const auto readMissing = registry.execute("read_file", R"({"path":"data/missing.json"})");
    check(!readMissing.success, "read_file on missing file must fail");

    // Read tasks JSON back and populate TaskRepository
    const auto readRes = registry.execute("read_file", R"({"path":"data/tasks.json"})");
    check(readRes.success, "read_file must succeed");
    const auto loadedJson = nlohmann::json::parse(readRes.message);

    auto repo = std::make_shared<InMemoryTaskRepository>();
    const TimePoint now = utc(2026, 12, 16, 1, 0);          // 08:00 UTC+7
    const TimePoint planningEnd = utc(2026, 12, 18, 15, 0); // 22:00 UTC+7 (+2 days)
    const TimePoint deadline = utc(2026, 12, 17, 15, 0);    // 22:00 UTC+7 next day

    for (const auto& item : loadedJson.at("tasks")) {
        Task t;
        t.id = item.at("id").get<std::string>();
        t.title = item.at("title").get<std::string>();
        t.courseId = item.at("course_id").get<std::string>();
        t.estimatedMinutes = item.at("estimated_minutes").get<int>();
        t.remainingMinutes = t.estimatedMinutes;
        t.deadline = deadline;
        for (const auto& dep : item.at("dependencies")) {
            t.dependencies.push_back(dep.get<std::string>());
        }
        check(repo->add(t), "Repository add task");
    }
    check(repo->count() == 2, "Repository must hold 2 loaded tasks");

    // 2. Wire Scheduler -> ScheduleSolverTool -> ConflictCheckerTool via ToolRegistry
    Schedule currentSchedule;
    currentSchedule.fixedEvents.push_back({
        "FE1", "OOP Lecture", {utc(2026, 12, 16, 2, 0), utc(2026, 12, 16, 4, 0)}
    });

    auto validator = std::make_shared<ConstraintValidator>();
    auto strategy = std::make_shared<UrgencySlackPriorityStrategy>();
    Scheduler scheduler(validator, strategy);
    auto proposalStore = std::make_shared<ScheduleProposalStore>();
    const auto allTasks = repo->findAll();

    registry.registerTool(std::make_unique<ScheduleSolverTool>(
        scheduler, allTasks, currentSchedule, now, planningEnd, proposalStore));
    registry.registerTool(std::make_unique<ConflictCheckerTool>(
        *validator, allTasks, currentSchedule, Schedule{}, now, proposalStore));
    registry.allowTool("schedule_solver");
    registry.allowTool("conflict_checker");

    const auto solveRes = registry.execute("schedule_solver", R"({"operation":"preview"})");
    check(solveRes.success, "schedule_solver preview must succeed");
    check(proposalStore->latestProposal.has_value(), "ScheduleProposalStore must be populated");
    check(proposalStore->latestProposal->status == SchedulingStatus::Scheduled,
          "Both tasks must be fully scheduled");

    const auto conflictRes = registry.execute("conflict_checker", "{}");
    check(conflictRes.success, "conflict_checker must verify proposal as valid");

    // Verify dependency ordering: every T2 session starts at or after latest T1 session end
    TimePoint t1End = now;
    TimePoint t2Start = planningEnd;
    for (const auto& session : proposalStore->latestProposal->proposedSchedule.studySessions) {
        if (session.taskId == "T1") t1End = std::max(t1End, session.time.end);
        if (session.taskId == "T2") t2Start = std::min(t2Start, session.time.start);
    }
    check(t2Start >= t1End, "Dependency order violation: T2 started before T1 ended");

    std::filesystem::remove_all(baseTmp, ec);
    std::cout << "[PASS] task30_file_repo_scheduler_integration_test\n";
    return 0;
}
