# FULL PROJECT RE-AUDIT REPORT V2 — EDUSCHEDULE-AGENT (POST QWEN4 INTEGRATION)

- **Ngày kiểm toán V2:** 15/12/2026 *(Audit Only — 0 dòng mã nguồn/test/notebook bị sửa, 0 lệnh thay đổi Git, không ghi đè báo cáo V1)*
- **Repository:** `E:/AntiGravity/AI Agent/AI-Agent`
- **Branch / HEAD:** `feature/r06-latest-integration` / `fa65006f9f9eac33897f30ef511d9c9c897437cb` (`30` tracked files modified `+4,331 / -274` chưa commit)
- **Toolchain kiểm chứng:** Windows MSYS2 UCRT64 `g++ 16.1.0`, `CMake 4.4.4`, `Ninja 1.13.2`, `libcurl 8.20.0`, `SQLite3`, `Python 3.12/3.14`; Linux WSL Ubuntu-24.04 `g++ 13.3.0`, `libcurl 8.5.0` (ASan/UBSan/LSan).
- **Quy mô mã nguồn tự viết hiện tại** *(loại trừ `include/nlohmann/json.hpp`, `build*`, `docs/`, `.ipynb`)*: **76 file production (`13,956 LOC`) + 27 file test/benchmark (`7,914 LOC`) = 103 files (`21,870 LOC`)**.
- **Giới hạn nguồn đối chiếu:** Hai file `.docx` gốc không có trong workspace; đối chiếu dựa trên yêu cầu chính thức & rubric 100 điểm của đề bài OOP 2026 kết hợp mã nguồn, `git log`, kết quả build sạch và raw benchmark JSON.

---

## 1. Executive Summary

Sau đợt tích hợp **Qwen4-35B-A3B Compact (Strata Bridge)** và **Native Tool Calling**, phân hệ lõi **R06** (Võ Hoàng Nam) đã chuyển từ trạng thái *"chỉ kiểm chứng bằng HTTP mock"* (V1) sang trạng thái **hoàn thiện mức Production & Demo-Ready**: `11/11` `Q4-LIVE` PASS trên 2 phiên Kaggle độc lập, **36/36 lượt Agent E2E** thực thi (`33/36 PASS = 91.67%`, `3/36 PARTIAL` do `MemorySearchTool`, `0 FAIL`, `100%` reproducibility), **9 công cụ C++ thật** gọi thành công qua `ToolRegistry` bằng Native Tool Calling, `13/13` R06 regression PASS, `38/38` unit tests PASS, **0 compiler warnings** (`-Wall -Wextra -Wpedantic`), và **0 lỗi / 0 memory leak** dưới **ASan + UBSan + LSan trên WSL Ubuntu-24.04**.

Tuy nhiên, khi chấm nghiêm khắc **toàn dự án theo Rubric OOP 2026 (thang 100)**:
- **Điểm có bằng chứng xác nhận hiện tại tăng từ `68.5` (V1) lên `71.75 / 100` (khoảng `68 – 74 / 100`)** *(chỉ tính nếu nhóm commit toàn bộ working tree; nếu chấm trực tiếp trên remote GitHub hiện tại chưa commit thì chỉ đạt `~55 – 60 / 100`)*.
- **Lý do điểm toàn dự án chưa nhảy lên 90+:** Khoảng **26.5 / 28.25 điểm còn thiếu** hiện nằm **hoàn toàn ngoài phần R06 text**:
  1. **Root CMake `BUILD_TESTING=ON` vẫn GÃY (`exit 1`)** do thiếu 5 file test của Trần Hồng Anh (`CMakeLists.txt:330-399`).
  2. **Benchmark chính thức (Mục D — còn thiếu `-9.5/15` điểm):** `benchmark/tasks.json` vẫn chỉ có 2 task mẫu giả (`BM-S01`, `BM-S02`); `benchmark/run_eval.cpp` vẫn khóa cứng `--mode ollama`; `FunctionalEvaluator` (`src/harness/evaluator.h:161`) vẫn chấm đậu hình thức (`hasSuccessfulToolCall || !finalAnswer.empty()`).
  3. **Hồ sơ nộp bài (Mục E — còn thiếu `-12.5/15` điểm) & UML (`-2.5/5` điểm):** `README.md` vẫn lỗi thời nghiêm trọng (vẫn tuyên bố `SkillLoader.cpp` và `skills/*.md` rỗng 0 byte); chưa có Báo cáo PDF tổng hợp; chưa có Video YouTube Unlisted; chưa có đủ bộ 4 sơ đồ UML toàn hệ thống (bản tổng quan + zoom chi tiết).
  4. **Lỗ hổng ở Tool/Skill ngoài R06 (`-2.25` điểm):** `ExecTool` chưa chạy tiến trình OS + timeout; `MemorySearchTool` (`memory_tool.cpp:311,322`) dùng `LIKE '%raw_query%'` gây `AGENT-02` `PARTIAL`; `FileToolBase::isPathSafe` & `SkillLoader::load` còn lỗ hổng `starts_with`; `skills/adaptive_recovery.md:27` còn sai trường `"action": "preview_recovery"`.
  5. **Working tree bẩn (`30` file modified `+4,331/-274`, chưa commit)** và rủi ro quy chế Git (gap 19.91 ngày, nhóm 4 người cần xác nhận, chênh lệch Gross LOC 21.7%).

---

## 2. Project Health Dashboard (V2)

| Trục đánh giá | V1 (14/12/2026) | V2 (15/12/2026) | Nhận định ngắn |
|---|:---:|:---:|---|
| **Root Build (`BUILD_TESTING=OFF`)** | ✅ PASS | ✅ **PASS** | `ai_agent.exe` biên dịch sạch (`64/64`, `exit 0`) |
| **Root Build (`BUILD_TESTING=ON`)** | ❌ FAIL | ❌ **FAIL** | Vẫn gãy Generate (`exit 1`) vì thiếu 5 file test của Anh |
| **R06 Core & Live LLM** | 🔵 UNVERIFIED | ✅ **VERIFIED PASS** | 36/36 live Qwen4 (`91.67%`), Native Tools + JSON dual-mode, WSL ASan/UBSan/LSan 0 lỗi |
| **OOP & 4 Design Patterns** | ✅ PASS (21.0/25) | ✅ **PASS (21.5/25)** | Mạnh ở code; thiếu Strategy dispatch trong `run_eval` & thiếu bộ 4 UML chuẩn |
| **Modern C++ (17/20/23/26)** | ✅ PASS (20.0/20) | ✅ **PASS (20.0/20)** | Đủ chuẩn & đã có bằng chứng ASan/UBSan/LSan thật; **cần commit lên Git** |
| **5 Basic + 3 Extra Tools** | 🟡 PARTIAL | 🟡 **PARTIAL** | 9 tools chạy live tốt; còn `ExecTool`, `MemorySearchTool`, `FileTool` `starts_with` |
| **Skill System** | 🟡 PARTIAL | 🟡 **PARTIAL** | Out-of-tree `find_repo_path` đã sửa; còn `adaptive_recovery.md:27` & `SkillLoader` `starts_with` |
| **Harness & Benchmark (10 tasks)** | ❌ FAIL | ❌ **FAIL** | `tasks.json` mới 2 task fake; `FunctionalEvaluator` false positive; `run_eval --mode ollama` khóa |
| **Documentation & Packaging** | ❌ FAIL | ❌ **FAIL** | Đã có `KAGGLE_QWEN4_SETUP.md` chuẩn, nhưng `README.md` cũ, thiếu PDF & YouTube |
| **Git Hygiene & Policy** | 🟡 PARTIAL | 🟡 **PARTIAL** | Chưa commit `30` file modified; vẫn còn 2 `.ics` tạm ở root; gap 19.91 ngày giữ nguyên |
| **Rubric Score (nộp ngay)** | **68.5** (`64–70`) | **71.75** (`68–74`) | Điểm mục tiêu sau P0–P1 còn lại: **92 – 97 / 100** |
| **Bonus Eligibility** | 0 / +6 | **0 / +6** | Chưa có GUI Agent, Vector Search hay Multi-agent |

