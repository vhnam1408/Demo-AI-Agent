# FINAL REMEDIATION REPORT — PHASE 1 (SOURCE CODE RELEASE CANDIDATE)

- **Dự án:** EduSchedule-Agent (OOP Project 2026 — HCMUS)
- **Ngày hoàn tất Phase 1:** 2026-12-15
- **Nhánh Git:** `feature/r06-latest-integration` (HEAD `fa65006`, không commit/push/reset theo quy định)
- **Trình biên dịch xác minh:**
  - Windows MSYS2 UCRT64: `g++ 16.1.0`, `CMake 3.31+`, `Ninja`, `libcurl 8.20.0`, `SQLite3`, `Python 3.14.5`
  - WSL Ubuntu 24.04 (Sanitizers & POSIX): `g++ 13.3.0`, `-fsanitize=address,undefined` (`ASan + UBSan + LSan`), `-Wall -Wextra`
- **Phạm vi:** Triển khai và kiểm chứng toàn bộ các hạng mục mã nguồn bắt buộc từ `PROJECT_AUDIT_REPORT_V2.md` (`REM-101`, `REM-103`, `REM-201`, `REM-202`, `REM-203`, `REM-204`, `REM-301`, `REM-501`, `REM-502`, `REM-503`, `REM-601`, `REM-603`). Không triển khai Bonus, không sửa notebook Kaggle, không thay đổi `AGENTS.md`.

---

## 1. Executive Summary

Toàn bộ các blocker kỹ thuật trong mã nguồn từ đợt kiểm toán V2 đã được khắc phục và xác minh bằng clean out-of-tree build và kiểm thử tự động:

- **Root CMake (`BUILD_TESTING=ON` & `OFF`):** Khôi phục hoàn chỉnh 5 file test thiếu (`REM-101`), vá lỗi thiếu liên kết `ws2_32` cho `web_search_tool_test` trên Windows, tách thư viện dùng chung `eduschedule_tools`.
- **Clean Build & Full Regression:**
  - Windows **Release `BUILD_TESTING=ON`**: **33/33 CTest PASS (100%)**.
  - Windows **Debug `BUILD_TESTING=ON`**: **33/33 CTest PASS (100%)**.
  - Windows **Release `BUILD_TESTING=OFF`**: **66/66 targets build PASS (0 lỗi)**.
  - Standalone **`tests/r06/regression`**: **13/13 CTest PASS (100%)**.
  - Standalone **`tests/core03`**: **PASS (100%)**.
  - Standalone **`tests/deadline_extractor`** (Release, `REM-103`): **4/4 CTest PASS (100%)**.
  - **`benchmark/r13/verify_r13.py --mode mock`**: **2/2 PASS** (`BM-H01` 2/2, `BM-H02` 2/2).
  - **WSL Linux `ASan + UBSan + LSan` (`-Wall -Wextra`)**: **7/7 binary PASS** (`0` cảnh báo, `0` lỗi sanitizer, `0` rò rỉ bộ nhớ — bao gồm cả đường chạy POSIX `fork/execv/poll` của `ExecTool` và SQLite `MemorySearchTool`).
  - **`git diff --check`**: `exit 0` (không còn lỗi khoảng trắng thừa hay xung đột).
- **Trạng thái nguồn:** **Đạt Release Candidate (RC1)** về mặt mã nguồn và sẵn sàng bước sang **Phase 2** (chạy live benchmark chính thức 10 task trên Kaggle Qwen4, hoàn thiện 4 UML, `README.md`, báo cáo PDF và video demo).

---

## 2. Baseline Before Implementation

Trước Phase 1 (theo `docs/PROJECT_AUDIT_REPORT_V2.md`):

| Chỉ số | Trước Phase 1 |
|---|---|
| Điểm Rubric ước lượng | **71.75 / 100** (`A: 21.5`, `B: 20.0`, `C: 22.25`, `D: 5.5`, `E: 2.5`) |
| Root `BUILD_TESTING=ON` | **FAIL (`exit 1`)** — thiếu 5 file test tại `CMakeLists.txt:330-399` |
| `ExecTool` | Chỉ mô phỏng `workspace_info` & `list_files`, chưa chạy subprocess |
| `FileTool` / `SkillLoader` | Kiểm tra containment bằng `starts_with` (lỗ hổng sibling-prefix); `adaptive_recovery.md` sai schema (`"action": "preview_recovery"`) |
| `MemorySearchTool` | `LIKE '%raw_query%'` làm `AGENT-02` bị `PARTIAL` |
| `IcsExporter` | Thiếu RFC 5545 §3.1 line folding `<= 75` octets |
| `FunctionalEvaluator` | Nguy cơ false positive (`hasSuccessfulToolCall || !finalAnswer.empty()`) |
| `benchmark/run_eval.cpp` | Khóa `--mode ollama`, hardcode `KeywordEvaluator` & `FakeLookupTool` |
| `benchmark/tasks.json` | Chỉ có 2 task mẫu (`BM-S01`, `BM-S02`) |
| `Scheduler` / `ConstraintValidator` | Chưa có giới hạn `maxDailyStudyMinutes` |

