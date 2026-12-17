#include "agent/ToolRegistry.h"
#include "models/TaskRepository.h"
#include "tools/TaskLookupTool.h"
#include "tools/task_management_tool.h"

#include <cstdlib>
#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace edu_schedule;

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "[FAIL] task26_tool_registry_repository_test: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

} // namespace

int main() {
    // 1. TaskManagementTool null repository guard
    bool threwNull = false;
    try {
        TaskManagementTool bad(nullptr);
        (void)bad;
    } catch (const std::invalid_argument&) {
        threwNull = true;
    }
    check(threwNull, "TaskManagementTool must reject null repository");

    // 2. Dynamic registration & Default-Deny policy in ToolRegistry
    auto repo = std::make_shared<InMemoryTaskRepository>();
    ToolRegistry registry;
    registry.registerTool(std::make_unique<TaskManagementTool>(repo));
    bool threwDup = false;
    try {
        registry.registerTool(std::make_unique<TaskManagementTool>(repo));
    } catch (const std::exception&) {
        threwDup = true;
    }
    check(threwDup, "Duplicate tool registration must throw");
    registry.registerTool(std::make_unique<TaskLookupTool>(repo));
    check(registry.hasTool("task_manager") && registry.hasTool("task_lookup"),
          "Registered tools must be found");
    check(!registry.isToolAllowed("task_manager"), "Default-Deny: tool must be denied initially");

    const auto deniedExec = registry.execute("task_lookup", R"({"action":"count"})");
    check(!deniedExec.success, "Executing non-allowlisted tool must fail");

    const auto unknownExec = registry.execute("nonexistent_tool", "{}");
    check(!unknownExec.success, "Executing unknown tool must fail");

    registry.allowTool("task_manager");
    registry.allowTool("task_lookup");
    check(registry.isToolAllowed("task_manager") && registry.isToolAllowed("task_lookup"),
          "Allowlisted tools must be allowed");

    // 3. TaskManagementTool CRUD via ToolRegistry
    const auto add1 = registry.execute("task_manager", R"({
        "action": "add",
        "task": {
            "id": "T-OOP-1",
            "title": "Design Patterns",
            "course_id": "CSC10003",
            "estimated_minutes": 180
        }
    })");
    check(add1.success, "Add T-OOP-1 must succeed");

    const auto addDup = registry.execute("task_manager", R"({
        "action": "add",
        "task": {"id": "T-OOP-1", "title": "Dup", "estimated_minutes": 60}
    })");
    check(!addDup.success, "Adding duplicate task ID must fail");

    const auto add2 = registry.execute("task_manager", R"({
        "action": "add",
        "task": {
            "id": "T-DSA-1",
            "title": "Graph Algorithms",
            "course_id": "CSC10004",
            "estimated_minutes": 120,
            "dependencies": ["T-OOP-1"]
        }
    })");
    check(add2.success, "Add T-DSA-1 must succeed");

    // 4. TaskLookupTool queries via ToolRegistry
    const auto countRes = registry.execute("task_lookup", R"({"action":"count"})");
    check(countRes.success && countRes.message == "2", "Count must be 2");

    const auto byId = registry.execute("task_lookup", R"({"action":"find_by_id","task_id":"T-OOP-1"})");
    check(byId.success, "find_by_id must succeed");
    const auto byIdJson = nlohmann::json::parse(byId.message);
    check(byIdJson["title"] == "Design Patterns" && byIdJson["estimated_minutes"] == 180,
          "find_by_id payload mismatch");

    const auto byCourse = registry.execute("task_lookup", R"({"action":"find_by_course","course_id":"CSC10004"})");
    check(byCourse.success && nlohmann::json::parse(byCourse.message).size() == 1,
          "find_by_course must return 1 task");

    const auto missingId = registry.execute("task_lookup", R"({"action":"find_by_id","task_id":"NO_ID"})");
    check(!missingId.success, "Missing task ID must return failure");

    // 5. Mutations: update_remaining, update_status, delete
    const auto updRem = registry.execute("task_manager", R"({
        "action": "update_remaining",
        "task_id": "T-OOP-1",
        "remaining_minutes": 60
    })");
    check(updRem.success, "update_remaining must succeed");
    check(repo->findById("T-OOP-1")->remainingMinutes == 60, "Remaining minutes updated");

    const auto negRem = registry.execute("task_manager", R"({
        "action": "update_remaining",
        "task_id": "T-OOP-1",
        "remaining_minutes": -5
    })");
    check(!negRem.success, "Negative remaining_minutes must be rejected");

    const auto updStatus = registry.execute("task_manager", R"({
        "action": "update_status",
        "task_id": "T-OOP-1",
        "status": "Done"
    })");
    check(updStatus.success, "update_status Done must succeed");
    check(repo->findById("T-OOP-1")->status == TaskStatus::Done &&
          repo->findById("T-OOP-1")->remainingMinutes == 0,
          "Marking Done must zero remainingMinutes");

    const auto doneList = registry.execute("task_lookup", R"({"action":"find_by_status","status":"Done"})");
    check(doneList.success && nlohmann::json::parse(doneList.message).size() == 1,
          "find_by_status Done must return 1 task");

    const auto delRes = registry.execute("task_manager", R"({"action":"delete","task_id":"T-DSA-1"})");
    check(delRes.success && repo->count() == 1, "delete must remove task");

    const auto delMissing = registry.execute("task_manager", R"({"action":"delete","task_id":"T-DSA-1"})");
    check(!delMissing.success, "Deleting already-removed task must fail");

    // 6. Deny overrides Allow
    registry.denyTool("task_manager");
    check(!registry.isToolAllowed("task_manager"), "denyTool must block previously allowed tool");
    check(!registry.execute("task_manager", R"({"action":"delete","task_id":"T-OOP-1"})").success,
          "Denied tool must not execute");

    // 7. Legacy single-task constructor for TaskLookupTool
    Task single;
    single.id = "LEGACY-1";
    single.title = "Legacy Task";
    TaskLookupTool legacyLookup(single);
    check(legacyLookup.execute("LEGACY-1").success, "Legacy lookup positive");
    check(!legacyLookup.execute("OTHER").success, "Legacy lookup negative");

    std::cout << "[PASS] task26_tool_registry_repository_test\n";
    return 0;
}