---

## 3. Re-Audit Toàn bộ 19 Task trong `REMEDIATION_PLAN.md` (`REM-101` → `REM-802`)

*(Đính chính ownership theo `git log`: `HarnessRunner`, `FunctionalEvaluator`, `benchmark/run_eval.cpp`, `benchmark/tasks.json` thuộc **Đỗ Hồng Ân** — commits `1a9fd18`, `75ee696`, `884f804`, `d2c4586`.)*

| Task ID | Owner | Previous status | Current status | Evidence | Remaining work | Priority |
|---|---|---|---|---|---|---|
| `REM-101` | Trần Hồng Anh | NOT STARTED | **NOT STARTED** | Root `cmake -DBUILD_TESTING=ON` thoát `1`: vẫn thiếu 5 file test ở `CMakeLists.txt:330-399` | Khôi phục/viết 5 file test thật cho Anh | **P0** |
| `REM-102` | Võ Hoàng Nam *(+ nhóm)* | NOT STARTED | **PARTIAL** | Đã phân loại đủ diff & lập kế hoạch 6 commit Conventional Commits; chưa thực thi commit (đúng rule) và còn 2 file `.ics` tạm ở root | Dọn 2 `.ics` root, commit tách biệt theo từng tác giả | **P0** |
| `REM-103` | Võ Hoàng Nam | NOT STARTED | **PARTIAL** | `find_repo_path()` / `skills_path()` out-of-tree **DONE** (`r06_cli_skill_paths` & `task025_http` PASS out-of-tree); nhưng `tests/deadline_extractor/CMakeLists.txt:24,47,54` vẫn còn `-Werror` cứng | Tách `-Werror` thành option `OFF` (hoặc `-Wno-error=array-bounds`) trong `tests/deadline_extractor/CMakeLists.txt` | **P1** |
| `REM-201` | Trần Hồng Anh | NOT STARTED | **NOT STARTED** | `src/tools/exec_tool.cpp:63-91` vẫn chỉ hỗ trợ `workspace_info` và `list_files` bằng `std::filesystem` | Bổ sung chạy OS process allowlisted thật + `stdout`/`stderr` + timeout | **P1** |
| `REM-202` | Trần Hồng Anh | NOT STARTED | **NOT STARTED** | `file_tool.cpp` & `SkillLoader.cpp` vẫn dùng `starts_with`; `skills/adaptive_recovery.md:27` vẫn ghi `"action": "preview_recovery"` | Đổi sang `lexically_relative` + sửa JSON mẫu trong `adaptive_recovery.md` | **P1** |
| `REM-203` | Đỗ Hồng Ân *(+ Nam CLI)* | NOT STARTED | **PARTIAL** | `agent_cli.cpp:432-438` đã hỗ trợ env `EDUSCHEDULE_WEB_SEARCH_URL` & `--web-search-endpoint` (DONE); `src/harness/trajectory.cpp` chưa có RFC 5545 line folding 75 octets | Bổ sung `foldContentLine()` (75 octets, an toàn UTF-8) vào `src/harness/trajectory.cpp` | **P2** |
| `REM-301` | Đỗ Hồng Ân | NOT STARTED | **NOT STARTED** | `src/harness/evaluator.h:161` vẫn `hasSuccessfulToolCall \|\| !finalAnswer.empty()`; `benchmark/run_eval.cpp:279` vẫn hardcode `KeywordEvaluator` | Viết `FunctionalEvaluator` thực chất + Strategy factory theo `eval_type` + negative tests | **P0** |
| `REM-302` | Nam & Anh | NOT STARTED | **PARTIAL** | Phần Nam (`create_llm_client()` hỗ trợ `local_ollama`/`kaggle_remote`/`ollama` + smoke tests) **DONE**; phần Anh (6 file 0-byte `TaskStatus.cpp`, `config/*.json`, `skill/*.md`) chưa dọn | Anh xác nhận và xóa thư mục legacy `skill/` + file 0 byte không dùng | **P2** |
| `REM-401` | Trương Hoàng Huy & Nam | NOT STARTED | **PARTIAL** | Đã chạy **WSL Ubuntu-24.04 ASan + UBSan + LSan** cho `r06_test` & `ollama_client_smoke_test` (0 lỗi/0 leak) — DONE phần R06; `CMakeLists.txt` chưa có `check_cxx_source_compiles` cho C++26 `std::views::concat` và chưa chạy ASan trên `scheduler_core`/`r11` | Thêm check C++26 sớm ở `CMakeLists.txt`, dọn whitespace `scheduler.cpp`, chạy ASan cho `scheduler_core` & `r11` | **P1** |
| `REM-501` | Võ Hoàng Nam | NOT STARTED | **NOT STARTED** | `src/agent/agent_loop.cpp:150` vẫn gán `event.thought = tool_call ? "Goi cong cu" : "Dua ra dap an"` (còn chưa tách `"thought"` tùy chọn từ JSON decision; chế độ native có giữ text assistant trong `model_response.content`) | Tách tùy chọn `"thought"` (JSON) hoặc trích pre-tool `content` (native) vào `StepEvent::thought` | **P2** |
| `REM-502` | Đỗ Hồng Ân *(+ Nam hỗ trợ)* | NOT STARTED | **NOT STARTED** | `benchmark/run_eval.cpp:252` vẫn khóa `--mode ollama` (`exit 1`) | Tách `eduschedule_tools` trong CMake + nối `create_llm_client(config)` + `ToolRegistry` thật + `SkillLoader` vào `run_eval.cpp` | **P0** |
| `REM-503` | Trương Hoàng Huy | NOT STARTED | **NOT STARTED** | Chưa có tùy chọn `maxDailyStudyMinutes` trong `DailyStudyWindow`/`ConstraintValidator` | Bổ sung `std::optional<minutes> maxDailyStudyMinutes` opt-in + 2 unit test | **P2** |
| `REM-601` | Đỗ Hồng Ân *(+ Huy, Anh)* | NOT STARTED | **NOT STARTED** | `benchmark/tasks.json` vẫn chỉ có 2 task mẫu (`BM-S01`, `BM-S02`) | Hợp nhất đủ **10 task thật (4 Easy, 4 Medium, 2 Hard)** + oracle scripts + cập nhật `run_eval_cli_test.py` | **P0** |
| `REM-602` | Đỗ Hồng Ân & Nam | NOT STARTED | **PARTIAL** | Đã có **36/36 lượt live Qwen4** cho bộ kiểm chứng R06 (`AGENT-01..12`), nhưng **chưa có** lượt chạy live trên bộ 10 task chính thức qua `run_eval --mode ollama` | Chạy `run_eval --mode ollama` trên đủ 10 task `benchmark/tasks.json` với Qwen4 thật, xuất `eval_summary.json` & phân tích lỗi | **P0** |
| `REM-603` | Toàn nhóm | NOT STARTED | **BLOCKED** | Bị chặn bởi `REM-101` (root CMake `BUILD_TESTING=ON` gãy) | Chạy clean out-of-tree full CTest (Debug & Release) ngay sau khi `REM-101..601` xong | **P1** |
| `REM-701` | Trần Hồng Anh & Trương Hoàng Huy | NOT STARTED | **PARTIAL** | Có 3 sơ đồ Mermaid trong `docs/R06_QWEN4_INTEGRATION_REPORT.md` cho phạm vi R06; vẫn thiếu Class Diagram toàn hệ thống, Harness Batch Sequence Diagram và `docs/uml/` zoom được | Tạo đủ 4 sơ đồ UML toàn hệ thống trong `docs/uml/` + bản tổng quan cho PDF | **P1** |
| `REM-702` | Võ Hoàng Nam *(toàn nhóm review)* | NOT STARTED | **PARTIAL** | Đã hoàn thiện `docs/KAGGLE_QWEN4_SETUP.md` (AST clean); nhưng `README.md` gốc vẫn chưa viết lại | Viết lại `README.md` chuẩn xác 100% sau khi `REM-101` & `REM-601` xong | **P0** |
| `REM-703` | Toàn nhóm | NOT STARTED | **NOT STARTED** | Chưa có file Báo cáo tổng kết PDF cuối kỳ (mới có các báo cáo kỹ thuật R06/audit trong `docs/`) | Biên soạn & xuất PDF Báo cáo tổng kết theo đủ 6 tiêu chí Mục E2 | **P0** |
| `REM-704` | Toàn nhóm | NOT STARTED | **NOT STARTED** | Chưa có Video Demo YouTube Unlisted, chưa đóng gói ZIP nghiệm thu, chưa xác minh quyền repo private & ngoại lệ nhóm 4 người | Quay video 6–10 phút Unlisted, xác nhận nhóm 4 người/repo, đóng gói & test giải nén ZIP | **P0** |
| `REM-801` | Đỗ Hồng Ân | NOT STARTED | **NOT STARTED** | Chưa gọi `/api/embed` hay Cosine Similarity (bị giữ sau Go/No-Go gate Phase 1–7) | *(Optional P3)* Chỉ làm sau khi base đạt >= 92đ và còn dư >= 2 ngày | **P3** |
| `REM-802` | Toàn nhóm | NOT STARTED | **NOT STARTED** | 0 dòng `std::jthread`/`std::mutex` | *(Optional P3 — Deferred)* Không khuyến nghị trước khi đóng gói xong Phase 1–7 | **P3** |
| *(Mới — P1)* `REM-204` | **Đỗ Hồng Ân** | *(Phát hiện live)* | **NOT STARTED** | `src/tools/memory_tool.cpp:311,322` dùng `LIKE '%raw_query%'` khiến `AGENT-02` chỉ đạt `PARTIAL` (0/3 PASS) trên cả Qwen3.8 & Qwen4 | Nâng cấp `MemorySearchTool` sang keyword-scored fallback (spec đầy đủ tại `R06_QWEN4_FINAL_ACCEPTANCE.md` Mục 6) | **P1** |