---

## 3. Tasks Completed

| Task | Owner | Before | After | Evidence | Test Result | Remaining Issue |
|---|---|---|---|---|---|---|
| **REM-101** Root Build Recovery | Anh | FAIL (`exit 1`) | **VERIFIED PASS** | 5 file test thực chất trong `tests/` + vá `ws2_32` cho `web_search_tool_test` | 33/33 Release & Debug CTest PASS | Không |
| **REM-103** Build Quality (`deadline_extractor`) | Nam | Hardcoded `-Werror` lỗi Release GCC 16 | **VERIFIED PASS** | `tests/deadline_extractor/CMakeLists.txt` dùng `option(EDUSCHEDULE_WARNINGS_AS_ERRORS OFF)` + giữ `-Wall -Wextra -Wpedantic` | 4/4 Release CTest PASS | Không |
| **REM-201** `ExecTool` Subprocess | Anh | Chỉ `workspace_info`/`list_files` | **VERIFIED PASS** | `src/tools/exec_tool.{h,cpp}`: Win32 `CreateProcessW` & POSIX `fork/execv/poll`, allowlist, no-shell, timeout, stdout/stderr, output cap, UTF-8 | `task18_exec_dag` PASS (Win32 + WSL POSIX ASan/UBSan/LSan) | Không |
| **REM-202** `FileTool` & `SkillLoader` & Skill | Anh | `starts_with` + JSON skill sai | **VERIFIED PASS** | `src/tools/file_tool.cpp`, `src/agent/SkillLoader.cpp` dùng `weakly_canonical` + `lexically_relative` + UTF-8; `skills/adaptive_recovery.md` sửa `"operation": "recovery_preview"` | `task30` & `core02` PASS (Win32 + WSL ASan) | Không |
| **REM-203** RFC 5545 ICS Compliance | Ân | Thiếu line folding 75 octets | **VERIFIED PASS** | `IcsExporter::foldLine()` (`<= 75` octets, không cắt UTF-8) + workspace check trong `ics_exporter_tool.cpp` | `trajectory_ics`, `ics_exporter_tool`, `r11` PASS | Không |
| **REM-204** `MemorySearchTool` Retrieval | Ân | `LIKE '%raw_query%'` (`AGENT-02` PARTIAL) | **VERIFIED PASS** | `src/tools/memory_tool.cpp`: ranked keyword retrieval + ASCII/VN NFC case-folding + bigram bonus + prepared statements + monotonic ID | `memory_tool` PASS (13 cases + AGENT-02 + WSL ASan) | Live re-run `AGENT-02` trên Kaggle thuộc Phase 2 |
| **REM-301** `FunctionalEvaluator` & Strategy | Ân | False positive + chưa có factory | **VERIFIED PASS** | `src/harness/evaluator.h`: `FunctionalCriteria`, `FunctionalEvaluator`, `createEvaluator()`, `DispatchingEvaluator`, negative tests | `harness_contract` PASS (positive & negative cases) | Không |
| **REM-501** Trajectory Quality | Nam / Ân | Thiếu `stop_reason`, `error_classification`, `thought` chi tiết | **VERIFIED PASS** | `src/harness/trajectory.{h,cpp}` & `harness_runner.h`: ghi `stop_reason`, `error_classification`, `thought` công khai (hoặc `null`), giữ nguyên tương thích `StepEvent` | `harness_contract`, `agent_foundation`, `r06_regression` 13/13 PASS | Không |
| **REM-502** Live Harness Integration | Ân & Nam | `--mode ollama` bị khóa | **VERIFIED PASS** | `CMakeLists.txt` (`eduschedule_tools`), `benchmark/run_eval.cpp` nối `create_llm_client`, `ToolRegistry` production, `SkillLoader`, `ToolCallingMode::Auto`, `DispatchingEvaluator`, no-fallback | `run_eval_offline` & `run_eval_cli` (gồm local HTTP `/api/show` + `/api/chat` native tools + closed port exit 2) PASS | Chạy live Kaggle Qwen4 trên đủ 10 task thuộc Phase 2 (`REM-602`) |
| **REM-503** `maxDailyStudyMinutes` | Huy | Chưa hỗ trợ | **VERIFIED PASS** | `DailyStudyWindow::maxDailyStudyMinutes` (`std::optional`, default `nullopt`), `ConstraintViolationCode::DailyStudyLimitExceeded`, enforce trong `ConstraintValidator` & `Scheduler` | `scheduler` (8 test cases mới), `constraint_validator`, `recovery` PASS | Không |
| **REM-601** 10-Task Official Benchmark | Ân / Nhóm | Chỉ 2 task fake | **VERIFIED PASS** | `benchmark/tasks.json` (schema 2.0): 4 Easy, 4 Medium, 2 Hard (`BM-S01..04`, `BM-M01..04`, `BM-H01..02`), 99 tiêu chí tất định | `run_eval_offline` 10/10 PASS (99/99 checks) & `run_eval_cli` PASS | Chạy live trên Kaggle Qwen4 thuộc Phase 2 (`REM-602`) |
| **REM-603** Full Clean Regression | Toàn nhóm | Chưa chạy được root CTest | **VERIFIED PASS** | Debug + Release `BUILD_TESTING=ON/OFF` + `r06/regression` + `core03` + `deadline_extractor` + `r13` + WSL ASan/UBSan/LSan | **100% PASS** mọi bộ kiểm thử | Không |

