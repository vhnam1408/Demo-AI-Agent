#include "harness/environment.h"
#include "models/TaskRepository.h"
#include "tools/task_decomposer.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>

using namespace edu_schedule;

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "[FAIL] task22_decomposer_bootstrapper_test: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testWorkspaceBootstrapper() {
    const auto sandboxDir =
        std::filesystem::temp_directory_path() / "eduschedule_task22_bootstrap";
    std::error_code ec;
    std::filesystem::remove_all(sandboxDir, ec);
    auto env = std::make_shared<SandboxEnvironment>(sandboxDir);
    env->setup();

    WorkspaceBootstrapper bootstrapper(env);
    WorkspaceConfig cfg;
    cfg.courseId = "CSC10003";
    cfg.taskId = "oop_proj";
    cfg.title = "EduSchedule OOP Project";
    cfg.referenceLinks = {"https://en.cppreference.com/w/cpp/23"};
    Task sub;
    sub.id = "oop_proj_design";
    sub.title = "UML Design";
    sub.estimatedMinutes = 90;
    sub.remainingMinutes = 90;
    cfg.subtasks.push_back(sub);

    const auto ok = bootstrapper.bootstrap(cfg);
    check(ok.success, "Bootstrap valid workspace must succeed");
    check(ok.createdFiles.size() == 5, "Bootstrap must create 5 template files");
    check(std::filesystem::exists(ok.rootPath / "README.md"), "README.md missing");
    check(std::filesystem::exists(ok.rootPath / "docs" / "requirements.md"), "requirements.md missing");
    check(std::filesystem::exists(ok.rootPath / "docs" / "references.md"), "references.md missing");
    check(std::filesystem::exists(ok.rootPath / "src" / "main.cpp"), "src/main.cpp missing");
    check(std::filesystem::exists(ok.rootPath / "reports" / "final_report.md"), "final_report.md missing");

    // Negative: empty taskId
    WorkspaceConfig emptyId = cfg;
    emptyId.taskId.clear();
    check(!bootstrapper.bootstrap(emptyId).success, "Empty taskId must fail");

    // Negative: path traversal in taskId or courseId
    WorkspaceConfig traversal = cfg;
    traversal.taskId = "../escape";
    check(!bootstrapper.bootstrap(traversal).success, "Path traversal in taskId must fail");

    WorkspaceConfig courseTraversal = cfg;
    courseTraversal.courseId = "../escape";
    check(!bootstrapper.bootstrap(courseTraversal).success, "Path traversal in courseId must fail");

    // Negative: null environment
    WorkspaceBootstrapper nullBoot(nullptr);
    check(!nullBoot.bootstrap(cfg).success, "Null environment must fail");

    std::filesystem::remove_all(sandboxDir, ec);
}

void testTaskDecomposerAndTool() {
    const auto sandboxDir =
        std::filesystem::temp_directory_path() / "eduschedule_task22_decomposer";
    std::error_code ec;
    std::filesystem::remove_all(sandboxDir, ec);
    auto env = std::make_shared<SandboxEnvironment>(sandboxDir);
    env->setup();
    auto repo = std::make_shared<InMemoryTaskRepository>();

    TaskDecomposer decomposer(repo, env);

    // Positive: SoftwareProject pattern + deadline + workspace bootstrap
    DecompositionRequest req;
    req.parentTaskId = "proj_oop";
    req.title = "OOP Final Project";
    req.courseId = "CSC10003";
    req.totalEstimatedMinutes = 300;
    req.deadline = std::chrono::system_clock::now() + std::chrono::hours(120);
    req.pattern = DecompositionPattern::SoftwareProject;
    req.bootstrapWorkspace = true;

    const auto res = decomposer.decompose(req);
    check(res.success, "SoftwareProject decomposition must succeed");
    check(res.subtasks.size() == 5, "SoftwareProject must generate 5 subtasks");
    int sumMinutes = 0;
    for (std::size_t i = 0; i < res.subtasks.size(); ++i) {
        sumMinutes += res.subtasks[i].estimatedMinutes;
        check(res.subtasks[i].deadline.has_value(), "Intermediate deadline must be assigned");
        if (i > 0) {
            check(res.subtasks[i].dependencies.size() == 1 &&
                  res.subtasks[i].dependencies[0] == res.subtasks[i - 1].id,
                  "Subtask must depend on previous subtask");
        }
    }
    check(sumMinutes == 300, "Sum of subtask minutes must equal totalEstimatedMinutes");
    check(repo->count() == 5, "Subtasks must be saved to repository");
    check(res.workspace.has_value() && res.workspace->success, "Workspace bootstrap must succeed");

    // Positive: Custom pattern
    DecompositionRequest customReq;
    customReq.parentTaskId = "custom_task";
    customReq.totalEstimatedMinutes = 120;
    customReq.pattern = DecompositionPattern::Custom;
    customReq.customStepTitles = {"Step A", "Step B", "Step C"};
    const auto customRes = decomposer.decompose(customReq);
    check(customRes.success && customRes.subtasks.size() == 3, "Custom decomposition must produce 3 steps");

    // Negative: Custom pattern with empty steps
    DecompositionRequest badCustom = customReq;
    badCustom.customStepTitles.clear();
    check(!decomposer.decompose(badCustom).success, "Empty custom steps must fail");

    // Negative: empty parentTaskId and negative minutes
    DecompositionRequest badId = customReq;
    badId.parentTaskId.clear();
    check(!decomposer.decompose(badId).success, "Empty parentTaskId must fail");

    DecompositionRequest negMin = customReq;
    negMin.totalEstimatedMinutes = -10;
    check(!decomposer.decompose(negMin).success, "Negative estimated minutes must fail");

    // TaskDecomposerTool JSON contract
    auto toolRepo = std::make_shared<InMemoryTaskRepository>();
    TaskDecomposerTool tool(toolRepo, env);
    check(tool.name() == "task_decomposer", "Tool name must be task_decomposer");

    const auto toolOk = tool.execute(R"({
        "task_id": "lab04",
        "title": "Lab 04",
        "course_id": "CSC10004",
        "pattern": "lab_assignment",
        "estimated_minutes": 180,
        "bootstrap_workspace": true
    })");
    check(toolOk.success, "TaskDecomposerTool valid JSON must succeed");
    check(toolRepo->count() == 4, "LabAssignment must persist 4 subtasks");

    check(!tool.execute("invalid json").success, "Malformed JSON must fail");
    check(!tool.execute(R"({"title":"no id"})").success, "Missing task_id must fail");

    std::filesystem::remove_all(sandboxDir, ec);
}

} // namespace

int main() {
    testWorkspaceBootstrapper();
    testTaskDecomposerAndTool();
    std::cout << "[PASS] task22_decomposer_bootstrapper_test\n";
    return 0;
}