---

## 4. Clean Root Build Status (Kiểm chứng thực tế ngày 15/12/2026)

| Cấu hình Out-of-Tree Build | Kết quả | Chi tiết |
|---|---|---|
| `cmake -S . -B audit-v2-root-on -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON` | ❌ **FAIL (`exit 1`)** | Configure tìm đủ `g++ 16.1.0`, `std::expected`, `CURL 8.20.0`, `Python 3.14.5`, nhưng **Generate FAIL** do thiếu đúng 5 file `.cpp` trong `tests/` |
| `cmake -S . -B audit-v2-root-off -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF` | ✅ **PASS (`exit 0`)** | Configure `4.3s`, build `64/64` targets (`agent_core` C++23, `scheduler_core` C++26, `ai_agent.exe` + `edu_schedule_poc.exe`) thành công `exit 0` |
| `tests/r06/regression` (Release) | ✅ **PASS (13/13)** | `27.97s`, `exit 0` |
| `tests/task013` / `tests/core03` / `verify_r13.py --mode mock` | ✅ **PASS** | `2/2`, `7/7`, `2/2` (4/4 runs) |

### Danh sách chính xác 5 file test thiếu trong Root `CMakeLists.txt`

| Missing File | CMake Target (`CMakeLists.txt`) | Owner | Root Cause | Required Fix |
|---|---|---|---|---|
| `tests/task18_exec_dag_test.cpp` | `task18_exec_dag_test` (`:330`) | Trần Hồng Anh | Đăng ký CMake nhưng chưa commit file `.cpp` (`test_add=0`) | Khôi phục hoặc viết unit test `ExecTool` + `DependencyDAG` |
| `tests/task22_decomposer_bootstrapper_test.cpp` | `task22_decomposer_bootstrapper_test` (`:341`) | Trần Hồng Anh | nt | Khôi phục hoặc viết unit test `TaskDecomposer` + `WorkspaceBootstrapper` |
| `tests/task26_tool_registry_repository_test.cpp` | `task26_tool_registry_repository_test` (`:354`) | Trần Hồng Anh | nt | Khôi phục hoặc viết unit test `ToolRegistry` + `TaskLookup` + `TaskManager` |
| `tests/task30_file_repo_scheduler_integration_test.cpp` | `task30_file_repo_scheduler_integration_test` (`:371`) | Trần Hồng Anh | nt | Khôi phục hoặc viết integration test `FileTool` → `TaskRepository` → `ScheduleSolverTool` |
| `tests/core02_skill_loader_registry_test.cpp` | `core02_skill_loader_registry_test` (`:383`) | Trần Hồng Anh | nt | Khôi phục hoặc viết integration test `SkillLoader` + `ToolRegistry` |

---

## 5. Official Requirements Compliance Matrix (V2)