---

## 4. Source Code Changes

### 4.1. File mới được tạo (5 file test khôi phục cho `REM-101`)
1. `tests/task18_exec_dag_test.cpp` — Kiểm thử `DependencyDAG` + 10 kịch bản subprocess thực của `ExecTool` (tích hợp `--helper-*` tự chứa, không gọi shell hay binary ngoài).
2. `tests/task22_decomposer_bootstrapper_test.cpp` — Kiểm thử `WorkspaceBootstrapper`, `TaskDecomposer` (4 pattern + DAG + repository) và `TaskDecomposerTool`.
3. `tests/task26_tool_registry_repository_test.cpp` — Kiểm thử `ToolRegistry` (Default-Deny, allow/deny, duplicate guard), `InMemoryTaskRepository`, `TaskManagementTool` và `TaskLookupTool`.
4. `tests/task30_file_repo_scheduler_integration_test.cpp` — Kiểm thử tích hợp `WriteFileTool`/`ReadFileTool` (gồm sibling-prefix bypass & tên file UTF-8) → `TaskRepository` → `ScheduleSolverTool` → `ConflictCheckerTool`.
5. `tests/core02_skill_loader_registry_test.cpp` — Kiểm thử `SkillLoader` (tải đủ 4 skill thật, đối chiếu schema `adaptive_recovery.md`, chặn traversal/non-`.md`/sibling-prefix) và bảo chứng skill không vượt quyền `ToolRegistry`.

### 4.2. File mã nguồn & cấu hình đã cập nhật trong Phase 1
- `CMakeLists.txt` — Tách thư viện dùng chung `eduschedule_tools`, nối `ai_agent` và `run_eval`, bổ sung `ws2_32` cho `web_search_tool_test` trên `WIN32`, đặt `WORKING_DIRECTORY` cho `run_eval_offline`.
- `tests/deadline_extractor/CMakeLists.txt` — Chuẩn hóa `EDUSCHEDULE_WARNINGS_AS_ERRORS` (`OFF` mặc định), giữ `-Wall -Wextra -Wpedantic` (MSVC `/W4 /utf-8`).
- `src/tools/exec_tool.h`, `src/tools/exec_tool.cpp` — Thực thi subprocess allowlisted đa nền tảng (Win32 `CreateProcessW` / POSIX `fork+execv+poll`), RAII handles/FDs, timeout + kill/reap, giới hạn output, tách stdout/stderr, UTF-8.
- `src/tools/file_tool.cpp`, `src/agent/SkillLoader.cpp` — Thay `starts_with` bằng kiểm tra containment theo thành phần `weakly_canonical` + `lexically_relative` + chuyển đổi đường dẫn UTF-8 (`u8string_view`).
- `skills/adaptive_recovery.md` — Đồng bộ ví dụ JSON sang `"operation": "recovery_preview"` đúng hợp đồng `ScheduleSolverTool`.
- `src/tools/memory_tool.cpp` — Nâng cấp `MemorySearchTool` sang tìm kiếm từ khóa có xếp hạng (exact/substring/multi-keyword/bigram/stopword-filter/ASCII+VN NFC case-folding/tie-breaking tất định) và chống trùng `memory_id` bằng bộ đếm nguyên tử.
- `src/harness/trajectory.h`, `src/harness/trajectory.cpp`, `src/tools/ics_exporter_tool.cpp` — Bổ sung `IcsExporter::foldLine()` (RFC 5545 `<= 75` octets, an toàn ranh giới UTF-8), kiểm tra workspace boundary cho `output_path`, bổ sung `stop_reason` và `error_classification` trong `Trajectory`, chuyển `thought` rỗng sang `null`.
- `src/harness/evaluator.h`, `src/harness/harness_runner.h` — Viết lại `FunctionalEvaluator` tất định, bổ sung `createEvaluator()` & `DispatchingEvaluator`, làm giàu `Step::thought` công khai trong `HarnessRunner::toStep()` (bảo toàn 100% tương thích `StepEvent` của `AgentLoop`).
- `src/scheduler/constraint_validator.h`, `src/scheduler/constraint_validator.cpp`, `src/scheduler/scheduler.cpp` — Bổ sung `DailyStudyWindow::maxDailyStudyMinutes` và `ConstraintViolationCode::DailyStudyLimitExceeded`, thực thi trong cả `createProposal()` và `createRecoveryProposal()`, dọn 3 dấu cách thừa để `git diff --check` thoát `0`.
- `benchmark/run_eval.cpp`, `benchmark/tasks.json`, `tests/run_eval_cli_test.py` — Mở khóa `--mode ollama` qua `create_llm_client(config)`, tích hợp `ToolRegistry` production + `SkillLoader` + `DispatchingEvaluator`, xây dựng bộ 10 benchmark chính thức (4/4/2), cập nhật kiểm thử CLI bao gồm mock HTTP `/api/show` + `/api/chat` và kiểm chứng no-fallback.
- `tests/harness_contract_test.cpp`, `tests/memory_tool_test.cpp`, `tests/trajectory_ics_test.cpp`, `tests/scheduler_test.cpp` — Bổ sung regression test cho toàn bộ thay đổi trên.

