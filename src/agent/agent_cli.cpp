#include "agent/agent_cli.h"
#include "repo_path.h"
#include "agent/agent_loop.h"
#include "agent/ToolRegistry.h"
#include "agent/SkillLoader.h"
#include "client/ollama_client.h"
#include "harness/environment.h"
#include "models/TaskRepository.h"
#include "tools/calculator_tool.h"
#include "tools/exec_tool.h"
#include "tools/file_tool.h"
#include "tools/ics_exporter_tool.h"
#include "tools/task_decomposer.h"
#include "tools/task_management_tool.h"
#include "tools/TaskLookupTool.h"
#include "tools/web_search_tool.h"
#ifdef EDUSCHEDULE_HAS_SQLITE
#include "models/sqlite_task_repository.h"
#include "tools/ConflictCheckerTool.h"
#include "tools/ScheduleSolverTool.h"
#include "tools/memory_tool.h"
#endif
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

namespace edu_schedule {
namespace {
using Json = nlohmann::json;

// Proxy OOP kiểm soát đường gọi WebSearch gián tiếp từ ICSExporterTool qua ToolRegistry Policy.
class PolicyCheckedWebSearch final : public ITool {
public:
    explicit PolicyCheckedWebSearch(ToolRegistry& registry) : registry_(registry) {}
    std::string_view name() const noexcept override { return "web_search"; }
    std::string_view description() const noexcept override {
        return "Policy-checked web_search delegate for ICSExporterTool.";
    }
    ToolResult execute(std::string_view input) override {
        return registry_.execute("web_search", input);
    }
private:
    ToolRegistry& registry_;
};

// Adapter chỉ đổi JSON arguments thành input của CalculatorTool TASK-11.
class JsonCalculator final : public ITool {
public:
    std::string_view name() const noexcept override { return "calculator"; }
    std::string_view description() const noexcept override {
        return "Calculate arithmetic. Arguments: {\"expression\":\"15 + 17\"}. "
               "Use this tool for arithmetic instead of computing by yourself.";
    }
    std::string_view schema() const noexcept override {
        return R"({"type":"object","properties":{"expression":{"type":"string","description":"Arithmetic expression to evaluate"}},"required":["expression"]})";
    }
    ToolResult execute(std::string_view input) override {
        const auto value = Json::parse(input);
        if (!value.is_object() || value.size() != 1 || !value.contains("expression") ||
            !value["expression"].is_string()) return {false, "Expected a string expression."};
        return calculator_.execute(value["expression"].get<std::string>());
    }
private:
    CalculatorTool calculator_;
};

// Decorator OOP nhẹ: bổ sung JSON Schema cho các tool đã đăng ký ở CLI khi tool gốc
// dùng schema mặc định "{}", không sửa mã nguồn module của thành viên khác.
class SchemaAnnotatedTool final : public ITool {
public:
    SchemaAnnotatedTool(std::unique_ptr<ITool> inner, std::string schema_json)
        : inner_(std::move(inner)), schema_(std::move(schema_json)) {}
    std::string_view name() const noexcept override { return inner_->name(); }
    std::string_view description() const noexcept override { return inner_->description(); }
    std::string_view schema() const noexcept override {
        const auto base = inner_->schema();
        return (base.empty() || base == "{}") ? std::string_view(schema_) : base;
    }
    ToolResult execute(std::string_view input) override { return inner_->execute(input); }
private:
    std::unique_ptr<ITool> inner_;
    std::string schema_;
};

std::unique_ptr<ITool> with_schema(std::unique_ptr<ITool> tool, std::string schema_json) {
    return std::make_unique<SchemaAnnotatedTool>(std::move(tool), std::move(schema_json));
}

ToolCallingMode parse_tool_mode(std::string_view value) {
    if (value == "auto") return ToolCallingMode::Auto;
    if (value == "native") return ToolCallingMode::NativeTools;
    if (value == "json") return ToolCallingMode::JsonContent;
    throw std::invalid_argument("Tham so --tool-mode chi nhan: auto, native, json.");
}

long positive(const std::string& value) {
    std::size_t end = 0;
    const auto result = std::stol(value, &end);
    if (end != value.size() || result < 1 || result > 2147483647L) {
        throw std::invalid_argument("Can so nguyen duong: " + value);
    }
    return result;
}

struct DomainOptions {
    std::optional<std::filesystem::path> database;
    std::optional<std::filesystem::path> schedule;
    std::optional<std::string> planningEnd;
    std::optional<int> studyStartMinutes;
    std::optional<int> studyEndMinutes;
    std::optional<int> maxDailyStudyMinutes;