| Req ID | Yêu cầu chính thức | Status | File:Line | Runtime Evidence | Missing Implementation | Owner |
|---|---|:---:|---|---|---|---|
| **3.1** | LLM Client (HTTP, text + multimodal, timeouts, errors, provider swap) | ✅ **PASS** | `include/client/llm_client.h:14-215`, `src/client/ollama_client.cpp:105-790` | `Q4-LIVE-01..11` (2 phiên 100%), `LIVE-12` vision (Qwen3.8), `ollama_http` PASS, WSL ASan clean | Vision trên Qwen4 hiện tắt phía Strata (`VISION_MODE=off`), giữ tương thích `moondream` | Nam |
| **3.2** | Tool Registry + 5 nhóm cơ bản + >=3 tool bổ sung (3 loại, OpenClaw/Hermes) | 🟡 **PARTIAL** | `ToolRegistry.h`, `src/tools/*.cpp`, `agent_cli.cpp:440-486` | 9 tools chạy live qua Native Tools trên Qwen4; Default-Deny PASS | `ExecTool` chưa chạy process+timeout; `MemorySearchTool` `LIKE` yếu; `FileTool` `starts_with`; thiếu bảng trích dẫn OpenClaw/Hermes trong README/Report | Anh, Ân, Huy |
| **3.3** | Skill System (`.md`, >=3 skills, keyword select, inject prompt) | 🟡 **PARTIAL** | `src/agent/SkillLoader.cpp:50-254`, `skills/*.md` (4 files), `agent_loop.cpp:253-270` | `r06_cli_skill_paths` PASS out-of-tree; `r06_test` skill cases PASS | Sửa JSON mẫu `skills/adaptive_recovery.md:27` (`operation: recovery_preview`) và `starts_with` ở `SkillLoader.cpp:153` | Anh |
| **3.4** | AgentLoop (JSON/native tool calls, history, multi-step, `max_steps`, error recovery) | ✅ **PASS** | `include/agent/agent_loop.h:76-170`, `src/agent/agent_loop.cpp:50-510` | **36/36 live Qwen4** (`91.67%` PASS, `0` FAIL), 11 native edge cases, WSL ASan 38/38 | Tùy chọn trích `"thought"` từ JSON decision (`REM-501`) | Nam |
| **3.5** | Loop Detection (Generic Repeat, Ping-Pong, thresholds, reset) | ✅ **PASS** | `include/agent/loop_detector.h:48-136`, `src/agent/agent_loop.cpp:45-51,148-163` | `r06_test` repeat/ping-pong/canonical JSON (cả JSON & Native mode) PASS | Không | Nam |
| **3.6** | Harness & Evaluator (`HarnessRunner`, `Trajectory`, `StepHook`, 2 Evaluators) | 🟡 **PARTIAL** | `src/harness/harness_runner.h`, `evaluator.h`, `trajectory.{h,cpp}`, `benchmark/run_eval.cpp` | `harness_contract_test` PASS, `r11_e2e` PASS, `run_eval --mode offline` PASS | `FunctionalEvaluator` false positive; `run_eval --mode ollama` bị khóa; `Step::thought` tĩnh | Ân (+ Nam) |
| **4.1–4.2** | OOP Hierarchy, LSP & 4 Design Patterns (Strategy, Template Method, Registry, Observer) | 🟡 **PARTIAL** | `evaluator.h`, `agent_loop.{h,cpp}`, `ToolRegistry.{h,cpp}`, `harness_runner.h` | Template Method, Registry, Observer, Factory đều có unit test; Strategy hoạt động ở class | `run_eval.cpp:279` chưa dùng đa hình Strategy chọn `IEvaluator` theo `eval_type` | Ân (+ Nam, Anh) |
| **4.3** | 4 sơ đồ UML Mermaid (Class, Agent Seq, Harness Seq, Component — tổng quan + chi tiết) | 🟡 **PARTIAL** | `docs/R06_QWEN4_INTEGRATION_REPORT.md`, `docs/HEADER_ARCHITECTURE.md` | Có 3 sơ đồ cho R06 & 1 sơ đồ cục bộ cũ | Thiếu Class Diagram toàn hệ thống, Harness Batch Sequence Diagram & bản `docs/uml/` zoom được | Anh, Huy |
| **4.4** | 4 Abstraction Layers (Agent⊥Harness, Tool⊥Agent, Eval⊥Agent, LLM swappable) | ✅ **PASS** | Kiểm chứng trực tiếp `#include` & constructor injection | 0 vi phạm phụ thuộc ngược | Không | Toàn nhóm |
| **5** | Modern C++ (>=4 C++17, >=2 C++20, >=2 C++23, >=1 C++26) + Memory/Exception | ✅ **PASS** | Bảng Mục 8 bên dưới | Compile thật GCC 16.1 (`-std=c++23`/`-std=c++26`), WSL ASan/UBSan/LSan 0 lỗi | Commit `scheduler.cpp` & `CMakeLists.txt` lên Git; thêm check C++26 sớm | Huy, Nam, Ân, Anh |
| **6** | Git & Source Structure (commits, gap <=7d, LOC <=20%, clean build) | ❌ **FAIL** | `git log`, `git status` | 69 commits, 4/4 người có >2,700 LOC source | Root build `ON` gãy; 30 file chưa commit; gap 19.91d (lịch sử); Anh `test_add=0`; xác nhận nhóm 4 người | Toàn nhóm |
| **7** | Benchmark (10 tasks 4-4-2, live run, JSON, analysis) | ❌ **FAIL** | `benchmark/tasks.json` (2 fake tasks), `run_eval.cpp` | Chỉ có bộ R06 12-task live (chưa chạy qua `HarnessRunner`) | Hợp nhất 10 task thật vào `tasks.json`, chạy live qua `run_eval --mode ollama` & phân tích lỗi | Ân (+ Huy, Anh, Nam) |
| **9** | Submission Package (README, PDF Report, YouTube Unlisted, ZIP, no secrets) | ❌ **FAIL** | `README.md` cũ, chưa có PDF/YouTube | 0 secret/PAT rò rỉ trong source & git log | Viết lại `README.md`, xuất Báo cáo PDF, quay Video Unlisted, đóng gói ZIP sạch | Toàn nhóm |
| **10** | Bonus (+2 GUI / +2 Vector Search / +2 Multi-agent) | ⚪ **MISSING** | `memory_tool.cpp` chỉ có DDL bảng trống `memory_embeddings` | `0 / +6` điểm | Giữ sau cổng Go/No-Go (chỉ làm khi base >= 92đ) | Ân (nếu dư thời gian) |

---

## 6. Independent Module-by-Module Audit (Xác minh Ownership qua `git log`)

| Thành viên | Trạng thái tổng thể | Đã hoàn thiện & Kiểm chứng thật | Điểm yếu / Việc còn thiếu bắt buộc |
|---|:---:|---|---|
| **Võ Hoàng Nam** *(R06 Core, Client, AgentLoop, LoopDetector, CLI, R05 Deadline)* | ✅ **READY (96%)** | `LLMClient`, `OllamaClient` (TLS/Basic Auth/CA/Capabilities/Native Tools), `AgentLoop` (Template Method, Native+JSON dual-mode, 11 edge cases), `LoopDetector`, `DeadlineExtractor`/`Confirmation` (`AGENT-06` 3/3 PASS), `agent_cli`/`schedule_cli`, **36/36 live Qwen4 (`91.67%`, 0 FAIL)**, **WSL ASan/UBSan/LSan 0 lỗi**, `KAGGLE_QWEN4_SETUP.md` (AST clean) | Commit chọn lọc 6 nhóm R06; tách `-Werror` ở `tests/deadline_extractor/CMakeLists.txt`; tùy chọn `REM-501` (`StepEvent::thought`); hỗ trợ Ân nối `run_eval.cpp` + viết lại `README.md`/PDF/Video |
| **Trần Hồng Anh** *(ToolRegistry, SkillLoader, ExecTool, FileTool, TaskTools, 5 Root Tests)* | 🟡 **NEEDS URGENT FIX (68%)** | `ToolRegistry` (Default-Deny, execution hook, schema export), `SkillLoader` (4 skills thực chất), `ReadFileTool`/`WriteFileTool`, `TaskLookupTool`, `TaskManagementTool`, `TaskDecomposerTool` + `DependencyDAG` | **P0:** Bổ sung 5 file test thiếu trong root `CMakeLists.txt:330-399` (đang làm gãy build & `test_add=0`); **P1:** nâng cấp `ExecTool` chạy OS process thật + timeout, vá `starts_with` ở `file_tool.cpp:82` & `SkillLoader.cpp:153`, sửa `skills/adaptive_recovery.md:27`; **P2:** dọn `skill/` & file 0 byte; vẽ Class/Component UML |
| **Đỗ Hồng Ân** *(SQLite, MemoryTool, WebSearch, ICS, Trajectory, HarnessRunner, Evaluators, Benchmark)* | ❌ **WEAKEST MODULE / BOTTLENECK (55%)** | `SqliteTaskRepository` (ACID transaction), `MemorySaveTool`, `IcsExporter` (RFC 5545 binary CRLF, C++20 `std::format`, C++23 `std::print`), `ICSExporterTool`, `WebSearchTool` (offline+online), `HarnessRunner` (`HookReset` RAII), `Trajectory` JSON export | **P0:** Sửa `FunctionalEvaluator` (hiện false positive nghiêm trọng), mở khóa `run_eval --mode ollama`, hợp nhất đủ 10 task (4-4-2) vào `benchmark/tasks.json`, chạy live benchmark Qwen4; **P1:** sửa `MemorySearchTool` (`memory_tool.cpp:311,322`) sang keyword-scored fallback để `AGENT-02` PASS 100%; **P2:** RFC 5545 line folding 75 octets |
| **Trương Hoàng Huy** *(Scheduler, ConstraintValidator, PriorityStrategy, Adaptive Recovery, Calculator, C++26)* | ✅ **STRONG (88%)** | `Scheduler` (Kahn TopoSort + Greedy + Adaptive Recovery 90m `BM-H01`), `ConstraintValidator` (hard constraints + DFS cycle), `UrgencySlackPriorityStrategy`, `CalculatorTool` (recursive-descent + RAII depth guard), `ScheduleSolverTool`, `ConflictCheckerTool`, C++26 `std::views::concat` (`scheduler.cpp:607`), CORE-03 **7/7 PASS** | Review/commit diff working tree (`scheduler.cpp`, `ConflictCheckerTool.cpp`, `ScheduleSolverTool.cpp`, `tests/core03/CMakeLists.txt`); chạy ASan cho `scheduler_core`; tùy chọn `maxDailyStudyMinutes` (`REM-503`); vẽ 2 Sequence Diagrams |