---

## 5. Root CMake Recovery (`REM-101` & `REM-103`)

- **Nguyên nhân trước đây:** `CMakeLists.txt:330-399` khai báo 5 target kiểm thử nhưng 5 tệp nguồn `.cpp` chưa từng tồn tại trong lịch sử Git; ngoài ra `web_search_tool_test` thiếu liên kết `ws2_32` trên Windows và `tests/deadline_extractor/CMakeLists.txt` bật cứng `-Werror` gây vỡ Release GCC 16 (`<regex>`/`shared_ptr` warning từ libstdc++).
- **Kết quả sau khắc phục:**
  - `cmake -S . -B <dir> -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON` → **Configure & Generate PASS, 277/277 build PASS, 33/33 CTest PASS**.
  - `cmake -S . -B <dir> -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON` → **Configure & Generate PASS, 277/277 build PASS, 33/33 CTest PASS**.
  - `cmake -S . -B <dir> -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF` → **Configure & Generate PASS, 66/66 build PASS**.
  - `tests/deadline_extractor` (Release) → **4/4 CTest PASS** với `-Wall -Wextra -Wpedantic` (và tùy chọn `-DEDUSCHEDULE_WARNINGS_AS_ERRORS=ON` cho chế độ nghiêm ngặt).

---

## 6. Tool Functionality (`REM-201`, `REM-202`, `REM-203`)

- **`ExecTool` (`src/tools/exec_tool.{h,cpp}`):**
  - Chính sách **Default-Deny**, chỉ chạy bên trong `SandboxEnvironment` (`isSandbox() == true`).
  - Giữ tương thích ngược `workspace_info` và `list_files`.
  - Hỗ trợ thực thi chương trình nằm trong allowlist (`{"command":"run","program":"<alias>","args":[...],"cwd":".","timeout_ms":...}`) **không qua shell** (`CreateProcessW` trên Windows, `fork` + `chdir` + `execv` + `poll` trên POSIX).
  - Kiểm chứng đủ 10 kịch bản trong `task18_exec_dag_test` (Win32 & POSIX ASan/UBSan/LSan): allowed command, denied command, invalid args, nonexistent executable, nonzero exit code (`7`), stdout/stderr capture, timeout (`200ms` ngắt sleep `2500ms`), Vietnamese UTF-8 (`"Lịch học OOP — Học kỳ 2026!"`), output cap (`256` bytes + `truncated=true`), và sandbox `cwd` restriction (kể cả chặn sibling-prefix `ws_evil`).
- **`FileTool` & `SkillLoader` (`src/tools/file_tool.cpp`, `src/agent/SkillLoader.cpp`):**
  - Áp dụng `weakly_canonical` + `lexically_relative` kiểm tra từng thành phần đường dẫn, chặn triệt để tấn công sibling-prefix (`workspace` vs `workspace_evil`, `skills` vs `skills_evil`), traversal `..`, đường dẫn tuyệt đối/ổ đĩa và symlink thoát thư mục.
  - Hỗ trợ đường dẫn UTF-8 tiếng Việt (`ghi_chú_học_tập.txt`) qua `std::u8string_view`.
  - `skills/adaptive_recovery.md` đã đồng bộ đúng `"operation": "recovery_preview"`.