    bool schedulingRequested() const {
        return schedule.has_value() || planningEnd.has_value();
    }
};

#if defined(EDUSCHEDULE_HAS_SQLITE)
TimePoint utcTime(std::string_view text) {
    using namespace std::chrono;
    long long value = 0;
    const auto end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, value);
    if (ec != std::errc{} || ptr != end
        || value < ceil<seconds>(TimePoint::duration::min()).count()
        || value > floor<seconds>(TimePoint::duration::max()).count()) {
        throw std::invalid_argument("Expected a representable Unix UTC timestamp in seconds.");
    }
    return TimePoint{duration_cast<TimePoint::duration>(seconds{value})};
}

TimeSlot readTimeSlot(const Json& item) {
    const auto& start = item.at("start_utc_seconds");
    const auto& end = item.at("end_utc_seconds");
    if (!start.is_number_integer() || !end.is_number_integer()) {
        throw std::invalid_argument("Schedule timestamps must be integer UTC seconds.");
    }
    const TimeSlot slot{utcTime(start.dump()), utcTime(end.dump())};
    if (!slot.isValid()) {
        throw std::invalid_argument("Schedule slot start must precede end.");
    }
    return slot;
}

SessionStatus readSessionStatus(const std::string& status) {
    if (status == "Planned") return SessionStatus::Planned;
    if (status == "Completed") return SessionStatus::Completed;
    if (status == "Missed") return SessionStatus::Missed;
    if (status == "Cancelled") return SessionStatus::Cancelled;
    throw std::invalid_argument("Unknown study session status: " + status);
}

Schedule readCurrentSchedule(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open schedule: " + path.string());

    const auto input = Json::parse(file);
    const auto& events = input.at("fixed_events");
    const auto& sessions = input.at("study_sessions");
    if (!events.is_array() || !sessions.is_array()) {
        throw std::invalid_argument("Schedule needs fixed_events and study_sessions arrays.");
    }

    Schedule schedule;
    for (const auto& item : events) {
        schedule.fixedEvents.push_back({
            item.at("id").get<std::string>(), item.at("title").get<std::string>(),
            readTimeSlot(item)
        });
    }
    for (const auto& item : sessions) {
        schedule.studySessions.push_back({
            item.at("id").get<std::string>(), item.at("task_id").get<std::string>(),
            readTimeSlot(item), item.at("is_locked").get<bool>(),
            readSessionStatus(item.at("status").get<std::string>())
        });
    }
    return schedule;
}

struct ProposalExportGuard {
    std::shared_ptr<ScheduleProposalStore> store;
    std::shared_ptr<ConstraintValidator> validator;
    std::vector<Task> tasks;
    Schedule currentSchedule;
    TimePoint now{};
    bool conflictChecked = false;
};

// Wrapper OOP cho ICSExporterTool: chỉ cho phép xuất source=proposal khi đã có
// proposal khả thi, đã qua conflict_checker và hợp lệ theo ConstraintValidator.
class ValidatedIcsExporter final : public ITool {
public:
    ValidatedIcsExporter(std::filesystem::path defaultOutputPath,
                         std::shared_ptr<ITool> webSearchTool,
                         std::shared_ptr<ProposalExportGuard> guard,
                         std::shared_ptr<const ITaskRepository> repository)
        : workspace_(defaultOutputPath.parent_path()),
          guard_(std::move(guard)),
          exporter_(std::move(defaultOutputPath), std::move(webSearchTool),
                    guard_ ? guard_->store : nullptr, std::move(repository)) {}

    std::string_view name() const noexcept override { return exporter_.name(); }
    std::string_view description() const noexcept override { return exporter_.description(); }
    std::string_view schema() const noexcept override { return exporter_.schema(); }