---

## 7 & 8. OOP Design Patterns & Modern C++ Feature Matrix (Verified Compiled)

### 7.1. 4 Design Patterns Bắt buộc
- **Strategy:** `IEvaluator` (`KeywordEvaluator`, `FunctionalEvaluator`, `VLMEvaluator` trong `src/harness/evaluator.h`) + bổ sung `PriorityStrategy` (`src/scheduler/priority_strategy.h`). *Vấn đề duy nhất:* `benchmark/run_eval.cpp:279` chưa chọn đa hình theo `task.eval_type`.
- **Template Method:** `AgentLoop::run()` (`src/agent/agent_loop.cpp:109`) định nghĩa skeleton cố định, cho phép subclass tùy biến `buildSystemPrompt()`, `onStart()`, `observe()`, `think()`, `act()`, `isTerminal()`, `parseDecision()`, `onFinished()` — đã có test subclass chứng minh dynamic dispatch trong `tests/r06/r06_test.cpp`.
- **Registry / Factory:** `ToolRegistry` (`src/agent/ToolRegistry.h`, dynamic `registerTool<ToolType>`, `findTool`, `execute`, Default-Deny) + `create_llm_client(config)` (`src/client/ollama_client.cpp:760`, hỗ trợ `local_ollama`, `kaggle_remote`, `ollama`).
- **Observer / Hook:** `StepHook` (`include/agent/agent_loop.h:86`) được `HarnessRunner` (`src/harness/harness_runner.h:121-132`) inject và tự gỡ bằng RAII `HookReset`, `AgentLoop` 0 `#include` Harness.

### 8.1. Bảng Kiểm kê Modern C++ (Chỉ tính tính năng ĐÃ COMPILE & SỬ DỤNG THẬT)

| Standard | Yêu cầu tối thiểu | Đã xác minh | Bằng chứng File:Line (tham gia build chính) |
|---|:---:|:---:|---|
| **C++17** *(Bảng V)* | >= 4 | **7+** | `unique_ptr`/`shared_ptr` (`ollama_client.h:18`, `ToolRegistry.h:29`), `std::function`/lambda (`agent_loop.h:86`), `std::variant`/`get_if` (`agent_loop.h:33`), `std::filesystem` (`file_tool.cpp:48`), `std::optional` (`llm_client.h:52`), structured bindings (`agent_cli.cpp:127`), `std::string_view` (`Tool.h:24`) |
| **C++20** | >= 2 | **6** | `concept ToolType` (`Tool.h:38`), `std::span` (`tool_parser.h:41`), `std::format` (`trajectory.cpp:117`), `std::chrono::year_month_day` (`deadline_extractor.cpp:431`), `std::views::transform`/`filter` (`scheduler.cpp:597`), `starts_with`/`ends_with` (`ollama_client.cpp:82`) |
| **C++23** | >= 2 | **2** | `std::expected`/`std::unexpected` (`llm_client.h:196`, `ollama_client.cpp:53`, `trajectory.cpp:80`), `std::print` (`trajectory.cpp:117`) |
| **C++26** | >= 1 | **1** | `std::views::concat` (`src/scheduler/scheduler.cpp:607`, target `scheduler_core` đặt `CXX_STANDARD 26` tại `CMakeLists.txt:86`, biên dịch sạch GCC 16.1.0) |

---

## 9. Tool & Skill Compliance

- **5 nhóm Tool cơ bản:**
  1. `calculator` (`CalculatorTool` + `JsonCalculator`): ✅ **PASS** (live Qwen4 PASS).
  2. `read_file` / `write_file`: 🟡 **PARTIAL** (chạy live tốt, cần vá `starts_with` ở `file_tool.cpp:82`).
  3. `web_search`: ✅ **PASS** (DuckDuckGo HTTPS mặc định + CA bundle + offline fallback; cần chốt diff working tree của Ân).
  4. `memory_save` / `memory_search`: 🟡 **PARTIAL** (SQLite persistence PASS, nhưng `MemorySearchTool` `LIKE '%query%'` gây `AGENT-02` `PARTIAL`).
  5. `exec`: ❌ **FAIL** (`exec_tool.cpp:63-91` chỉ giả lập `workspace_info`/`list_files`, chưa chạy OS process có `stdout`/`stderr`/timeout).
- **>=3 Tool bổ sung thuộc >=3 loại khác nhau:** ✅ **PASS** — **6 tools thuộc 4 nhóm độc lập** đều đã đăng ký runtime & gọi được từ Agent: (1) CRUD/State: `task_lookup`, `task_manager`; (2) Decomposition/Scaffolding: `task_decomposer`; (3) Constraint Scheduling & Analysis: `schedule_solver`, `conflict_checker`; (4) Calendar Export: `ics_exporter` (`ValidatedIcsExporter`). *Lưu ý:* Cần bổ sung bảng trích dẫn nguồn tham khảo OpenClaw / Hermes trong `README.md` và Báo cáo PDF.
- **Skills (`skills/*.md`):** 4 file thực chất (`1.5 KB – 4.0 KB`), nạp động & inject vào system prompt, chọn theo keyword. Còn 2 lỗi nhỏ ngoài R06: `adaptive_recovery.md:27` sai tên key JSON và `SkillLoader.cpp:153` dùng `starts_with`.

---

## 10 & 11. Harness, Official Benchmark & Qwen4 Verification Assessment

| Tiêu chí Harness & Benchmark | Thực tế kiểm chứng | Phân loại |
|---|---|---|
| `HarnessRunner` gọi `AgentLoop` + `StepHook` ghi `Trajectory` | Đúng (`harness_runner.h:114-155`, `harness_contract_test` PASS) | ✅ PASS |
| `FunctionalEvaluator` có assertion thực chất & negative test? | **KHÔNG** (`evaluator.h:161` dùng `hasSuccessfulToolCall \|\| !finalAnswer.empty()`, bỏ qua `eval_script`) | ❌ FAIL |
| `run_eval.cpp` đã nối `create_llm_client(config)` & hỗ trợ Qwen4 live? | **CHƯA** (`run_eval.cpp:252` trả `exit 1` cho `--mode ollama`; chỉ chạy `ScriptedLLM` + `FakeLookupTool`) | ❌ FAIL |
| `benchmark/tasks.json` đủ 10 task (4 Easy, 4 Medium, 2 Hard)? | **CHƯA** (chỉ có 2 task mẫu `BM-S01`, `BM-S02`) | ❌ FAIL |
| Bộ 36 lượt Qwen4 R06 (`AGENT-01..12`) | **33/36 PASS (91.67%)**, 3 PARTIAL, 0 FAIL, 100% repro, mean `10,684 ms`, P95 `22,960 ms` | ✅ PASS *(R06 E2E — **không** thay thế official 10-task Harness benchmark)* |

---

## 12. Git Contribution Analysis (Không đề xuất sửa lịch sử Git)

- **Tổng commit `HEAD`:** `69` commits (`43` non-merge commits) từ `2026-10-14` đến `2026-12-06` (tất cả chỉnh sửa gần đây nằm ở working tree chưa commit: `30` tracked files `+4,331 / -274`).
- **Thống kê theo 4 thành viên (gộp đúng email/handle `Tran Hong Anh + Ririlaa`, loại trừ merge, `nlohmann/json.hpp`, `.ipynb`):**