- **`IcsExporter` & `ICSExporterTool` (`src/harness/trajectory.cpp`, `src/tools/ics_exporter_tool.cpp`):**
  - `IcsExporter::foldLine()` tuân thủ RFC 5545 §3.1 (`<= 75` octets/dòng, nối bằng `\r\n `, tuyệt đối không cắt giữa byte nối tiếp UTF-8 `10xxxxxx`, ưu tiên ngắt sau `\\n` hoặc khoảng trắng để không làm gãy URL).
  - `ICSExporterTool` áp dụng kiểm tra workspace containment bằng `lexically_relative`.

---

## 7. Memory Retrieval (`REM-204`)

- Giữ nguyên hoàn toàn schema 5 bảng SQLite (`courses`, `tasks`, `task_dependencies`, `memories`, `memory_embeddings`) và `sqlite3_prepare_v2`.
- Xếp hạng tất định theo độ liên quan: Exact match (`+100`) > Normalized substring (`+50`) > Multi-keyword coverage + exact word + partial + adjacent bigram bonus, lọc stopword nhiễu để truy vấn không liên quan trả `0` kết quả.
- Hỗ trợ trung thực case-folding cho **ASCII và bộ chữ hoa tiếng Việt UTF-8 NFC** (không giả mạo full ICU Unicode).
- Tái hiện và xác minh **AGENT-02** PASS trên SQLite thật (`"Tôi thường học hiệu quả nhất từ 19 giờ đến 21 giờ."` được truy hồi top-1 với truy vấn `"khung giờ học hiệu quả"`, `"HỌC HIỆU QUẢ?!"` và sau khi khởi tạo lại instance `MemorySearchTool`).

---

## 8. FunctionalEvaluator (`REM-301`)

- Loại bỏ hoàn toàn điều kiện false positive `hasSuccessfulToolCall || !finalAnswer.empty()`.
- Nếu task `functional` không khai báo bất kỳ tiêu chí kiểm chứng tất định nào → tự động trả `passed = false` (`Missing deterministic functional criteria`).
- Kiểm chứng thực tế:
  1. Danh sách `required_tools` (có phân biệt `allowed_failed_tools` cho kịch bản `Infeasible`).
  2. `tool_result_checks` (`must_succeed`, `must_contain`, `json_fields_equals`).
  3. `expected_numeric_value` (đối chiếu cả `final_answer` lẫn kết quả thực từ `calculator`).
  4. `expected_files` trên filesystem cô lập (tồn tại, khác rỗng, nội dung, và kiểm chứng chuẩn RFC 5545 + `<= 75` octets nếu `require_valid_ics=true`).
  5. `verify_schedule_proposal` (parse JSON `schedule_solver`, kiểm tra `preview_only=true`, `committed=false`, `status`, bảo toàn `fixed_events`/`study_sessions`, không overlap, không vượt deadline chính thức, và đủ `expected_recovered_minutes`).
- **Strategy Factory:** `createEvaluator("keyword"|"functional"|"vlm")` + `DispatchingEvaluator` giữ nguyên interface `IEvaluator`.
- **Negative tests trong `harness_contract_test.cpp`:** Xác minh evaluator bắt đúng mọi ca sai: thiếu tiêu chí, sai số, khai gian không gọi tool, tool thất bại, thiếu file artifact, JSON solver hỏng và lịch bị chồng chéo giờ.

---

## 9. Harness Integration (`REM-502` & `REM-501`)

- Kiến trúc luồng khép kín trong `benchmark/run_eval.cpp`:
  `BenchmarkTask (tasks.json)` → `HarnessRunner` → `ProductionBenchmarkAgent (AgentLoop)` → `LLMClient` (`ScriptedLLM` ở `--mode offline|mock`, hoặc `create_llm_client(config)` ở `--mode ollama`) → `ToolRegistry` production (12 tools) + `SkillLoader` → `StepHook` → `Trajectory` (`stop_reason`, `error_classification`, `thought` công khai) → `DispatchingEvaluator` → `trajectory_<id>.json` + `eval_summary.json`.
- Giữ vững Separation of Concerns: `AgentLoop` không include `HarnessRunner` hay `IEvaluator`; `Evaluator` không phụ thuộc concrete model.
- Tách biệt rõ `--mode offline|mock` và `--mode ollama`; **tuyệt đối không fallback sang mock** khi endpoint lỗi (đã kiểm chứng bằng test endpoint đóng `127.0.0.1:1` trả `exit 2`, `passed_tasks = 0`, và test HTTP server cục bộ `/api/show` + `/api/chat` native tool calling trả `exit 0`, `total_tokens = 125`).

---

## 10. Official Benchmark Definitions (`REM-601`)

Bộ 10 task chính thức trong `benchmark/tasks.json` (4 Easy, 4 Medium, 2 Hard — 100% dùng tool thật, tổng **99 tiêu chí kiểm chứng tất định**):