    ToolResult execute(std::string_view input) override {
        auto payload = Json::parse(input, nullptr, false);
        std::string rewritten;
        std::string_view effective_input = input;
        if (!payload.is_discarded() && payload.is_object()) {
            // Neo đường dẫn tương đối của output_path vào trong workspace để không ghi ra CWD.
            if (payload.contains("output_path") && payload["output_path"].is_string()) {
                const std::string raw_path = payload["output_path"].get<std::string>();
                if (!raw_path.empty()) {
                    const std::filesystem::path p(raw_path);
                    if (p.is_relative() && !workspace_.empty()) {
                        const auto norm_ws = std::filesystem::weakly_canonical(workspace_);
                        const auto resolved = std::filesystem::weakly_canonical(workspace_ / p);
                        const auto rel = resolved.lexically_relative(norm_ws);
                        if (rel.empty() || rel.string().starts_with("..")) {
                            return {false, "Error: ICS output_path must remain inside workspace."};
                        }
                        payload["output_path"] = resolved.string();
                        rewritten = payload.dump();
                        effective_input = rewritten;
                    }
                }
            }
            const std::string source = payload.value("source", "");
            const bool hasEvents = payload.contains("events");
            const bool useProposal = (source == "proposal")
                || (!hasEvents && guard_ && guard_->store != nullptr);
            if (useProposal) {
                if (!guard_ || !guard_->store || !guard_->store->latestProposal.has_value()) {
                    return {false, "Error: No schedule proposal available to export."};
                }
                const SchedulingResult& proposal = *guard_->store->latestProposal;
                if (proposal.status == SchedulingStatus::Infeasible
                    || proposal.status == SchedulingStatus::NeedsConfirmation) {
                    return {false, "Error: Cannot export an infeasible or unconfirmed schedule proposal."};
                }
                if (!guard_->conflictChecked) {
                    return {false, "Error: Schedule proposal must pass conflict_checker before exporting to ICS."};
                }
                if (!guard_->validator) {
                    return {false, "Error: ConstraintValidator is unavailable to verify proposal before ICS export."};
                }
                const ValidationResult validation = guard_->validator->validateSchedule(
                    proposal.proposedSchedule, guard_->currentSchedule, guard_->tasks, guard_->now);
                if (!validation.isValid()) {
                    const std::string reason = validation.violations.empty()
                        ? "unknown constraint violation"
                        : validation.violations.front().message;
                    return {false, "Error: Schedule proposal failed constraint validation: " + reason};
                }
            }
        }
        return exporter_.execute(effective_input);
    }

private:
    std::filesystem::path workspace_;
    std::shared_ptr<ProposalExportGuard> guard_;
    ICSExporterTool exporter_;
};

void registerDomainTools(const DomainOptions& options,
                         const std::shared_ptr<ITaskRepository>& repo,
                         std::shared_ptr<ConstraintValidator>& validator,
                         std::optional<Scheduler>& scheduler,
                         std::shared_ptr<ProposalExportGuard>& proposalGuard,
                         ToolRegistry& registry) {
    const auto now = std::chrono::system_clock::now();
    const auto planningEnd = utcTime(*options.planningEnd);
    if (planningEnd <= now) {
        throw std::invalid_argument("--planning-end-utc-seconds must be after now.");
    }
    const auto currentSchedule = readCurrentSchedule(*options.schedule);
    const auto tasks = repo->findAll();

    DailyStudyWindow window;
    if (options.studyStartMinutes.has_value()) {
        window.start = std::chrono::minutes{*options.studyStartMinutes};
    }
    if (options.studyEndMinutes.has_value()) {
        window.end = std::chrono::minutes{*options.studyEndMinutes};
    }
    if (options.maxDailyStudyMinutes.has_value()) {
        window.maxDailyStudyMinutes = std::chrono::minutes{*options.maxDailyStudyMinutes};
    }
    validator = std::make_shared<ConstraintValidator>(window);
    const auto strategy = std::make_shared<UrgencySlackPriorityStrategy>();
    scheduler.emplace(validator, strategy);
    if (!proposalGuard) {
        proposalGuard = std::make_shared<ProposalExportGuard>();
    }
    if (!proposalGuard->store) {
        proposalGuard->store = std::make_shared<ScheduleProposalStore>();
    }
    proposalGuard->validator = validator;
    proposalGuard->tasks = tasks;
    proposalGuard->currentSchedule = currentSchedule;
    proposalGuard->now = now;
    proposalGuard->conflictChecked = false;

    if (!registry.hasTool("task_lookup")) {
        registry.registerTool(std::make_unique<TaskLookupTool>(repo));
    }
    registry.registerTool(with_schema(
        std::make_unique<ScheduleSolverTool>(
            *scheduler, tasks, currentSchedule, now, planningEnd, proposalGuard->store),
        R"({"type":"object","properties":{"operation":{"type":"string","enum":["preview","recovery_preview"]},"missed_session_id":{"type":"string"}}})"));
    registry.registerTool(with_schema(
        std::make_unique<ConflictCheckerTool>(
            *validator, tasks, currentSchedule, Schedule{}, now, proposalGuard->store),
        R"({"type":"object","properties":{}})"));
    registry.allowTool("task_lookup");
    registry.allowTool("schedule_solver");
    registry.allowTool("conflict_checker");
}
#endif

std::filesystem::path find_repo_path(const char* executable, const std::filesystem::path& relative,
                                     bool want_directory) {
    return find_repo_resource(executable, relative, want_directory,
                              std::filesystem::path(__FILE__).parent_path(),
                              RepoPathFallback::ExecutableDirectory);
}

std::filesystem::path find_skills_directory(const char* executable) {
    return find_repo_path(executable, "skills", true);
}

} // namespace