| Thành viên | Tổng commits | Non-merge | Source Add (`src/`, `include/`, CMake) | Gross Source % | Net Source LOC (`add-del`) | Net Source % | Test Add | Docs Add |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **Võ Hoàng Nam** | 22 | 15 | +5,985 / -1,873 | **40.5%** | 4,112 | **33.2%** | +9,801 | +2,476 |
| **Trần Hồng Anh** *(+Ririlaa)* | 22 | 11 | +3,226 / -341 | **21.8%** | 2,885 | **23.3%** | **0** | +222 |
| **Trương Hoàng Huy** | 11 | 7 | +2,797 / -132 | **18.9%** | 2,665 | **21.5%** | +1,968 | +400 |
| **Đỗ Hồng Ân** | 14 | 10 | +2,785 / -274 | **18.8%** | 2,511 | **20.3%** | +1,843 | +563 |

- **Đánh giá quy chế Git:**
  1. **Chênh lệch <= 20%:** Theo **Net Source LOC** (`33.2% - 20.3% = 12.9%`) → **Đạt (<= 20%)**; theo **Gross Additions** (`40.5% - 18.8% = 21.7%`) → vượt nhẹ `1.7%` (lưu ý: khi Nam commit thêm code Qwen4 nếu Anh/Ân/Huy chưa commit phần việc P0/P1 của họ thì độ lệch Gross sẽ tăng thêm → rất cần Anh, Ân, Huy commit đúng phần việc của mình!).
  2. **Khoảng trống lịch sử:** `19.91 ngày` (`2026-11-07` → `2026-11-27`) — ghi nhận trung thực, tuyệt đối không rewrite lịch sử Git.
  3. **Quy mô nhóm 4 thành viên (đề ghi 1–3):** Cần lưu bằng chứng xác nhận của giảng viên.
  4. **File rác & nhạy cảm:** Còn 2 file `.ics` tạm ở root (`CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`); **0 API key / password / PAT** trong toàn bộ mã nguồn và lịch sử Git.

---

## 13. Updated Official Rubric Scoring (V1 vs V2)

| Criterion | Max | V1 Estimate | V2 Estimate | Evidence | Missing Points | Required Action |
|---|---:|---:|---:|---|---:|---|
| **A1. Class Diagram & 4 UMLs** | 5.0 | 2.0 | **2.5** | Đã có 3 sơ đồ R06 trong `R06_QWEN4_INTEGRATION_REPORT.md` + sơ đồ cũ | -2.5 | Vẽ đủ 4 sơ đồ UML toàn hệ thống trong `docs/uml/` (`REM-701`) |
| **A2. Inheritance & LSP** | 5.0 | 5.0 | **5.0** | Cây kế thừa phẳng, virtual destructors, LSP tests PASS | 0.0 | Dọn file mồ côi `TaskStatus.cpp`/`skill/` (`REM-302`) |
| **A3. 4 Design Patterns** | 10.0 | 9.0 | **9.0** | Đủ 4 patterns + test Template Method & Factory mới | -1.0 | Chọn `IEvaluator` động theo `eval_type` trong `run_eval.cpp` (`REM-301`) |
| **A4. Separation of Concerns** | 5.0 | 5.0 | **5.0** | `AgentLoop` độc lập hoàn toàn với Harness/Strata/HTTP | 0.0 | Giữ nguyên |
| **B1. Modern C++ (17/20/23/26)** | 12.0 | 12.0 | **12.0** | Biên dịch thật GCC 16.1 (`-std=c++23`/`-std=c++26`) | 0.0 *(rủi ro -3 nếu chưa commit)* | Commit `scheduler.cpp` & `CMakeLists.txt` (`REM-102`, `REM-401`) |
| **B2. Memory Management** | 4.0 | 4.0 | **4.0** | RAII `unique_ptr`/deleters + **WSL ASan/LSan 0 leaks** | 0.0 | Chạy thêm ASan cho `scheduler_core`/`r11` |
| **B3. Exception Handling** | 4.0 | 4.0 | **4.0** | `std::expected` + `noexcept` callback + **WSL UBSan 0 errors** | 0.0 | Giữ nguyên |
| **C1. 5 Basic (+3 Extra) Tools** | 10.0 | 8.0 | **8.0** | 9 tools chạy live Qwen4; `ValidatedIcsExporter` workspace-safe | -2.0 | Nâng cấp `ExecTool` (`-1.25`), `MemorySearchTool` (`-0.5`), `FileTool` `starts_with` (`-0.25`) |
| **C2. AgentLoop & Loop Detection** | 5.0 | 5.0 | **5.0** | 36/36 live Qwen4 (Native+JSON), 38/38 unit tests, 0 critical loops | 0.0 | Giữ nguyên |
| **C3. Skill System** | 5.0 | 4.5 | **4.75** | `find_repo_path` out-of-tree đã PASS | -0.25 | Sửa `skills/adaptive_recovery.md:27` & `SkillLoader.cpp:153` (`REM-202`) |
| **C4. Harness & Trajectory** | 5.0 | 4.5 | **4.5** | `HarnessRunner` + `Trajectory` JSON chuẩn | -0.5 | Hỗ trợ `thought` tùy chọn trong `StepEvent` (`REM-501`) |
| **D1. 10 Benchmark Tasks (4-4-2)** | 5.0 | 1.5 | **1.5** | `tasks.json` mới có 2 task mẫu giả | -3.5 | Hợp nhất 10 task thật (4-4-2) (`REM-601`) |
| **D2. Evaluator & JSON** | 5.0 | 2.5 | **2.5** | `FunctionalEvaluator` vẫn false positive | -2.5 | Cài đặt oracle thật + negative test (`REM-301`) |
| **D3. Success Rate & Analysis** | 5.0 | 0.0 | **1.5** | Đã có 36-run live Qwen4 + phân tích 3 model (chưa chạy qua `run_eval` 10-task) | -3.5 | Chạy live 10 task qua `run_eval --mode ollama` & phân tích (`REM-602`) |
| **E1. README** | 4.0 | 1.5 | **1.5** | `README.md` gốc vẫn sai hiện trạng (`SkillLoader` 0 byte) | -2.5 | Viết lại `README.md` (`REM-702`) |
| **E2. Final Report PDF** | 6.0 | 0.0 | **1.0** | Có báo cáo R06/audit chi tiết, chưa có Báo cáo PDF tổng hợp | -5.0 | Biên soạn & xuất PDF cuối kỳ (`REM-703`) |
| **E3. YouTube Unlisted Demo** | 5.0 | 0.0 | **0.0** | Chưa có link video | -5.0 | Quay video Unlisted 6–10 phút (`REM-704`) |
| **TỔNG CỘNG CƠ BẢN** | **100.0** | **68.5** | **71.75** | **Khoảng ước lượng hiện tại: `68 – 74 / 100`** *(Bonus: `0 / +6`)* | **-28.25** | **Tiềm năng sau P0–P1 còn lại: `92 – 97 / 100`** |

---

## 14 & 15. Progress Metrics & Updated Remediation Roadmap (Chỉ các task còn mở)

### 14.1. Tiến độ định lượng theo từng trục (Công thức & Mẫu số)

- **Implementation Coverage (Core + Domain Modules):** `(26 hoàn chỉnh + 0.5 × 4 một phần) / 32 = 87.5%`
- **Integration Coverage (CLI + CMake + Benchmark Runner):** `(6/9 luồng tích hợp thông suốt) = 66.7%` *(tắc ở Root CMake `BUILD_TESTING=ON`, `run_eval --mode ollama`, và 10-task Harness)*
- **Testing & Verification Coverage:** `(R06/CORE03/TASK013/Live36/WSL-ASan đạt + thiếu 5 file test CMake & negative test FunctionalEvaluator) = 78.0%`
- **Documentation & Submission Artifacts:** `(3.5 / 10 hạng mục G8) = 35.0%`
- **Official Requirement Coverage (14 mục chính ở Mục 5, loại Bonus):** `(5 PASS + 0.5 × 5 PARTIAL) / 14 = 53.6%` *(5 PASS, 5 PARTIAL, 4 FAIL)*
- **Submission Readiness:** **NOT READY (~45%)** — chặn bởi 7 task P0 còn mở.

