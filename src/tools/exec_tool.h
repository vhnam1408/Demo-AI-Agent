#pragma once

#include "../agent/Tool.h"
#include "../harness/environment.h"

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

namespace edu_schedule {

struct ExecLimits {
    std::chrono::milliseconds timeout{5000};
    std::size_t maxOutputBytes{64 * 1024};
};

// ExecTool hỗ trợ allowlist thao tác sandbox nội bộ (workspace_info, list_files)
// và thực thi subprocess trực tiếp cho chương trình nằm trong allowlist (KHÔNG qua shell).
// Input JSON:
//   {"command":"workspace_info"}
//   {"command":"list_files","path":"."}
//   {"command":"run","program":"<alias>","args":["..."],"cwd":".","timeout_ms":2000}
class ExecTool final : public ITool {
public:
    explicit ExecTool(
        std::shared_ptr<const IEnvironment> environment,
        std::unordered_map<std::string, std::filesystem::path> allowedPrograms = {},
        ExecLimits limits = {});

    void allowProgram(std::string alias, std::filesystem::path executablePath);
    [[nodiscard]] bool isProgramAllowed(std::string_view alias) const;

    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] std::string_view description() const noexcept override;
    [[nodiscard]] std::string_view schema() const noexcept override;
    [[nodiscard]] ToolResult execute(std::string_view input) override;

private:
    std::shared_ptr<const IEnvironment> environment_;
    std::unordered_map<std::string, std::filesystem::path> allowedPrograms_;
    ExecLimits limits_;
};

} // namespace edu_schedule