| Task ID | Difficulty | Tool Chain | Deterministic Oracle Summary | Offline Mode Result |
|---|---|---|---|---|
| `BM-S01` | Easy | `calculator` | Exact numeric `4669` (tool output + final answer) | PASS (`4/4`) |
| `BM-S02` | Easy | `write_file` → `read_file` | Real file `courses.txt` containing 3 courses | PASS (`10/10`) |
| `BM-S03` | Easy | `memory_save` → `memory_search` | SQLite round-trip Vietnamese preference (`19`, `21`) | PASS (`5/5`) |
| `BM-S04` | Easy | `task_lookup` | Lookup seeded `T_OOP_LAB1` (`Smart Pointers`, `90`) | PASS (`4/4`) |
| `BM-M01` | Medium | `calculator` → `write_file` → `read_file` | Numeric `380` + `study_duration.txt` (`380`, `6`, `20`) | PASS (`13/13`) |
| `BM-M02` | Medium | `memory_search` → `calculator` | Conditional lookup factor `1.25` → compute `150` | PASS (`7/7`) |
| `BM-M03` | Medium | `task_lookup` → `schedule_solver` → `conflict_checker` | Valid non-overlapping schedule, `T_DESIGN`→`T_IMPL`, preserve `F_LECTURE` | PASS (`13/13`) |
| `BM-M04` | Medium | `schedule_solver` → `conflict_checker` → `ics_exporter` | Valid schedule + RFC 5545 `study_plan.ics` (`<= 75` octets) | PASS (`17/17`) |
| `BM-H01` | Hard | `schedule_solver` (`recovery_preview`) → `conflict_checker` | R13 fixture `bm_h01_recovery.json`: recover `>= 90m` for `T_CODE`, preserve `S_CODE_MISSED`, `S_UML_LOCKED`, `F_CLASS`, `F_LAB` | PASS (`16/16`) |
| `BM-H02` | Hard | `schedule_solver` (`preview`) | R13 fixture `bm_h02_infeasible.json`: `status=Infeasible`, `committed=false`, preserve `F_LEC1`, `F_EXAM` | PASS (`10/10`) |

> **Lưu ý trung thực:** Kết quả `10/10 PASS` trên là xác minh **offline pipeline & deterministic oracle** (`--mode offline`, `total_tokens: null`). Số liệu **live success rate** của Qwen4 trên đủ 10 task này sẽ được đo độc lập trong **Phase 2 (`REM-602`)** bằng `run_eval --mode ollama`.

---

## 11. C++ Feature Matrix (Verified Compiled & Active)

| Chuẩn | Yêu cầu tối thiểu | Kỹ thuật thực tế được biên dịch & sử dụng trong production | Vị trí bằng chứng |
|---|---|---|---|
| **C++17** | >= 4 | `std::optional`, `std::variant`, `std::string_view`, `std::filesystem`, structured bindings, `if constexpr`, `std::from_chars` | `agent_loop.h`, `file_tool.cpp`, `SkillLoader.cpp`, `scheduler.cpp`, `ics_exporter_tool.cpp` |
| **C++20** | >= 2 | `concept ToolType`, `std::span`, `std::format`, `std::chrono::year_month_day`, `std::ranges::views::{transform,filter}`, `starts_with`, `std::u8string_view` | `Tool.h`, `trajectory.cpp`, `scheduler.cpp`, `file_tool.cpp`, `exec_tool.cpp` |
| **C++23** | >= 2 | `std::expected` (compile-time check tại `CMakeLists.txt:22`), `std::print` | `llm_client.h`, `trajectory.{h,cpp}`, `harness_runner.h`, `run_eval.cpp` |
| **C++26** | >= 1 | `std::views::concat(fixedSlots, studySlots)` biên dịch với `CXX_STANDARD 26` trên `scheduler_core` (GCC 16.1.0), thực thi trực tiếp trong `Scheduler::findAvailableSlots()` | `CMakeLists.txt:86`, `src/scheduler/scheduler.cpp:635-646` |

- **RAII & Exception Safety:** Mọi tài nguyên OS/thư viện được quản lý qua RAII (`CurlHandle`, `CurlSlist`, `SqliteDbPtr`, `SqliteStmtPtr`, `UniqueFilePtr`, `WinHandle`, `PosixFd`, `HookReset`, `TeardownGuard`). Xác minh thực tế `0` leak / `0` lỗi bộ nhớ dưới `ASan + UBSan + LSan`.

---

## 12. Regression Results