### 15.1. Đường găng mới (New Critical Path Post-Qwen4)

```
[Anh: REM-101 (5 tests)] + [Ân: REM-301 (FunctionalEvaluator) -> REM-502 (run_eval live) -> REM-601 (10 tasks)]
        │                                                                      │
        ▼                                                                      ▼
[Nhóm: REM-102 (Commit sạch)] ────────────────────────────────────► [Ân+Nam: REM-602 (Live 10-task Qwen4)]
                                                                               │
                                                                               ▼
[Anh+Huy: REM-701 (4 UMLs)] + [Nhóm: REM-603 (Clean Full CTest)] ──► [REM-702 (README) + REM-703 (PDF) + REM-704 (Video+ZIP)]
```

### 15.2. Danh sách công việc còn lại theo thứ tự ưu tiên (`P0` → `P3`)

| Priority | Task ID | Owner | Files | Tình trạng & Giải pháp cốt lõi | Effort | Rubric Gain |
|:---:|---|---|---|---|---:|---:|
| **P0** | `REM-101` | **Anh** | `tests/{task18,task22,task26,task30,core02}_*.cpp` | Khôi phục/viết 5 file test thật để `cmake -DBUILD_TESTING=ON` thoát `0` & `ctest` PASS | 3–4h | Gỡ Blocker build + cân bằng Git |
| **P0** | `REM-301` | **Ân** | `src/harness/evaluator.h`, `harness_runner.h`, `tests/harness_contract_test.cpp` | Viết `FunctionalEvaluator` thực chất (`required_tools`, `expected_files`, `eval_script` + negative tests) + Strategy factory | 3–4h | **+3.5đ** (`A3 +1.0`, `D2 +2.5`) |
| **P0** | `REM-502` | **Ân** *(Nam hỗ trợ)* | `CMakeLists.txt`, `benchmark/run_eval.cpp` | Tách lib `eduschedule_tools`, mở khóa `--mode ollama`, nối `create_llm_client(config)` + `ToolRegistry` thật + `SkillLoader` | 4–5h | Mở khóa `D1/D3` |
| **P0** | `REM-601` | **Ân** *(+Huy, Anh)* | `benchmark/tasks.json`, `benchmark/eval_scripts/`, `tests/run_eval_cli_test.py` | Hợp nhất đủ 10 task thật (4 Easy, 4 Medium, 2 Hard) + oracle scripts + test offline & ollama mock | 4–5h | **+3.5đ** (`D1`) |
| **P0** | `REM-602` | **Ân & Nam** | `benchmark/results/` | Chạy live `run_eval --mode ollama` trên đủ 10 task với Qwen4 thật, xuất `eval_summary.json` & phân tích lỗi | 2–3h | **+3.5đ** (`D3`) |
| **P0** | `REM-102` | **Toàn nhóm** | Working tree, `.gitignore` | Xóa 2 `.ics` root, commit tách biệt theo từng tác giả (Nam 6 commit, Huy R09, Ân SQLite/WebSearch, Anh tests) | 1.5h | Bảo vệ **+3.0đ** `B1` C++26 |
| **P0** | `REM-702` | **Nam** *(nhóm review)* | `README.md` | Viết lại `README.md` khớp 100% code/build/Qwen4/Ollama/OpenClaw-Hermes/10-task benchmark | 2h | **+2.5đ** (`E1`) |
| **P0** | `REM-703` | **Toàn nhóm** | `docs/EduSchedule-Agent_Report.pdf` | Biên soạn Báo cáo tổng kết PDF đủ 6 nội dung Mục E2 | 5–6h | **+5.0đ** (`E2`) |
| **P0** | `REM-704` | **Toàn nhóm** | YouTube Unlisted + ZIP | Quay video demo 6–10p Unlisted, xác nhận nhóm 4 người & quyền repo, đóng gói + kiểm tra giải nén ZIP | 3–4h | **+5.0đ** (`E3`) |
| **P1** | `REM-201` | **Anh** | `src/tools/exec_tool.{h,cpp}`, `tests/task18_exec_dag_test.cpp` | Nâng cấp `ExecTool` chạy OS process allowlisted (không qua shell) + `stdout`/`stderr` + timeout | 3–4h | **+1.25đ** (`C1`) |
| **P1** | `REM-204` | **Ân** | `src/tools/memory_tool.cpp`, `tests/memory_tool_test.cpp` | Nâng cấp `MemorySearchTool` sang keyword-scored fallback (9 unit test) để `AGENT-02` PASS 100% | 2h | **+0.5đ** (`C1`) |
| **P1** | `REM-202` | **Anh** | `file_tool.cpp`, `SkillLoader.cpp`, `skills/adaptive_recovery.md` | Đổi `starts_with` sang `lexically_relative` + sửa JSON mẫu `operation: recovery_preview` | 1–1.5h | **+0.5đ** (`C1 +0.25`, `C3 +0.25`) |
| **P1** | `REM-701` | **Anh & Huy** | `docs/uml/*.mmd` / `.svg` | Vẽ đủ 4 sơ đồ UML toàn hệ thống (bản tổng quan PDF + bản zoom chi tiết) | 3–4h | **+2.5đ** (`A1`) |
| **P1** | `REM-103` *(phần còn lại)* | **Nam** | `tests/deadline_extractor/CMakeLists.txt` | Chuyển `-Werror` thành option `OFF` để GCC 16 Release `-O3` build sạch | 0.5h | Ổn định Release build |
| **P1** | `REM-401` *(phần còn lại)* | **Huy & Nam** | `CMakeLists.txt`, `src/scheduler/scheduler.cpp` | Thêm check C++26 sớm ở CMake + chạy WSL ASan cho `scheduler_core` & `r11` | 1h | Khóa trọn **20/20đ** `B` |
| **P1** | `REM-603` | **Toàn nhóm** | Clean copy out-of-tree | Chạy nghiệm thu clean build Debug + Release & full CTest 100% PASS | 1.5h | Cổng Release Candidate |
| **P2** | `REM-501`, `REM-203`, `REM-302`, `REM-503` | Nam / Ân / Anh / Huy | `agent_loop`, `trajectory.cpp`, `skill/`, `scheduler` | `StepEvent::thought` (+0.5đ `C4`), RFC 5545 folding, dọn 6 file 0-byte, `maxDailyStudyMinutes` | 4–5h | **+0.5đ** (`C4`) + sạch code |
| **P3** | `REM-801` | **Ân** | `src/tools/memory_tool.{h,cpp}` | *(Chỉ sau khi Phase 1–7 đạt >=92đ & dư >=2 ngày)* Bonus Vector Search `/api/embed` + Cosine Similarity | 5–6h | **+2.0đ** Bonus |

---

## 16 & 17. Individual Responsibilities & Submission Checklist

