#include "agent/SkillLoader.h"
#include "agent/ToolRegistry.h"
#include "models/TaskRepository.h"
#include "tools/TaskLookupTool.h"
#include "tools/file_tool.h"
#include "tools/task_management_tool.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>

using namespace edu_schedule;

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "[FAIL] core02_skill_loader_registry_test: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::filesystem::path findRepoSkillsDir() {
    auto dir = std::filesystem::path(__FILE__).parent_path();
    while (!dir.empty()) {
        if (std::filesystem::is_directory(dir / "skills")) {
            return dir / "skills";
        }
        const auto parent = dir.parent_path();
        if (parent == dir) break;
        dir = parent;
    }
    return "skills";
}

} // namespace

int main() {
    // 1. Test real repository skills/ directory
    const auto repoSkills = findRepoSkillsDir();
    SkillLoader realLoader(repoSkills);
    const auto allReal = realLoader.loadAll();
    check(allReal.size() >= 4, "Repository skills/ must contain at least 4 skills");
    check(allReal.contains("adaptive_recovery.md"), "Missing adaptive_recovery.md");
    check(allReal.contains("deadline_extraction.md"), "Missing deadline_extraction.md");
    check(allReal.contains("study_habits_optimization.md"), "Missing study_habits_optimization.md");
    check(allReal.contains("task_decomposition.md"), "Missing task_decomposition.md");

    for (const auto& [name, skill] : allReal) {
        check(!skill.content.empty(), "Skill content must not be empty: " + name);
    }

    // Verify adaptive_recovery.md JSON schema matches ScheduleSolverTool contract
    const auto& recoverySkill = allReal.at("adaptive_recovery.md");
    check(recoverySkill.content.find("\"operation\": \"recovery_preview\"") != std::string::npos,
          "adaptive_recovery.md must use operation=recovery_preview");
    check(recoverySkill.content.find("\"action\": \"preview_recovery\"") == std::string::npos,
          "adaptive_recovery.md must not contain obsolete action=preview_recovery");

    // Keyword selection in English & Vietnamese
    const auto recSkills = realLoader.selectSkills("Toi bi lo phien hoc va can phuc hoi lich");
    check(!recSkills.empty() && recSkills[0].name == "adaptive_recovery.md",
          "Vietnamese recovery query must select adaptive_recovery.md");

    const auto decSkills = realLoader.selectSkills("Please decompose this final project into subtasks");
    check(!decSkills.empty() && decSkills[0].name == "task_decomposition.md",
          "Decomposition query must select task_decomposition.md");

    const auto deadSkills = realLoader.selectSkills("Trich xuat han nop bai tu syllabus");
    check(!deadSkills.empty() && deadSkills[0].name == "deadline_extraction.md",
          "Deadline extraction query must select deadline_extraction.md");

    const auto habitSkills = realLoader.selectSkills("Prevent burnout with Pomodoro study habits");
    check(!habitSkills.empty() && habitSkills[0].name == "study_habits_optimization.md",
          "Study habits query must select study_habits_optimization.md");

    check(realLoader.selectSkills("   ").empty(), "Blank query must return no skills");
    check(realLoader.selectSkills("recovery", 0).empty(), "maxResults=0 must return no skills");

    // 2. Security tests on isolated temporary skill directory
    const auto tmpBase = std::filesystem::temp_directory_path() / "eduschedule_core02_skills";
    const auto skillDir = tmpBase / "skills";
    const auto siblingDir = tmpBase / "skills_evil";
    std::error_code ec;
    std::filesystem::remove_all(tmpBase, ec);
    std::filesystem::create_directories(skillDir, ec);
    std::filesystem::create_directories(siblingDir, ec);

    {
        std::ofstream f(skillDir / "custom.md", std::ios::binary);
        f << "Keywords: alpha, beta\n# Custom Skill\nUse task_manager.\n";
    }
    {
        std::ofstream f(skillDir / "not_markdown.txt", std::ios::binary);
        f << "ignored";
    }
    {
        std::ofstream f(siblingDir / "secret.md", std::ios::binary);
        f << "# Secret outside skills dir";
    }

    SkillLoader isolated(skillDir);
    check(isolated.load("custom.md").has_value(), "Valid .md must load");
    check(!isolated.load("not_markdown.txt").has_value(), "Non-.md must be rejected");
    check(!isolated.load("../skills_evil/secret.md").has_value(), "Traversal .. must be rejected");
    check(!isolated.load("subdir/custom.md").has_value(), "Path separator / must be rejected");
    check(!isolated.load("subdir\\custom.md").has_value(), "Path separator \\ must be rejected");
    check(!isolated.load("").has_value(), "Empty filename must be rejected");
    check(!isolated.load("does_not_exist.md").has_value(), "Missing file must return nullopt");

    const auto customHit = isolated.selectSkills("Run ALPHA workflow");
    check(customHit.size() == 1 && customHit[0].name == "custom.md",
          "Custom Keywords header must match case-insensitively");

    SkillLoader missingDir(tmpBase / "no_such_dir");
    check(missingDir.loadAll().empty(), "Missing directory loadAll must return empty map");

    // 3. Skills must NOT grant or override ToolRegistry Default-Deny policy
    auto repo = std::make_shared<InMemoryTaskRepository>();
    ToolRegistry registry;
    registry.registerTool(std::make_unique<TaskManagementTool>(repo));
    registry.registerTool(std::make_unique<TaskLookupTool>(repo));
    registry.registerTool(std::make_unique<ReadFileTool>(tmpBase));
    check(!registry.isToolAllowed("task_manager"),
          "Loading skills must never auto-allow task_manager");
    check(!registry.execute("task_manager", R"({"action":"add"})").success,
          "Denied tool remains blocked even after loading skill mentioning it");

    std::filesystem::remove_all(tmpBase, ec);
    std::cout << "[PASS] core02_skill_loader_registry_test\n";
    return 0;
}