| Bộ kiểm thử | Môi trường | Kết quả | Thời gian |
|---|---|---|---|
| Root Release `BUILD_TESTING=ON` | Windows GCC 16.1.0 | **33/33 PASS (100%)** | 44.12s |
| Root Debug `BUILD_TESTING=ON` | Windows GCC 16.1.0 | **33/33 PASS (100%)** | 51.03s |
| Root Release `BUILD_TESTING=OFF` | Windows GCC 16.1.0 | **66/66 targets PASS** | — |
| `tests/r06/regression` | Windows GCC 16.1.0 | **13/13 PASS (100%)** | 33.23s |
| `tests/core03` | Windows GCC 16.1.0 | **PASS (100%)** | — |
| `tests/deadline_extractor` (Release) | Windows GCC 16.1.0 | **4/4 PASS (100%)** | 2.68s |
| `benchmark/r13/verify_r13.py --mode mock` | Windows Python 3.12 | **2/2 PASS (4/4 runs)** | ~0.7s |
| WSL `ASan + UBSan + LSan` (`-Wall -Wextra`) | Ubuntu 24.04 GCC 13.3.0 | **7/7 binaries PASS (0 errors, 0 leaks, 0 warnings)** | — |
| `git diff --check` | Windows Git | **PASS (`exit 0`)** | <1s |

---

## 13. Remaining Blockers (Cho Phase 2)

Không còn blocker mã nguồn hay build. Các hạng mục còn lại thuộc **Phase 2 (Benchmark Live, Tài liệu, UML & Nghiệm thu nộp bài)**:

1. **`REM-602` (P0):** Chạy live `run_eval --mode ollama` với **Kaggle Qwen4 (`qwen4-35b-a3b`)** trên toàn bộ 10 task chính thức trong `benchmark/tasks.json`, lưu `eval_summary.json` và phân tích lỗi (`+3.5đ` Rubric D3).
2. **`REM-102` (P0):** Rà soát và tách commit sạch theo từng thành viên/nhóm chức năng, xóa 2 file `.ics` tạm ở gốc repo (`CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`).
3. **`REM-701` (P1):** Hoàn thiện bộ 4 sơ đồ UML toàn hệ thống (`Class`, `Component`, 2 `Sequence` — `+2.5đ` Rubric A1).
4. **`REM-702` (P0):** Cập nhật `README.md` khớp 100% kiến trúc, lệnh build, Qwen4/Ollama và kết quả benchmark 10 task (`+2.5đ` Rubric E1).
5. **`REM-703` (P0):** Biên soạn Báo cáo PDF tổng kết đầy đủ 6 phần (`+5.0đ` Rubric E2).
6. **`REM-704` (P0):** Quay Video demo YouTube Unlisted 6–10 phút, xác nhận quy mô nhóm 4 người với giảng viên và đóng gói kiểm tra ZIP (`+5.0đ` Rubric E3).

---

## 14. Git Change Ownership (Để review & tách commit trong Phase 2)

| Thành viên | Nhóm file cần review / chịu trách nhiệm chính |
|---|---|
| **Trần Hồng Anh** | `tests/{task18,task22,task26,task30,core02}_*.cpp`, `src/tools/exec_tool.{h,cpp}`, `src/tools/file_tool.cpp`, `src/agent/SkillLoader.cpp`, `skills/adaptive_recovery.md` |
| **Đỗ Hồng Ân** | `src/tools/memory_tool.cpp`, `tests/memory_tool_test.cpp`, `src/harness/{evaluator.h,harness_runner.h,trajectory.h,trajectory.cpp}`, `src/tools/ics_exporter_tool.cpp`, `tests/{harness_contract_test,trajectory_ics_test}.cpp`, `benchmark/{run_eval.cpp,tasks.json}`, `tests/run_eval_cli_test.py` |
| **Trương Hoàng Huy** | `src/scheduler/{constraint_validator.h,constraint_validator.cpp,scheduler.cpp}`, `tests/scheduler_test.cpp` |
| **Võ Hoàng Nam** | Toàn bộ nhóm R06 đã hoàn tất trước đó (`include/client/*`, `src/client/*`, `include/agent/*`, `src/agent/*`, `tests/r06/*`, `tests/deadline_extractor/CMakeLists.txt`), `CMakeLists.txt` (tích hợp `eduschedule_tools` & `ws2_32`), và báo cáo nghiệm thu `docs/FINAL_REMEDIATION_REPORT.md` |

---

## 15. Updated Rubric Estimation