- **Checklist nộp bài hiện tại (`2 / 15` đạt, `13 / 15` chưa đạt):**
  - `[x]` Không lộ secret/API key/PAT trong source & Git history.
  - `[x]` R06 live Qwen4 (36/36), Native Tools, WSL ASan/UBSan/LSan sạch.
  - `[ ]` Root `cmake -S . -B build -DBUILD_TESTING=ON && cmake --build build && ctest` PASS 100%.
  - `[ ]` Working tree sạch, đã commit toàn bộ code (gồm C++26) & xóa 2 `.ics` tạm ở root.
  - `[ ]` `ExecTool` chạy process + timeout; `MemorySearchTool` keyword-scored; `FileTool`/`SkillLoader` vá `starts_with`; `adaptive_recovery.md` sửa schema.
  - `[ ]` `FunctionalEvaluator` thực chất + negative tests; `run_eval --mode ollama` mở khóa; `benchmark/tasks.json` đủ 10 task (4-4-2).
  - `[ ]` Đã chạy live benchmark 10 task trên Qwen4 qua `run_eval` và phân tích lỗi.
  - `[ ]` Đủ 4 sơ đồ UML toàn hệ thống (tổng quan + chi tiết).
  - `[ ]` `README.md` cập nhật chính xác 100%; Báo cáo PDF hoàn chỉnh; Video YouTube Unlisted; xác nhận nhóm 4 người & quyền GitHub; kiểm tra giải nén gói ZIP sạch.

---

## Trả lời Trực tiếp 10 Câu hỏi Kết luận

1. **Nếu nộp ngay, dự án dự kiến đạt bao nhiêu điểm?**
   - **Khoảng `68 – 74 / 100` điểm** (ước tính điểm xác nhận: **`71.75 / 100`**, Bonus `0 / +6`) — *với điều kiện nhóm commit toàn bộ working tree hiện tại*. Nếu nộp trực tiếp từ nhánh remote chưa commit thì chỉ đạt **`~55 – 60 / 100`** (mất C++26, Qwen4, R10).
2. **Dự án còn thiếu bao nhiêu yêu cầu bắt buộc?**
   - Trên 14 nhóm yêu cầu chính thức bắt buộc (Mục 5): **4 nhóm đang FAIL** (Root Build/Git hygiene, Benchmark 10 task, Hồ sơ nộp bài README/PDF/Video, và `ExecTool` trong nhóm 5 tool cơ bản) và **5 nhóm đang PARTIAL** (`MemorySearchTool` + `FileTool`, `Skill` schema/path, `FunctionalEvaluator`, Strategy trong `run_eval`, và bộ 4 sơ đồ UML toàn hệ thống).
3. **Module nào hiện yếu nhất?**
   - **Tầng Benchmark / Evaluator & Memory Retrieval của Đỗ Hồng Ân** (`benchmark/tasks.json` mới 2 task fake, `run_eval --mode ollama` bị khóa, `FunctionalEvaluator` chấm false positive, `MemorySearchTool` gây `AGENT-02` `PARTIAL`) — đang chiếm trực tiếp tới **~11 điểm Rubric** chưa lấy được — kế tiếp là **5 file test thiếu trong root CMake & `ExecTool` của Trần Hồng Anh** (đang chặn build mặc định toàn repo).
4. **Thành viên nào còn những công việc cụ thể nào?**
   - **Trần Hồng Anh:** `REM-101` (5 file test thiếu), `REM-201` (`ExecTool` process + timeout), `REM-202` (`lexically_relative` + `adaptive_recovery.md`), `REM-302` (dọn `skill/` & file 0 byte), `REM-701` (Class & Component UML).
   - **Đỗ Hồng Ân:** `REM-301` (`FunctionalEvaluator` + Strategy), `REM-502` (`run_eval --mode ollama`), `REM-601` (10 benchmark tasks 4-4-2), `REM-602` (chạy live 10 task), `REM-204` (`MemorySearchTool` keyword-scored), `REM-203` (RFC 5545 folding).
   - **Trương Hoàng Huy:** Review/commit working tree `scheduler_core` (`REM-102`), `REM-401` (CMake C++26 check + ASan `scheduler_core`), `REM-701` (2 Sequence UMLs), `REM-503` (`maxDailyStudyMinutes`).
   - **Võ Hoàng Nam:** Commit chọn lọc 6 nhóm R06 (`REM-102`), sửa `-Werror` `tests/deadline_extractor` (`REM-103`), hỗ trợ Ân nối `create_llm_client` vào `run_eval.cpp` (`REM-502`/`REM-602`), viết lại `README.md` (`REM-702`), biên tập PDF & điều phối Video/ZIP (`REM-703`, `REM-704`), tùy chọn `REM-501` (`StepEvent::thought`).
5. **R06 đã thực sự hoàn thành chưa?**
   - **Có — đã hoàn thành 100% ở mức Production & Demo-Ready** (36/36 live Qwen4 `91.67%` PASS, 0 FAIL, Native Tool Calling + JSON dual-mode, 13/13 regression, 38/38 unit tests, 0 warnings, WSL ASan/UBSan/LSan 0 lỗi/0 leak). Việc duy nhất còn lại thuộc Nam ở nhánh code chỉ là sửa nhỏ `-Werror` ở `tests/deadline_extractor/CMakeLists.txt` và tùy chọn `StepEvent::thought` (`+0.5đ`).
6. **Có cần tiếp tục đầu tư vào R06 text không?**
   - **KHÔNG.** R06 text đã đạt trần điểm (`C2 = 5/5`, `B2 = 4/4`, `B3 = 4/4`, `A4 = 5/5`). Mọi nỗ lực đầu tư thêm vào R06 text sẽ không tăng điểm Rubric mà làm lãng phí thời gian khỏi đường găng Benchmark (`+9.5đ`), Documentation/Video (`+12.5đ`) và Root Build.
7. **Vision có phải blocker bắt buộc không?**
   - **Không phải blocker kiến trúc, nhưng cần 1 bằng chứng live Multimodal để bảo vệ trọn vẹn REQ-02.** Interface multimodal + Base64 + `OllamaClient` đã hoạt động và từng được chứng minh live trên `qwen3.8:27b` (`LIVE-12`) và `moondream`. Khi demo với Qwen4 Strata (`VISION_MODE=off`), nhóm chỉ cần giữ capability guard + dùng `moondream` (hoặc chạy thử nghiệm Vision cô lập trên Strata theo Mục 8 của `R06_QWEN4_FINAL_ACCEPTANCE.md`).
8. **Điều kiện để đạt 90 điểm là gì?**
   - Hoàn thành trọn vẹn **8 task P0 còn mở** (`REM-101`, `REM-102`, `REM-301`, `REM-502`, `REM-601`, `REM-602`, `REM-702`, `REM-703`, `REM-704`) + **2 task P1 có tỷ suất cao nhất** (`REM-701` 4 UMLs `+2.5đ` và `REM-204` `MemorySearchTool` / `REM-202` `+1.0đ`): ước tính đạt **`92 – 95 / 100`**.
9. **Điều kiện để hướng tới 100 điểm là gì?**
   - Đạt đủ 90+ ở trên + hoàn thiện nốt `REM-201` (`ExecTool` thật `+1.25đ`), `REM-501` (`StepEvent::thought` `+0.5đ`), sạch toàn bộ `REM-603` (clean Debug+Release full CTest) → đạt **`96 – 98 / 100`** điểm cơ bản; sau đó nếu còn dư >= 2 ngày mới làm trên nhánh phụ **Bonus `REM-801` (Vector Search `/api/embed` + Cosine Similarity, `+2.0đ`)** để chạm mốc **`98 – 100 / 100`**.
10. **Sau audit nên thực hiện task nào đầu tiên?**
    - **Chạy song song ngay 2 task P0 trên đường găng:**
      1. **Trần Hồng Anh làm ngay `REM-101`** (bổ sung 5 file test thiếu để mở khóa `cmake -DBUILD_TESTING=ON`).
      2. **Đỗ Hồng Ân làm ngay `REM-301` → `REM-502`** (viết `FunctionalEvaluator` thực chất + mở khóa `run_eval --mode ollama` nối với `create_llm_client(config)` của Nam).
      3. **Võ Hoàng Nam** đồng thời chốt commit 6 nhóm R06 (`REM-102` phần Nam) và dọn 2 file `.ics` tạm ở gốc repo để khóa sạch baseline trước khi tích hợp `run_eval`.