Json step_event_to_json(const StepEvent& event) {
    Json data = {{"step_index", event.step_index}, {"thought", event.thought},
        {"observation", event.observation}, {"duration_ms", event.duration_ms},
        {"is_loop_warning", event.is_loop_warning}, {"loop_message", event.loop_message},
        {"error_message", event.error_message}, {"decision", nullptr},
        {"tool_result", nullptr}, {"terminal_status", nullptr}, {"model_response", nullptr}};
    if (event.decision) {
        if (const auto* call = std::get_if<ToolCallAction>(&*event.decision)) {
            data["decision"] = {{"tool_name", call->tool_name}, {"arguments", call->arguments}};
        } else data["decision"] = {{"final_answer", std::get<FinalAnswerAction>(*event.decision).answer}};
    }
    if (event.tool_result) data["tool_result"] = {
        {"success", event.tool_result->success}, {"message", event.tool_result->message}};
    if (event.terminal_status) data["terminal_status"] = to_string(*event.terminal_status);
    if (event.model_response) {
        const auto& response = *event.model_response;
        data["model_response"] = {{"content", response.content}, {"model_used", response.model_used},
            {"truncated", response.truncated}, {"total_tokens", response.total_tokens},
            {"latency_ms", response.latency_ms}};
    }
    return data;
}
int run_agent_application(int argc, char* argv[]) {
    try {
        LLMConfig config;
        config.model_name.clear();
        config.temperature = 0.0f;
        config.think = false; // Qwen3 27B: xuất thẳng JSON decision, không tiêu tốn token cho thinking ẩn.
        bool has_explicit_url = false;
        bool has_explicit_timeout = false;
        std::string goal, output = "output/agent_result.json";
        std::filesystem::path skills_directory;
        std::filesystem::path workspace_directory;
        std::optional<std::string> web_search_endpoint;
        std::optional<ToolCallingMode> explicit_tool_mode;
        DomainOptions domain;
        std::vector<std::string> allow_tools;
        std::vector<std::string> deny_tools;
        std::unordered_map<std::string, std::filesystem::path> allow_programs;
        int max_steps = 8;
        for (int i = 2; i < argc; ++i) {
            const std::string option = argv[i];
            if (option == "--help") {
                std::cout << "ai_agent --agent --model MODEL --goal TEXT [--url URL] "
                             "[--max-steps 8] [--output output/agent_result.json]\n"
                             "Options: --temperature --max-tokens --timeout-ms --connect-timeout-ms "
                             "--tool-mode auto|native|json --insecure --skills-dir --workspace --db "
                             "--web-search-endpoint URL --allow-tool NAME --deny-tool NAME "
                             "--allow-program ALIAS=PATH --study-start-minute N --study-end-minute N "
                             "--max-daily-study-minutes N\n"
                             "Domain tools (all three options required for R10 scheduling, SQLite build): "
                             "--db PATH --schedule PATH --planning-end-utc-seconds N\n"
                             "Env: EDUSCHEDULE_BACKEND, EDUSCHEDULE_API_BASE_URL, "
                             "EDUSCHEDULE_API_USERNAME, EDUSCHEDULE_API_PASSWORD, "
                             "EDUSCHEDULE_MODEL (or MODEL), EDUSCHEDULE_TOOL_MODE, "
                             "EDUSCHEDULE_WEB_SEARCH_URL, EDUSCHEDULE_REPO_ROOT\n";
                return 0;
            }
            if (option == "--insecure" || option == "--no-verify-ssl") {
                config.verify_ssl = false;
                continue;
            }
            if (i + 1 == argc) throw std::invalid_argument("Thieu gia tri cho " + option);
            const std::string value = argv[++i];
            if (option == "--model") config.model_name = value;
            else if (option == "--url") { config.base_url = value; has_explicit_url = true; }
            else if (option == "--goal") goal = value;
            else if (option == "--output") output = value;
            else if (option == "--tool-mode") explicit_tool_mode = parse_tool_mode(value);
            else if (option == "--skills-dir") skills_directory = value;
            else if (option == "--workspace") workspace_directory = value;
            else if (option == "--web-search-endpoint") web_search_endpoint = value;
            else if (option == "--db") domain.database = std::filesystem::path(value);
            else if (option == "--schedule") domain.schedule = std::filesystem::path(value);
            else if (option == "--planning-end-utc-seconds") domain.planningEnd = value;
            else if (option == "--study-start-minute") domain.studyStartMinutes = static_cast<int>(positive(value));
            else if (option == "--study-end-minute") domain.studyEndMinutes = static_cast<int>(positive(value));
            else if (option == "--max-daily-study-minutes") domain.maxDailyStudyMinutes = static_cast<int>(positive(value));
            else if (option == "--allow-program") {
                const auto eq = value.find('=');
                if (eq == std::string::npos || eq == 0 || eq + 1 >= value.size()) {
                    throw std::invalid_argument("--allow-program yeu cau dinh dang ALIAS=PATH");
                }
                allow_programs.insert_or_assign(value.substr(0, eq), std::filesystem::path(value.substr(eq + 1)));
            }
            else if (option == "--allow-tool") allow_tools.push_back(value);
            else if (option == "--deny-tool") deny_tools.push_back(value);
            else if (option == "--max-steps") max_steps = static_cast<int>(positive(value));
            else if (option == "--max-tokens") config.max_tokens = static_cast<int>(positive(value));
            else if (option == "--timeout-ms") { config.timeout_ms = positive(value); has_explicit_timeout = true; }
            else if (option == "--connect-timeout-ms") config.connect_timeout_ms = positive(value);
            else if (option == "--temperature") {
                std::size_t end = 0;
                const auto temperature = std::stod(value, &end);
                if (end != value.size() || !std::isfinite(temperature) || temperature < 0 || temperature > 2) {
                    throw std::invalid_argument("temperature: tu 0 den 2.");
                }
                config.temperature = static_cast<float>(temperature);
            } else throw std::invalid_argument("Tham so khong hop le: " + option);
        }
        apply_env_config(config, has_explicit_url, has_explicit_timeout);
        apply_env_model(config.model_name);
        if (config.model_name.find_first_not_of(" \t\r\n") == std::string::npos ||
            goal.find_first_not_of(" \t\r\n") == std::string::npos) {
            throw std::invalid_argument("Can --model (hoac EDUSCHEDULE_MODEL) va --goal.");
        }
        const bool domain_scheduling = domain.schedulingRequested();
        if (domain_scheduling && (!domain.database || !domain.schedule || !domain.planningEnd)) {
            throw std::invalid_argument(
                "Supply --db, --schedule and --planning-end-utc-seconds together.");
        }
        const auto workspace = workspace_directory.empty()
            ? std::filesystem::current_path() : workspace_directory;
        auto sandbox = std::make_shared<SandboxEnvironment>(workspace);
        sandbox->setup();
#if defined(EDUSCHEDULE_HAS_SQLITE)
        // Registry sở hữu các tool mượn Scheduler/Validator/ProposalStore. Khai báo trước để hủy Registry trước.
        std::shared_ptr<ConstraintValidator> validator;
        std::optional<Scheduler> scheduler;
        std::shared_ptr<ProposalExportGuard> proposalGuard;
        if (domain_scheduling) {
            proposalGuard = std::make_shared<ProposalExportGuard>();
            proposalGuard->store = std::make_shared<ScheduleProposalStore>();
        }
#endif
        std::shared_ptr<ITaskRepository> repository;
        if (domain.database) {
#if defined(EDUSCHEDULE_HAS_SQLITE)
            if (domain_scheduling
                && (!std::filesystem::is_regular_file(*domain.database)
                    || std::filesystem::file_size(*domain.database) == 0)) {
                throw std::invalid_argument("--db must point to an existing nonempty SQLite file.");
            }
            repository = std::make_shared<SqliteTaskRepository>(*domain.database);
#else
            throw std::runtime_error(domain_scheduling
                ? "Domain tools require a build with SQLite3."
                : "Ban build nay khong ho tro SQLite3 cho --db.");
#endif
        } else {
            repository = std::make_shared<InMemoryTaskRepository>();
        }
        const auto mock_search = find_repo_path(argv[0], std::filesystem::path("assets") / "mock_web_search.json", false);
        std::string search_url = "https://api.duckduckgo.com/";
        if (web_search_endpoint.has_value()) {
            search_url = (*web_search_endpoint == "offline") ? std::string{} : *web_search_endpoint;
        } else if (const char* env_ws = std::getenv("EDUSCHEDULE_WEB_SEARCH_URL"); env_ws && *env_ws) {
            const std::string val(env_ws);
            search_url = (val == "offline") ? std::string{} : val;
        }
        ToolRegistry registry;
        auto web_search_for_ics = std::make_shared<PolicyCheckedWebSearch>(registry);
        registry.setTaskRepository(repository);
        registry.registerTool(std::make_unique<JsonCalculator>());
        registry.registerTool(with_schema(std::make_unique<ReadFileTool>(workspace),
            R"({"type":"object","properties":{"path":{"type":"string","description":"Relative file path inside workspace"}},"required":["path"]})"));
        registry.registerTool(with_schema(std::make_unique<WriteFileTool>(workspace),
            R"({"type":"object","properties":{"path":{"type":"string","description":"Relative file path inside workspace"},"content":{"type":"string","description":"Text content to write"},"append":{"type":"boolean"}},"required":["path","content"]})"));
        registry.registerTool(with_schema(std::make_unique<ExecTool>(sandbox, allow_programs),
            R"({"type":"object","properties":{"command":{"type":"string","enum":["workspace_info","list_files","run"]},"program":{"type":"string"},"args":{"type":"array","items":{"type":"string"}},"cwd":{"type":"string"},"timeout_ms":{"type":"integer"}},"required":["command"]})"));
        registry.registerTool(std::make_unique<WebSearchTool>(mock_search, search_url));
        registry.registerTool(std::make_unique<TaskLookupTool>(repository));
        registry.registerTool(std::make_unique<TaskManagementTool>(repository));
        registry.registerTool(with_schema(std::make_unique<TaskDecomposerTool>(repository, sandbox),
            R"({"type":"object","properties":{"task_id":{"type":"string"},"title":{"type":"string"},"course_id":{"type":"string"},"estimated_minutes":{"type":"integer"}},"required":["task_id"]})"));
#if defined(EDUSCHEDULE_HAS_SQLITE)
        registry.registerTool(with_schema(std::make_unique<ValidatedIcsExporter>(
            workspace / "schedule_output.ics", web_search_for_ics, proposalGuard, repository),
            R"({"type":"object","properties":{"output_path":{"type":"string"},"source":{"type":"string","enum":["proposal","events"]},"search_query":{"type":"string"}}})"));
        if (domain.database) {
            registry.registerTool(with_schema(std::make_unique<MemorySaveTool>(*domain.database),
                R"({"type":"object","properties":{"content":{"type":"string","description":"Note or preference to remember"},"memory_id":{"type":"string"},"source_type":{"type":"string"},"source_id":{"type":"string"}},"required":["content"]})"));
            registry.registerTool(with_schema(std::make_unique<MemorySearchTool>(*domain.database),
                R"({"type":"object","properties":{"query":{"type":"string","description":"Keyword to search saved memories"},"limit":{"type":"integer"}},"required":["query"]})"));
        }
        if (domain_scheduling) {
            registerDomainTools(domain, repository, validator, scheduler, proposalGuard, registry);
            registry.setExecutionHook(
                [proposalGuard](std::string_view toolName, std::string_view,
                                const ToolResult& toolResult, long long) {
                    if (toolName == "schedule_solver") {
                        proposalGuard->conflictChecked = false;
                    } else if (toolName == "conflict_checker") {
                        proposalGuard->conflictChecked = toolResult.success;
                    }
                });
        }
#else
        registry.registerTool(std::make_unique<ICSExporterTool>(
            workspace / "schedule_output.ics", web_search_for_ics, nullptr, repository));
#endif
        // Default-Deny của ToolRegistry: giữ calculator bật mặc định để tương thích CLI/test cũ.
        registry.allowTool("calculator");
        for (const auto& name : allow_tools) {
            if (!registry.hasTool(name)) {
                throw std::invalid_argument("Tool khong ton tai de allow: " + name);
            }
            registry.allowTool(name);
        }
        for (const auto& name : deny_tools) {
            if (!registry.hasTool(name)) {
                throw std::invalid_argument("Tool khong ton tai de deny: " + name);
            }
            registry.denyTool(name);
        }
        CurlGlobalGuard guard;
        std::shared_ptr<LLMClient> client;
        if (auto created = create_llm_client(config)) {
            client = std::move(*created);
        } else if (config.backend != "local_ollama" &&
                   config.backend != "kaggle_remote" &&
                   config.backend != "ollama") {
            throw std::invalid_argument(created.error().message);
        } else {
            // Giữ hợp đồng CLI hiện hữu cho lỗi cấu hình request (vd --insecure với kaggle_remote):
            // đi qua đường báo lỗi AgentLoop (status=llm_error, exit 2, có JSON output).
            client = std::make_shared<OllamaClient>(config);
        }
        const SkillLoader skills(skills_directory.empty()
            ? find_skills_directory(argv[0]) : skills_directory);
        // Khai báo events trước agent để lambda capture không bao giờ bị dangling khi unwind.
        ToolCallingMode selected_tool_mode =
            (config.backend == "kaggle_remote") ? ToolCallingMode::Auto : ToolCallingMode::JsonContent;
        if (explicit_tool_mode.has_value()) {
            selected_tool_mode = *explicit_tool_mode;
        } else if (const char* env_tm = std::getenv("EDUSCHEDULE_TOOL_MODE"); env_tm && *env_tm) {
            selected_tool_mode = parse_tool_mode(env_tm);
        }
        Json events = Json::array();
        AgentLoop agent(client, max_steps);
        agent.setToolCallingMode(selected_tool_mode);
        agent.setStrictJsonProtocol(true);
        agent.setMaxFormatRepairs(1);
        agent.setToolRegistry(registry);
        agent.setSkillLoader(skills); // skills sống đến sau khi agent bị hủy.
        agent.setStepHook([&events](const StepEvent& event) { events.push_back(step_event_to_json(event)); });
        agent.run(goal);
        agent.setStepHook({});
        const auto& result = agent.lastResult();
        Json history = Json::array();
        for (const auto& message : agent.history()) {
            Json hmsg = {{"role", message.role}, {"content", message.content}};
            if (!message.tool_calls.empty()) {
                Json hcalls = Json::array();
                for (const auto& tc : message.tool_calls) {
                    hcalls.push_back({{"id", tc.id}, {"name", tc.name}, {"arguments", tc.arguments}});
                }
                hmsg["tool_calls"] = std::move(hcalls);
            }
            if (!message.tool_call_id.empty()) hmsg["tool_call_id"] = message.tool_call_id;
            if (!message.tool_name.empty()) hmsg["tool_name"] = message.tool_name;
            history.push_back(std::move(hmsg));
        }
        Json data = {{"task", domain_scheduling ? "R10" : "TASK-025"}, {"source", "ollama"},
            {"backend", config.backend},
            {"tool_calling_mode", to_string(agent.activeToolCallingMode())},
            {"model_requested", config.model_name}, {"status", to_string(result.status)},
            {"success", result.success()}, {"answer", result.answer}, {"steps", result.steps},
            {"tool_calls", result.tool_calls}, {"allowed_tools", registry.listAllowedTools()},
            {"events", events}, {"history", history}};
        const std::string serialized = data.dump(2) + '\n';
        const std::filesystem::path path(output);
        if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
        std::ofstream file(path, std::ios::binary);
        if (!file) throw std::runtime_error("Khong tao duoc file: " + output);
        file << serialized;
        file.close();
        if (!file) throw std::runtime_error("Khong ghi duoc file: " + output);
        std::cout << serialized;
        return result.success() ? 0 : 2;
    } catch (const std::exception& error) {
        std::cerr << "Loi Agent: " << error.what() << '\n';
        return 1;
    }
}
} // namespace edu_schedule