| Hạng mục Rubric | Tối đa | Audit V2 | **Sau Phase 1** | Thay đổi | Phần còn thiếu (Phase 2) |
|---|---:|---:|---:|---:|---|
| **A. Thiết kế OOP** | 25.0 | 21.50 | **22.50** | `+1.00` | Bộ 4 UML toàn hệ thống (`-2.50`) |
| **B. Modern C++** | 20.0 | 20.00 | **20.00** | `0.00` | Đã đạt tối đa *(cần commit working tree)* |
| **C. Chức năng AI Agent** | 25.0 | 22.25 | **25.00** | `+2.75` | Đã đạt đầy đủ về mặt triển khai & kiểm thử |
| **D. Benchmark & Đánh giá** | 15.0 | 5.50 | **11.50** | `+6.00` | Chạy live 10 task trên Kaggle Qwen4 & phân tích (`-3.50`) |
| **E. Tài liệu & Demo** | 15.0 | 2.50 | **2.50** | `0.00` | `README` (`-2.50`), Báo cáo PDF (`-5.00`), Video (`-5.00`) |
| **TỔNG ĐIỂM CƠ BẢN** | **100.0** | **71.75** | **81.50** | **`+9.75`** | **Khoảng dự kiến hiện tại: `79 – 84 / 100`** *(Bonus: `0 / +6`)* |

---

## Trả lời Trực tiếp 9 Câu hỏi Kết luận

1. **Source code đã đạt Release Candidate chưa?**
   - **CÓ.** Toàn bộ phần mềm lõi, công cụ, scheduler, harness, evaluator và bộ 10 benchmark đã ở trạng thái **Release Candidate (RC1)** với 100% kiểm thử Debug/Release và WSL ASan/UBSan/LSan PASS.
2. **Root CMake đã build được chưa?**
   - **CÓ.** Cả `Release BUILD_TESTING=ON` (277/277 targets), `Debug BUILD_TESTING=ON` (277/277 targets) và `Release BUILD_TESTING=OFF` (66/66 targets) đều Configure, Generate và Build sạch không lỗi.
3. **Full CTest có PASS không?**
   - **CÓ — 100% PASS:** 33/33 CTest trên cả Debug và Release, 13/13 `tests/r06/regression`, 4/4 `tests/deadline_extractor`, `tests/core03`, và 2/2 `verify_r13.py --mode mock`.
4. **Có đủ 10 benchmark thực chất chưa?**
   - **CÓ.** `benchmark/tasks.json` hiện có đủ **10 task chính thức** (4 Easy `BM-S01..04`, 4 Medium `BM-M01..04`, 2 Hard `BM-H01..02`), 100% chạy công cụ production thật với tổng cộng **99 tiêu chí kiểm chứng tất định**.
5. **FunctionalEvaluator còn false positive không?**
   - **KHÔNG.** Điều kiện `hasSuccessfulToolCall || !finalAnswer.empty()` đã bị loại bỏ hoàn toàn; task không có tiêu chí tất định sẽ tự động FAIL, và toàn bộ negative tests (sai số, khai gian không gọi tool, tool lỗi, thiếu file, JSON lỗi, lịch chồng chéo) đều bị phát hiện và đánh trượt.
6. **Có thể chạy benchmark Kaggle chính thức chưa?**
   - **CÓ — sẵn sàng chạy ngay.** `run_eval --mode ollama` đã tích hợp `create_llm_client(config)`, `apply_env_config`/`apply_env_model` (tương thích thẳng biến môi trường Kaggle Qwen4), `ToolCallingMode::Auto`, `SkillLoader`, `ToolRegistry` production và `DispatchingEvaluator`.
7. **Có còn implementation bắt buộc nào thiếu không?**
   - **KHÔNG còn implementation C++ bắt buộc nào thiếu.** Toàn bộ 5 tool cơ bản, >=3 tool mở rộng, 4 skill, 4 design patterns, Modern C++17/20/23/26, Loop Detection, `maxDailyStudyMinutes`, RFC 5545 folding, `FunctionalEvaluator`, `HarnessRunner` và 10-task `tasks.json` đều đã cài đặt và kiểm chứng.
8. **Những phần nào cần các thành viên review?**
   - **Anh:** 5 file test mới, `ExecTool` subprocess, `FileTool`/`SkillLoader` path containment, `skills/adaptive_recovery.md`.
   - **Ân:** `MemorySearchTool` keyword scoring, `FunctionalEvaluator`, `benchmark/run_eval.cpp`, `benchmark/tasks.json`, `IcsExporter::foldLine()`.
   - **Huy:** `DailyStudyWindow::maxDailyStudyMinutes` và các kiểm thử `REM-503` trong `scheduler_test.cpp`.
   - **Nam:** Cấu trúc `eduschedule_tools` trong `CMakeLists.txt`, `tests/deadline_extractor/CMakeLists.txt`, và review tổng hợp trước khi tách commit.
9. **Có thể chuyển sang Phase 2 chưa?**
   - **CÓ — đủ điều kiện chuyển thẳng sang Phase 2:** chạy live 10-task benchmark với Kaggle Qwen4 (`REM-602`), chốt commit sạch (`REM-102`), hoàn thiện 4 UML (`REM-701`), `README.md` (`REM-702`), Báo cáo PDF (`REM-703`) và Video YouTube Unlisted (`REM-704`) để hướng tới mốc **95–98 / 100 điểm cơ bản**.
