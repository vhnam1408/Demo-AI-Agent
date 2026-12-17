# FULL PROJECT AUDIT REPORT — EDUSCHEDULE-AGENT (HCMUS OOP 2026)

- **Ngày kiểm toán:** 14/12/2026
- **Repository:** `E:/AntiGravity/AI Agent/AI-Agent`
- **Branch đang mở:** `feature/r06-latest-integration` (commit HEAD: `fa65006f9f9eac33897f30ef511d9c9c897437cb`, 26 file modified + 7 đường dẫn untracked trong working tree)
- **Toolchain kiểm chứng thực tế:** GCC 16.1.0 (MSYS2 UCRT64), CMake 4.3.3, CTest 4.3.3, Ninja 1.13.2, Python 3.14.5, libcurl 8.20.0, SQLite3 (MSYS2 UCRT64)
- **Giới hạn nguồn đối chiếu:** Hai tệp gốc `OOP Project 2026 AI Agent(3).docx` và `PROJECT PLAN — EduSchedule-Agent.docx` **không tồn tại** trong workspace `E:/AntiGravity/AI Agent` cũng như `E:/AntiGravity/Archive`. Báo cáo này sử dụng đặc tả chính thức, rubric 100 điểm và quy ước kiểm toán đã cung cấp trong yêu cầu kiểm toán, kết hợp đối chiếu chéo với mã nguồn, lịch sử Git và tài liệu nội bộ trong `docs/`.

---

## Executive Summary

**EduSchedule-Agent** không phải là một đồ án hình thức hay skeleton rỗng. Nhóm đã đầu tư nghiêm túc vào kỹ thuật C++ hiện đại (C++17/20/23/26 biên dịch thật trên GCC 16.1.0), thiết kế tách tầng sạch sẽ (`AgentLoop` hoàn toàn không biết `HarnessRunner`, `ToolRegistry` thực thi chính sách Default-Deny, `OllamaClient` dùng RAII với `std::expected`), và đặc biệt là tầng nghiệp vụ lập lịch bằng C++ thuần (`Scheduler` + `ConstraintValidator` + `UrgencySlackPriorityStrategy` + `DeadlineExtractor` + `DeadlineConfirmation` + `SqliteTaskRepository` + `IcsExporter`). Trong quá trình kiểm toán độc lập trên thư mục tạm cô lập, sản phẩm `ai_agent.exe` biên dịch sạch **0 warning** từ mã tự viết với `-Wall -Wextra -Wpedantic`, vượt qua hàng trăm ca kiểm thử đơn vị và tích hợp (CORE-03 7/7, DeadlineExtractor/Confirmation 4/4 với 123 ca, TASK-013 2/2, TASK-025 HTTP 30/30, R05 CLI 25/25, R06 31/31, R11 E2E SQLite→Scheduler→ICS→Trajectory PASS, R13 Hard Verifier 2/2 PASS).

Tuy nhiên, dưới góc độ **Giám khảo chấm đồ án cuối kỳ theo Rubric chính thức**, dự án hiện **CHƯA ĐỦ ĐIỀU KIỆN NỘP BÀI NGAY** nếu không xử lý gấp 5 lỗ hổng tích hợp và hồ sơ nghiệm thu:

1. **Root CMake `BUILD_TESTING=ON` bị gãy ở bước Generate (`exit 1`)** do `CMakeLists.txt:330–399` tham chiếu 5 file test của Trần Hồng Anh chưa được commit vào `tests/`. Giảng viên clone repo và gõ chuẩn `cmake -S . -B build && cmake --build build && ctest` sẽ thất bại ngay lập tức.
2. **Bộ Benchmark chính thức chưa hợp nhất đủ 10 task và `run_eval --mode ollama` đang bị khóa cứng:** `benchmark/tasks.json` mới chỉ có **2 task mẫu dùng `FakeLookupTool`** (`BM-S01`, `BM-S02`), trong khi 4 task trung bình nằm rời ở `benchmark/fixtures/r15.json` và 2 task khó nằm ở `benchmark/r13/`. Nghiêm trọng hơn, `benchmark/run_eval.cpp:252–257` trả lỗi ngay khi gọi `--mode ollama`, còn `FunctionalEvaluator` (`src/harness/evaluator.h:151–162`) chấm đậu hình thức (`hasSuccessfulToolCall || !finalAnswer.empty()`) mà không thực thi `eval_script` hay kiểm chứng trạng thái hệ thống.
3. **Tài liệu nộp bài bị phân mảnh và `README.md` chứa thông tin lỗi thời nghiêm trọng:** `README.md:91–124` vẫn ghi `skills/*.md` là file rỗng 0 byte, `SkillLoader.cpp` rỗng và `benchmark/` chỉ có `.gitkeep` (mâu thuẫn trực tiếp với code thật đã chạy), đồng thời thiếu hướng dẫn cài đặt/chọn model Ollama hoàn chỉnh, thiếu Báo cáo tổng kết PDF, thiếu sơ đồ UML tổng thể chuẩn (mới chỉ có các sơ đồ cục bộ rải rác, thiếu Sequence Diagram của `HarnessRunner` batch), và chưa có link YouTube Demo Unlisted.
4. **`ExecTool` chưa thực thi lệnh hệ thống thực tế theo đề bài:** `src/tools/exec_tool.cpp:76–85` chỉ giả lập 2 lệnh nội bộ C++ (`workspace_info`, `list_files`), không mở tiến trình con, không thu `stdout/stderr` của process và không có cơ chế xử lý process timeout.
5. **Vi phạm & rủi ro quy chế Git / Nhóm:** Có một khoảng nghỉ commit kéo dài **19.91 ngày** trên nhánh chính (`07/11/2026` → `27/11/2026`, vượt ngưỡng tối đa 7 ngày), chênh lệch dòng code nguồn thêm mới giữa thành viên cao nhất (Nam: `40.5%`) và thấp nhất (Ân: `18.8%`) là **21.7 điểm phần trăm** (vượt ngưỡng 20%), nhóm có **4 thành viên** (đề chuẩn quy định 1–3 người, cần xác nhận ngoại lệ của giảng viên), và working tree hiện đang bẩn với **26 file modified chưa commit**.

- **Ước tính điểm nếu nộp nguyên trạng ngay lúc này:** **64 – 70 / 100 điểm** (chưa tính rủi ro bị trừ điểm quy chế Git/nhóm hoặc bị đánh trượt bước build test mặc định).
- **Điểm tiềm năng nếu khắc phục các mục P0/P1 trong 3–5 ngày tới:** **91 – 96 / 100 điểm** (chưa cộng bonus).

---

## 1. PROJECT HEALTH DASHBOARD

| Hạng mục | Kết quả |
| :--- | :--- |
| **Build status** | 🟡 **PARTIAL** — Product `ai_agent.exe` build PASS sạch (`-DBUILD_TESTING=OFF`, 0 warning code tự viết); nhưng cấu hình mặc định `-DBUILD_TESTING=ON` **FAIL** ở bước CMake Generate do thiếu 5 file test trong `tests/`. Ngoài ra `tests/deadline_extractor` bị lỗi `-Werror=array-bounds` của header GCC 16 `<regex>` khi build `-O3` Release (build `Debug` PASS 100%). |
| **Runtime status** | ✅ **PASS (Offline/Mock) / 🔵 UNVERIFIED (Live Ollama)** — Binary `ai_agent.exe` chạy ổn định cả 3 chế độ (`--help`, `--agent`, `--schedule`), xử lý graceful khi Ollama unavailable (trả JSON `llm_error` + exit code `2`, không crash). Máy kiểm toán không chạy sẵn Ollama daemon nên chưa chạy live LLM. |
| **Unit tests** | ✅ **PASS** — Tất cả unit test hiện có trong repo đều PASS: CORE-03 (`scheduler`, `constraint_validator`, `recovery`, `schedule_solver_tool`, `conflict_checker_tool`), `calculator_tool`, `memory_tool`, `sqlite_task_repository`, `web_search_tool`, `ics_exporter_tool`, `task13_parser`, `task17_unit` (84/84), `task21_unit` (39/39), `r06_deterministic` (31/31). |
| **Integration tests** | ✅ **PASS** — `agent_contract`, `agent_foundation`, `task025_unit`, `harness_contract`, `core03_agent_integration`, `task13_client_transport`, `task17_http_integration`, `task025_http` (30/30 khi chạy tại repo root), `r05_cli` (25/25). *(Lưu ý: 2 test Python lỗi nếu đặt thư mục build ngoài cây repo).* |
| **End-to-end tests** | 🟡 **PARTIAL** — E2E C++ với Mock HTTP / Scripted LLM (`r11_sqlite_ics_trajectory` qua 2 phiên SQLite → Scheduler → ICS → Trajectory; `verify_r13.py` qua `ai_agent --schedule`) **PASS 100%**. Chưa có E2E live với Ollama thật trên phiên bản source hiện tại. |
| **OOP compliance** | ✅ **PASS (Mạnh)** — Đủ 4 Design Patterns bắt buộc đúng ngữ cảnh (Strategy, Template Method, Registry, Observer/Hook), tách biệt hoàn toàn `AgentLoop` khỏi `HarnessRunner`, RAII tốt, không có `new`/`delete` thủ công. Thiếu đủ bộ 4 sơ đồ UML tổng hợp. |
| **Modern C++ compliance** | ✅ **PASS (Xuất sắc)** — Vượt ngưỡng mục V: C++17 (>4 kỹ thuật), C++20 (6 kỹ thuật: `concepts`, `std::span`, `std::format`, `std::chrono` calendar, `ranges`, `contains`/`starts_with`), C++23 (`std::expected`, `std::print`), C++26 (`std::views::concat` biên dịch thật với `-std=c++26`). |
| **Functional compliance** | 🟡 **PARTIAL** — `OllamaClient`, `AgentLoop`, `LoopDetector`, `SkillLoader`, `ToolRegistry`, `HarnessRunner`, `Trajectory`, 4/5 nhóm tool cơ bản và >3 tool miền hoạt động thật. Tuy nhiên `ExecTool` chỉ là giả lập liệt kê file nội bộ và `FunctionalEvaluator` chấm hình thức. |
| **Benchmark status** | ❌ **FAIL** — `benchmark/tasks.json` mới có 2 task dễ/trung bình giả lập (`BM-S01`, `BM-S02`); chưa hợp nhất đủ 10 task (4 dễ, 4 trung bình, 2 khó); `run_eval --mode ollama` bị chặn cứng (`exit 1`); chưa có báo cáo phân tích `eval_summary.json` trên 10 task thật. |
| **Git compliance** | 🟡 **PARTIAL (Có vi phạm quy chế)** — Tổng 69 commit trên `HEAD` (76 toàn repo), cả 4 thành viên đều đóng góp C++ source code. Tuy nhiên có khoảng trống **19.91 ngày** không commit (>7 ngày), chênh lệch code thêm mới giữa Nam (`40.5%`) và Ân (`18.8%`) là **21.7%** (>20%), nhóm 4 người cần xác nhận ngoại lệ, và còn 26 file modified chưa commit. |
| **Documentation** | ❌ **FAIL** — `README.md` tự mâu thuẫn với mã nguồn (báo `SkillLoader.cpp` và `skills/*.md` rỗng 0 byte dù đã cài đặt), thiếu hướng dẫn Ollama đầy đủ, thiếu Báo cáo PDF cuối kỳ, thiếu 2/4 sơ đồ UML bắt buộc, thiếu link YouTube Unlisted. |
| **Project Plan progress** | 🟡 **PARTIAL (~73% theo đầu việc cốt lõi)** — Hoàn thành tốt từ G1 đến G5; đang kẹt ở G6 (Benchmark 10 task), G7 (Clean Root Build & Docs Sync) và G8 (Final Report, Video, Packaging). |
| **Estimated score** | **64 – 70 / 100** (hiện trạng nộp ngay) \| **91 – 96 / 100** (sau khi hoàn thành lộ trình P0–P1) |
| **Verified bonus** | **0 / +6 điểm** — Không có GUI Agent (+2), Vector Search chỉ mới có bảng SQL trống chưa có code embedding/cosine (+0), chưa có Multi-agent đa luồng song song (+0). |
| **Demo readiness** | 🟡 **PARTIAL (Chưa an toàn)** — Có thể demo tốt CLI `--schedule` và `--agent` nếu cấu hình sẵn Ollama/Kaggle ngrok và chạy từ gốc repo, nhưng `run_eval` không chạy được với Ollama thật. |
| **Submission readiness** | ❌ **NOT READY** — Working tree chưa commit, root CMake với `BUILD_TESTING=ON` lỗi, thiếu bộ 10 benchmark tasks hoàn chỉnh, thiếu báo cáo PDF, UML đầy đủ và video demo. |
| **Critical issues** | **5 P0 Blockers** & **6 P1 High Issues** (chi tiết tại Mục 3 và Mục 15). |

---

## 2. Kết luận tổng quan

### Phân loại giai đoạn phát triển hiện tại: **MVP (Minimum Viable Product) — Đang chuyển giao lên Release Candidate nhưng bị nghẽn tích hợp**

Dự án đã vượt xa mức *Skeleton*, *Early Development*, *Partial Implementation* hay *Functional Prototype* đơn thuần, bởi vì:

1. **Lõi Framework và Nghiệp vụ đều chạy thật với độ sâu kỹ thuật cao:**
   - Thống kê mã nguồn C++ tự viết (đã loại trừ thư viện bên thứ ba `include/nlohmann/json.hpp` 944 KB, build artifacts và `.ipynb`):
     - `include/`: **9 files — 737 dòng**
     - `src/`: **67 files — 10,415 dòng**
     - `tests/`: **26 files — 6,291 dòng**
     - `benchmark/`: **1 file C++ — 288 dòng** (kèm script kiểm chứng Python và JSON fixtures)
     - **Tổng mã C++ tự viết:** **103 files — 17,731 dòng** (trong đó **11,152 dòng production C++** và **6,579 dòng test/benchmark C++**).
   - Quét toàn bộ 103 file C++ tự viết với biểu thức `TODO|FIXME|STUB|PLACEHOLDER|HACK|XXX` cho kết quả **0 TODO / 0 FIXME / 0 STUB** (các dòng khớp chữ `Todo` đều là hằng enum hợp lệ `TaskStatus::Todo`).
2. **Hai luồng CLI chính (`ai_agent --agent` và `ai_agent --schedule`) đã khép kín từ đầu vào tới đầu ra:**
   - `--agent` nối thật `OllamaClient` → `SkillLoader` → `AgentLoop` → `LoopDetector` → `ToolRegistry` → 11 Tools (`calculator`, `read_file`, `write_file`, `exec`, `web_search`, `task_lookup`, `task_manager`, `task_decomposer`, `memory_save`, `memory_search`, `schedule_solver`, `conflict_checker`, `ics_exporter`).
   - `--schedule` nối thật `DeadlineExtractor` (văn bản & ảnh Base64) → `DeadlineConfirmation` (hỏi xác nhận thiếu năm, sai thứ, khoảng giờ `FixedEvent`, `--resume` / `--answers`) → `SqliteTaskRepository` / `InMemoryTaskRepository` → `AgentLoop` gọi `ScheduleSolverTool` & `ConflictCheckerTool` → `ICSExporterTool` → JSON kết quả kèm StepEvents.

**Tại sao chưa đạt *Release Candidate* hay *Submission Ready*?**
Trong kỹ thuật phần mềm và chấm thi đồ án, tiến độ code (~75–80%) không đồng nhất với điểm nghiệm thu. Một Release Candidate bắt buộc phải: (a) clean checkout và build mặc định thành công bằng một lệnh chuẩn, (b) chạy được công cụ đánh giá benchmark chính thức trên đủ 10 bài toán, và (c) tài liệu `README.md`/Báo cáo/UML khớp 100% với mã nguồn đã commit. Hiện tại cả ba cổng cuối cùng này đều đang mở hoặc gãy.

---

## 3. Top 10 vấn đề quan trọng nhất

*(Sắp xếp giảm dần theo mức độ ảnh hưởng đến khả năng build, điểm Rubric và kết quả bảo vệ đồ án)*

1. **[P0 — Build Blocker] `CMakeLists.txt` gốc thất bại (`exit 1`) khi `BUILD_TESTING=ON` (mặc định của `include(CTest)`):**
   - **Bằng chứng:** `CMakeLists.txt:330–399` khai báo 5 target `task18_exec_dag_test`, `task22_decomposer_bootstrapper_test`, `task26_tool_registry_repository_test`, `task30_file_repo_scheduler_integration_test`, `core02_skill_loader_registry_test`, nhưng cả 5 file `.cpp` tương ứng không tồn tại trong `tests/`.
   - **Hệ quả:** Giảng viên chạy `cmake -S . -B build` sẽ nhận 10 lỗi `Cannot find source file` / `No SOURCES given to target` và không sinh được file build.

2. **[P0 — Rubric D Blocker] Benchmark thiếu số lượng (2/10 task) và `run_eval --mode ollama` bị vô hiệu hóa:**
   - **Bằng chứng:** `benchmark/tasks.json:1–34` chỉ có 2 task mẫu (`BM-S01`, `BM-S02`) dùng tool giả `FakeLookupTool` (`benchmark/run_eval.cpp:65–93`). Khi truyền `--mode ollama`, `benchmark/run_eval.cpp:252–257` in `"chua duoc kich hoat vi chua co bo ToolRegistry tool that dung chung"` và thoát với mã lỗi `1`.
   - **Hệ quả:** Mất phần lớn hoặc toàn bộ **15/15 điểm mục D (Benchmark)** nếu không nối `ToolRegistry` thật vào `run_eval` và không gộp đủ 10 task (4 dễ, 4 trung bình, 2 khó).

3. **[P0 — Rubric D/C Flaw] `FunctionalEvaluator` và `VLMEvaluator` chấm đậu giả tạo (False Positive nghiêm trọng):**
   - **Bằng chứng:** Tại `src/harness/evaluator.h:146–164`, `FunctionalEvaluator::evaluate()` bỏ qua hoàn toàn trường `task.eval_script` và kết luận:
     ```cpp
     result.passed = hasSuccessfulToolCall || !trajectory.getFinalAnswer().empty();
     ```
     Nghĩa là chỉ cần Agent trả lời bất kỳ chuỗi khác rỗng (kể cả trả lời sai hoàn toàn `15 + 17 = 999` và không gọi tool nào!), miễn không crash là `FunctionalEvaluator` chấm **PASSED (`score = 1.0`)**. Tương tự, `VLMEvaluator` (`src/harness/evaluator.h:183–189`) chỉ kiểm tra `!finalAnswer.empty() && isSuccess()`.
   - **Hệ quả:** Giám khảo kiểm tra code hoặc hỏi phản biện về negative test của Evaluator sẽ trừ nặng điểm Evaluator và Strategy Pattern.

4. **[P0 — Rubric E Blocker] `README.md` lỗi thời nghiêm trọng, tự phủ nhận tính năng đã có và thiếu báo cáo/UML/video nộp bài:**
   - **Bằng chứng:** `README.md:91–124` tuyên bố `skills/*.md` là placeholder **0 byte**, `SkillLoader.cpp` rỗng gây lỗi linker `undefined reference`, và `benchmark/` chỉ có `.gitkeep`. Thực tế `skills/*.md` đã có 4 file (1.5 KB – 4.0 KB), `SkillLoader.cpp` dài 256 dòng chạy tốt, `benchmark/run_eval.cpp` đã có. Đồng thời repo chưa có Báo cáo PDF, chưa có video YouTube Unlisted, và thiếu 2/4 sơ đồ UML bắt buộc.
   - **Hệ quả:** Mất nặng điểm trong **15 điểm mục E (Tài liệu)** và gây hiểu lầm cho người chấm rằng dự án chưa làm Skill System (5 điểm mục C).

5. **[P0 — Git Hygiene Blocker] Working tree đang có 26 file modified và 7 đường dẫn untracked chưa được commit/đồng bộ:**
   - **Bằng chứng:** `git status --short` cho thấy các bản sửa quan trọng nhất của R05/R06/R09/R10 (`CMakeLists.txt`, `agent_loop.*`, `agent_cli.cpp`, `schedule_cli.cpp`, `scheduler.cpp` C++26 `views::concat`, `web_search_tool.cpp`, `benchmark/r13/`, `docs/R09.md`, `docs/R10_Tool_Registry.md`, `kaggle/`) vẫn nằm local, chưa commit vào Git. Ngoài ra gốc repo đang vương 3 file rác `.ics` (`CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`, `task24_schedule.ics`).
   - **Hệ quả:** Nếu giảng viên chấm trên GitHub remote, hàng loạt tính năng (bao gồm cả C++26 `std::views::concat` và R10 domain CLI) **không hề tồn tại trên remote**!

6. **[P1 — Rubric C Gap] `ExecTool` không thực thi lệnh shell/process thực tế và thiếu timeout:**
   - **Bằng chứng:** `src/tools/exec_tool.cpp:63–91` không dùng `_popen`/`CreateProcess`/`fork+exec`, mà chỉ `if (command == "workspace_info")` hoặc `if (command == "list_files")` bằng `std::filesystem::directory_iterator`.
   - **Hệ quả:** Không đáp ứng đúng bản chất tool `exec` (chạy lệnh hợp lệ, thu `stdout`/`stderr`, xử lý lỗi & timeout) trong 5 nhóm tool cơ bản (10 điểm mục C).

7. **[P1 — Git Policy Violation] Khoảng cách commit 19.91 ngày, chênh lệch LOC 21.7% và quy mô nhóm 4 người:**
   - **Bằng chứng:** Từ commit `8d4d618` (`2026-11-07T12:36:48+07:00`) đến `f5bf31e` (`2026-11-27T10:31:30+07:00`) không có commit nào (**19.91 ngày > 7 ngày**). Thống kê `git log --no-merges --numstat` trên mã nguồn C++/CMake cho thấy Nam chiếm `40.5%` dòng thêm mới trong khi Ân chiếm `18.8%` (chênh lệch `21.7% > 20%`), và Trần Hồng Anh có **0 dòng test** đã commit (`test_add = 0`). Nhóm có 4 thành viên so với quy định 1–3 người.

8. **[P1 — Compiler Compatibility] Lỗi biên dịch `-Werror=array-bounds` trên GCC 16.1.0 ở chế độ Release (`-O3`) cho `tests/deadline_extractor`:**
   - **Bằng chứng:** `tests/deadline_extractor/CMakeLists.txt:24` bật cứng `-Werror` cùng `-O3`, kích hoạt cảnh báo giả (false-positive diagnostic) nổi tiếng của GCC 15/16 bên trong `<bits/regex.h>:99` và `<bits/stl_vector.h>:792` khi inline `std::regex` cùng `nlohmann::json::dump()`, làm gãy hoàn toàn target `task17_extractor` ở chế độ Release.

9. **[P2 — Out-of-tree Test Bug] `find_repo_path()` không tìm được `skills/` và `assets/mock_web_search.json` khi thư mục build đặt ngoài cây repository:**
   - **Bằng chứng:** `src/agent/agent_cli.cpp:260–291` chỉ leo ngược cây thư mục cha từ vị trí `ai_agent.exe` và `cwd`. Khi giảng viên build out-of-tree (ví dụ `cmake -S ./AI-Agent -B /tmp/build-audit`) và `ctest` chạy tại `/tmp/build-audit` hoặc thư mục tạm `tempfile`, `ai_agent.exe` không tìm thấy `skills/` lẫn `assets/mock_web_search.json`, làm **FAIL** 2 bài test `r06_cli_skill_paths` và `available_task025_http` (`web_search` rơi vào `ssl_error` rồi lặp tới `loop_detected`).

10. **[P2 — Security Prefix Bug & Dead Files] Lỗ hổng kiểm tra prefix chuỗi đường dẫn trong `FileToolBase` / `SkillLoader` và các file 0-byte / mồ côi:**
    - **Bằng chứng:** Trong khi `SandboxEnvironment::isPathAllowed` (`src/harness/environment.h:98–105`) đã sửa đúng sang so sánh component bằng `lexically_relative`, thì `FileToolBase::isPathSafe` (`src/tools/file_tool.cpp:82`) và `SkillLoader::load` (`src/agent/SkillLoader.cpp:153`) vẫn dùng `targetStr.starts_with(rootStr)` — cho phép thoát sang thư mục anh em có cùng tiền tố (ví dụ workspace là `C:/work/app` thì `C:/work/app_secret/key.txt` vượt qua `starts_with`!). Ngoài ra repo còn các file 0 byte (`config/*.json`, `src/agent/TaskStatus.cpp`, `skill/*.md`) và code mồ côi không tham gia build (`src/models/Course.cpp`, `src/tools/task_domain.cpp`).

---

## 4. Official Requirements Compliance Matrix

| ID | Yêu cầu chính thức | Status | Evidence (File:Line / Lệnh thực thi) | Missing parts / Vấn đề | Recommendation |
| :--- | :--- | :---: | :--- | :--- | :--- |
| **REQ-01** | Abstraction `LLMClient` tổng quát, hỗ trợ cả text-only và multimodal qua cùng interface | ✅ **PASS** | `include/client/llm_client.h:65–183` (`ChatMessage`, `LLMConfig`, `LLMResponse`, `LLMResult = std::expected<LLMResponse, LLMError>`, `LLMClient::chat()`, `load_image_as_base64()`) | Không có lỗi thiết kế. `AgentLoop` chỉ giữ `std::shared_ptr<LLMClient>`. | Giữ nguyên. |
| **REQ-02** | `OllamaClient` gửi HTTP POST `/api/chat`, Base64 ảnh, cấu hình URL/model/temp/max_tokens, xử lý timeout/conn refused/malformed JSON/HTTP error | ✅ **PASS** | `include/client/ollama_client.h:17–142`, `src/client/ollama_client.cpp:18–567`; kiểm thử `task13_client_transport` PASS, `task17_http_integration` PASS, chạy thử cổng chết `127.0.0.1:59999` trả `llm_error` an toàn (exit `2`). | Chưa chạy live với daemon Ollama + VLM thật ngay trên máy kiểm toán (môi trường không mở Ollama). | Chạy và lưu log live Ollama (text + vision) trước khi bảo vệ. |
| **REQ-03** | `ToolRegistry`: đăng ký động runtime, lookup, lifetime `unique_ptr`, chặn duplicate/unknown, allowlist/denylist, gọi từ Agent | ✅ **PASS** | `src/agent/Tool.h:17–41`, `src/agent/ToolRegistry.h:35–96`, `src/agent/tool_registry.cpp:16–185`; test `r06_deterministic` (`R06-T01..T03`, `T15`) PASS. | Không có vấn đề ở lớp Registry; chính sách Default-Deny rất chặt chẽ. | Khôi phục file `task26_tool_registry_repository_test.cpp` vào `tests/`. |
| **REQ-04** | 5 nhóm Tool cơ bản (`exec`, `read_file`/`write_file`, `web_search`, `memory_save`/`memory_search`, `calculator`) | 🟡 **PARTIAL** | `calculator_tool.cpp`, `file_tool.cpp`, `web_search_tool.cpp`, `memory_tool.cpp` hoạt động thật và PASS toàn bộ unit/HTTP test. Riêng `src/tools/exec_tool.cpp:63–91` chỉ mô phỏng 2 lệnh nội bộ. | 1) `ExecTool` chưa chạy process thật, chưa bắt `stdout`/`stderr`/timeout.<br>2) `FileToolBase::isPathSafe` dùng `starts_with` chuỗi.<br>3) `WebSearchTool` mặc định trong `agent_cli.cpp:425` có `endpointUrl=""` (chỉ chạy offline fallback). | Nâng cấp `ExecTool` chạy lệnh allowlist thật có timeout + bắt stdout/stderr; truyền endpoint mặc định DuckDuckGo hoặc biến môi trường cho `WebSearchTool` trong CLI; sửa `isPathSafe` dùng `lexically_relative`. |
| **REQ-05** | Tối thiểu 3 Tool bổ sung thuộc 3 loại khác nhau (tham khảo OpenClaw / Hermes) | ✅ **PASS** | 6 tool miền thuộc 4 nhóm khác nhau đã cài đặt và đăng ký vào `ToolRegistry` trong `src/agent/agent_cli.cpp:426–451`: `task_lookup` & `task_manager` (CRUD/State), `task_decomposer` (DAG & Workspace Bootstrapper), `schedule_solver` & `conflict_checker` (Constraint Scheduling & Burnout), `ics_exporter` (RFC 5545 Calendar Export). | Mã nguồn và `docs/R10_Tool_Registry.md` chưa ghi tường minh bảng ánh xạ nguồn tham khảo OpenClaw / Hermes cho từng tool. | Bổ sung mục đối chiếu nguồn cảm hứng OpenClaw / Hermes vào `README.md` và Báo cáo PDF. |
| **REQ-06** | `SkillLoader`: đọc `.md` trong `skills/`, >=3 skill tự viết thực chất, chọn theo keyword, inject vào system prompt trước mỗi `run()` | ✅ **PASS** | `src/agent/SkillLoader.h`, `src/agent/SkillLoader.cpp:50–254`, 4 file trong `skills/` (`task_decomposition.md`, `deadline_extraction.md`, `adaptive_recovery.md`, `study_habits_optimization.md`), nối vào `AgentLoop::onStart` (`src/agent/agent_loop.cpp:184–196`). | 1) `SkillLoader::load` dùng `starts_with` chuỗi.<br>2) `adaptive_recovery.md:27` viết sai tên trường JSON mẫu (`"action": "preview_recovery"` thay vì `"operation": "recovery_preview"` của `ScheduleSolverTool` thật!).<br>3) `README.md` vẫn ghi nhầm là `SkillLoader.cpp` rỗng. | Sửa ví dụ JSON trong `skills/adaptive_recovery.md` khớp `ScheduleSolverTool`; sửa `starts_with` thành `lexically_relative`; cập nhật `README.md`. |
| **REQ-07** | `AgentLoop`: parse JSON tool call, giữ conversation history, thực thi tool thật, multi-step ReAct, `max_steps`, xử lý lỗi graceful, không hardcode bypass | ✅ **PASS** | `include/agent/agent_loop.h:76–135`, `src/agent/agent_loop.cpp:44–310`, `src/client/tool_parser.cpp:140–202`; test `task025_unit`, `task025_http` (30/30), `r06_deterministic` (31/31) PASS. | Ở chế độ `--schedule`, `DeadlineExtractor` chạy tiền xử lý trước khi vào `AgentLoop`, và `goal_prefix` nhắc rõ thứ tự gọi `schedule_solver` → `conflict_checker`. Tuy nhiên `--agent` là ReAct tự chủ 100%. | Giữ `--agent` cho benchmark tự chủ multi-step để chứng minh Agent tự chọn thứ tự tool. |
| **REQ-08** | `LoopDetector`: Generic Repeat & Ping-Pong, configurable warning/critical threshold, log cảnh báo, dừng khẩn cấp, reset giữa các lần chạy | ✅ **PASS** | `include/agent/loop_detector.h:48–136`, tích hợp tại `src/agent/agent_loop.cpp:90–101, 115–117, 138`; kiểm chứng qua `r06_test.cpp:102–177` (`R06-T04..T07`, `T14`, `E02`, `E03`). | `criticalPairs()` cho Ping-Pong dùng công thức `max(2, warning, critical/2 + 1)`: khi đặt `warning=2, critical=5`, cả `critical=4` lẫn `critical=5` đều dừng ở 3 cặp (6 bước). Cần giải thích rõ đơn vị "cặp" vs "bước" khi bảo vệ. | Ghi chú rõ công thức quy đổi bước ↔ cặp trong báo cáo. |
| **REQ-09** | `HarnessRunner`, `Trajectory`, `Step`, `StepHook`, `IEvaluator` (`KeywordEvaluator`, `FunctionalEvaluator`), batch eval, success rate, JSON export | 🟡 **PARTIAL** | `src/harness/harness_runner.h`, `src/harness/trajectory.h/.cpp`, `src/harness/evaluator.h`; test `harness_contract` và `run_eval_cli` PASS. | 1) `StepEvent::thought` hiện chỉ gán nhãn tĩnh `"Goi cong cu"` / `"Dua ra dap an"` (`agent_loop.cpp:88`), chưa trích trường `"thought"` nếu model có sinh.<br>2) `FunctionalEvaluator` **không chạy kiểm chứng thực chất**, dẫn tới false positive cho mọi câu trả lời khác rỗng. | Sửa `FunctionalEvaluator` thực thi kiểm chứng trạng thái file/DB/output hoặc chạy oracle C++ thật và thêm negative test chứng minh bắt được đáp án sai. |
| **REQ-10** | 4 Design Patterns bắt buộc (Strategy, Template Method, Registry/Factory, Observer/Hook) & 4 Abstraction Layers | ✅ **PASS** | Chi tiết tại Mục 5.2 & 5.3. Tất cả 4 pattern và 4 ranh giới độc lập đều được cài đặt thật và có test chứng minh. | Không có vi phạm kiến trúc. | Vẽ sơ đồ UML phản ánh đúng 4 pattern này. |
| **REQ-11** | 4 sơ đồ UML Mermaid (Class, Sequence Agent run, Sequence Harness batch, Component) có bản tổng quan & bản chi tiết | 🟡 **PARTIAL** | `docs/HEADER_ARCHITECTURE.md:24,52,277` và `docs/TASK-025.md:209,293` chỉ có flowchart và class/sequence cục bộ cho từng phần. | **Thiếu** Class Diagram toàn hệ thống, **thiếu** Sequence Diagram của `HarnessRunner` batch evaluation, **thiếu** Component Diagram tổng thể chuẩn và chưa tách bản tổng quan vs bản chi tiết. | Vẽ mới đủ 4 sơ đồ UML chuẩn khớp code hiện tại (có thể tái sử dụng Component Diagram ở Mục 5.1 báo cáo này). |
| **REQ-12** | Modern C++ Compliance: >=4 C++17 (bảng V), >=2 C++20, >=2 C++23, >=1 C++26 thực sự compile & chạy | ✅ **PASS** | `CMakeLists.txt:16,22,86`, `docs/R09.md`; đã tự biên dịch kiểm chứng lại toàn bộ trên GCC 16.1.0 với `-std=c++23` và `-std=c++26` (`scheduler_core`). | Không thiếu kỹ thuật nào; cần commit `src/scheduler/scheduler.cpp` và `CMakeLists.txt` để C++26 `std::views::concat` có mặt trong Git history. | Commit các thay đổi R09 vào nhánh chính. |
| **REQ-13** | Benchmark tối thiểu 10 task (4 dễ, 4 trung bình, 2 khó) chạy qua `AgentLoop` + báo cáo Success Rate & phân tích lỗi | ❌ **FAIL** | `benchmark/tasks.json` mới có 2 task offline giả (`BM-S01`, `BM-S02`). 4 task trung bình ở `benchmark/fixtures/r15.json` và 2 task khó ở `benchmark/r13/` chưa nối vào `run_eval`; thiếu 4 task dễ chuẩn. | Chưa có bộ 10 task thống nhất chạy qua `HarnessRunner` với tool thật và Ollama thật; chưa có bảng phân tích kết quả thực nghiệm 10 task. | Hợp nhất đủ 10 task vào `benchmark/tasks.json`, mở khóa `--mode ollama` trong `run_eval.cpp`, chạy thật và lập bảng phân tích. |
| **REQ-14** | Quy định Git & đóng góp nhóm (số commit, khoảng cách <=7 ngày, chênh lệch <=20%, tất cả đóng góp source code) | 🟡 **PARTIAL** | 69 commit trên `HEAD` (Nam: 22, Anh: 22, Ân: 14, Huy: 11; non-merge: Nam 15, Anh 11, Ân 10, Huy 7). Cả 4 người đều có >2,700 dòng C++ source thêm mới. | 1) Gap **19.91 ngày** (07/11 → 27/11).<br>2) Nam chiếm 40.5% LOC thêm mới vs Ân 18.8% (lệch 21.7%).<br>3) Trần Hồng Anh thiếu commit file test (`test_add=0` và thiếu 5 file test trong CMake).<br>4) Nhóm 4 người cần xác nhận giảng viên. | Anh commit bổ sung 5 file test; Huy/Ân/Anh thực hiện các task hoàn thiện benchmark/report/evaluator để cân bằng tỷ lệ đóng góp; giải trình rõ với giảng viên. |
| **REQ-15** | Hồ sơ nộp bài: README chuẩn, Báo cáo PDF, Video YouTube Unlisted, quy cách ZIP, không lộ secret | ❌ **FAIL** | Không lộ secret/PAT trong source & git log (đã kiểm tra). Nhưng `README.md` sai hiện trạng, chưa có PDF report, chưa có link YouTube, repo còn file tạm & working tree bẩn. | Thiếu Báo cáo PDF, Video Unlisted, cập nhật README và dọn sạch working tree / root `.ics`. | Hoàn thiện ở Milestone G7–G8 trước hạn nộp. |

---

## 5. Architecture & OOP Review

### 5.1. Kiến trúc thực tế tái dựng từ mã nguồn (Actual Component Diagram)

Dưới đây là sơ đồ Mermaid Component Diagram được tái dựng trực tiếp từ các `#include`, constructor injection và lời gọi hàm thực tế trong `include/`, `src/` và `benchmark/`:

```mermaid
flowchart TB
    subgraph CLI_Entry["Entry Points & Evaluation Runners"]
        MAIN["src/main.cpp<br/>(CLI Router)"]
        ACLI["src/agent/agent_cli.cpp<br/>(--agent mode)"]
        SCLI["src/agent/schedule_cli.cpp<br/>(--schedule mode)"]
        REVAL["benchmark/run_eval.cpp<br/>(Batch Benchmark CLI)"]
    end

    subgraph Agent_Core["agent_core (Static Library - C++23)"]
        ALOOP["AgentLoop<br/>(Template Method + StepHook)"]
        LDET["LoopDetector<br/>(Repeat & Ping-Pong)"]
        TREG["ToolRegistry<br/>(Default-Deny Registry)"]
        SLOAD["SkillLoader<br/>(Keyword Markdown Loader)"]
        TPARSE["tool_parser<br/>(JSON Tool Decision Parser)"]
    end

    subgraph Client_Layer["LLM Client Layer"]
        ILLM["LLMClient (Abstract)<br/>+ ChatMessage / Base64"]
        OLLM["OllamaClient<br/>(libcurl RAII /api/chat)"]
    end

    subgraph Extraction_Gate["Multimodal Extraction & Grounding Gate"]
        DEXT["DeadlineExtractor<br/>(Text/Image Grounding + Schema)"]
        DCONF["DeadlineConfirmation<br/>(Ambiguity & User Confirmation)"]
    end

    subgraph Tools_Layer["ITool Implementations"]
        ITOOL["ITool (Pure Virtual Interface)"]
        BASIC["Basic Tools:<br/>CalculatorTool / JsonCalculator<br/>ReadFileTool / WriteFileTool<br/>ExecTool (Sandbox) / WebSearchTool<br/>MemorySaveTool / MemorySearchTool"]
        DOMAIN_T["EduSchedule Tools:<br/>TaskLookupTool / TaskManagementTool<br/>TaskDecomposerTool (+WorkspaceBootstrapper)<br/>ScheduleSolverTool / ConflictCheckerTool<br/>ICSExporterTool / ValidatedIcsExporter"]
    end

    subgraph Scheduler_Core["scheduler_core (Static Library - C++26)"]
        SCHED["Scheduler<br/>(TopoSort + Greedy Chunking)"]
        CVAL["ConstraintValidator<br/>(Hard Constraints + DFS Cycle)"]
        PSTRAT["PriorityStrategy -> UrgencySlackPriorityStrategy"]
        DAG["DependencyDAG"]
        PSTORE["ScheduleProposalStore<br/>(In-memory Draft Preview)"]
    end

    subgraph Persistence_Models["Domain Models & Persistence"]
        MODELS["Task / Course / TimeSlot / Schedule"]
        IREPO["ITaskRepository (Interface)"]
        MEMREPO["InMemoryTaskRepository"]
        SQLREPO["SqliteTaskRepository + SQLite3 (.db)"]
        ICS["IcsExporter (RFC 5545)"]
    end

    subgraph Harness_Layer["Evaluation Harness Layer"]
        HRUN["HarnessRunner"]
        IEVAL["IEvaluator -> Keyword / Functional / VLM"]
        IENV["IEnvironment -> Native / Sandbox"]
        TRAJ["Trajectory & Step (JSON Serializer)"]
    end

    MAIN --> ACLI
    MAIN --> SCLI
    MAIN --> OLLM
    ACLI --> ALOOP
    ACLI --> TREG
    ACLI --> SLOAD
    ACLI --> OLLM
    SCLI --> DEXT
    SCLI --> DCONF
    SCLI --> ALOOP
    SCLI --> TREG
    REVAL --> HRUN
    REVAL --> ALOOP

    DEXT --> ILLM
    OLLM -.->|implements| ILLM
    ALOOP --> ILLM
    ALOOP *-- LDET
    ALOOP --> TPARSE
    ALOOP o-- TREG
    ALOOP o-- SLOAD
    TREG *-- ITOOL
    BASIC -.->|implements| ITOOL
    DOMAIN_T -.->|implements| ITOOL

    DOMAIN_T --> SCHED
    DOMAIN_T --> CVAL
    DOMAIN_T --> PSTORE
    DOMAIN_T --> IREPO
    DOMAIN_T --> ICS
    BASIC --> IENV
    BASIC --> SQLREPO

    SCHED --> CVAL
    SCHED --> PSTRAT
    SCHED --> DAG
    SCHED --> MODELS
    TREG o-- IREPO
    MEMREPO -.->|implements| IREPO
    SQLREPO -.->|implements| IREPO

    HRUN --> ALOOP
    HRUN --> IEVAL
    HRUN --> IENV
    HRUN --> TRAJ
```

#### Khác biệt giữa kiến trúc dự kiến (Project Plan / Docs) và Implementation thực tế
1. **Hai đường ống thực thi song song (`--agent` vs `--schedule`):** Trong `schedule_cli.cpp`, quá trình trích xuất (`DeadlineExtractor`) và hỏi xác nhận (`DeadlineConfirmation`) diễn ra bằng C++ procedural **trước khi** khởi tạo `AgentLoop`; sau đó `AgentLoop` chỉ được dùng ở chặng cuối để gọi `schedule_solver` và `conflict_checker`. Ngược lại, `agent_cli.cpp` (`--agent`) mới là vòng lặp ReAct thuần túy nhưng lại không gắn `DeadlineExtractor` thành một `ITool`.
2. **Kiến trúc Multi-Agent Planner–Critic chưa tồn tại:** Project Plan dự kiến Võ Hoàng Nam phụ trách phối hợp Planner–Critic (Milestone G6), nhưng trong mã nguồn hiện tại chỉ có một `AgentLoop` đơn luồng duy nhất.
3. **Vector Search chỉ dừng ở DDL SQLite:** `memory_tool.cpp:126–134` có tạo bảng `memory_embeddings`, nhưng không hề có lớp hay hàm C++ nào gọi API `/api/embed` của Ollama hay tính Cosine Similarity; `MemorySearchTool` chỉ dùng truy vấn SQL `LIKE '%query%'`.
4. **Một số lớp domain ban đầu bị bỏ lại (Dead/Unintegrated Code):** `TaskDomain` (`src/tools/Task_domain.h`, `src/tools/task_domain.cpp`) và `Course::isValid()` (`src/models/Course.cpp`) đã bị thay thế trên thực tế bởi `ITaskRepository` (`InMemoryTaskRepository` / `SqliteTaskRepository`) và không còn nằm trong `CMakeLists.txt`. Ngoài ra `src/harness/trajectory.h` đang gộp cả `Trajectory` lẫn `IcsExporter` trong cùng một file header/source — gây coupling ngược nhẹ khi `ics_exporter_tool.cpp` phải `#include "../harness/trajectory.h"`.

### 5.2. Đánh giá nguyên lý OOP & SOLID

- **Encapsulation & Invariants (Tốt):** Các lớp hạ tầng và dịch vụ (`OllamaClient`, `AgentLoop`, `LoopDetector`, `ToolRegistry`, `SkillLoader`, `Scheduler`, `ConstraintValidator`, `Trajectory`, `SqliteTaskRepository`) đều đóng gói dữ liệu ở `private`, kiểm tra bất biến ngay tại constructor (ném `std::invalid_argument` khi `max_steps < 1`, ngưỡng `LoopDetector` sai, `DailyStudyWindow` không hợp lệ, hoặc con trỏ dependency `nullptr`). Các kiểu dữ liệu thuần (`Task`, `TimeSlot`, `StepEvent`, `LLMConfig`) dùng `struct` công khai kèm hàm `isValid()` — hợp lý trong C++ hiện đại.
- **Inheritance, Polymorphism & Virtual Destructors (Đạt chuẩn 100%):** Kiểm tra toàn bộ 6 base class đa hình (`LLMClient`, `ITool`, `ITaskRepository`, `PriorityStrategy`, `IEvaluator`, `IEnvironment` và `AgentLoop`): **100% đều khai báo `virtual ~ClassName() = default;`**; các lớp dẫn xuất dùng từ khóa `override` và `final` nhất quán; không có hiện tượng object slicing.
- **RAII & Object Ownership (Rất tốt):** Không có bất kỳ lệnh `new` hay `delete` trần nào trong toàn bộ 11,152 dòng code production. Tài nguyên C (`CURL*`, `curl_slist*`, `sqlite3*`, `sqlite3_stmt*`, `std::FILE*`) đều được bọc trong `std::unique_ptr` với custom deleter `noexcept` (`OllamaClient`, `WebSearchTool`, `MemoryTool`, `SqliteTaskRepository`, `IcsExporter`). Quan hệ sở hữu vs mượn được phân định rõ: `ToolRegistry` sở hữu `std::unique_ptr<ITool>`, `AgentLoop` chỉ mượn `ToolRegistry*` và `const SkillLoader*`, `HarnessRunner` dùng RAII guard cục bộ (`HookReset`, `TeardownGuard`) để tự gỡ `StepHook` và gọi `teardown()` ngay cả khi `agent.run()` ném ngoại lệ (`src/harness/harness_runner.h:121–132`).
- **Const-correctness (Tốt):** Sử dụng `const`, `noexcept`, `[[nodiscard]]` và overload cặp `findTool() / findTool() const` rất chuẩn mực.
- **SOLID:**
  - *SRP:* Nhìn chung tốt; chỉ có 2 điểm vi phạm nhẹ cần lưu ý là `src/harness/trajectory.h/.cpp` ôm cả `Trajectory` lẫn `IcsExporter`, và `ToolRegistry::syncToolResultToRepository()` (`src/agent/tool_registry.cpp:210–255`) chứa logic bóc JSON nghiệp vụ của `subtasks`/`tasks`.
  - *OCP & DIP:* Rất tốt ở `AgentLoop` (mở rộng tool và skill không cần sửa `AgentLoop`), `Scheduler` (nhận `std::shared_ptr<const PriorityStrategy>` và `ConstraintValidator`), và `DeadlineExtractor` (nhận `LLMClient&`).
  - *LSP:* Tuân thủ tốt trên toàn bộ cây kế thừa (`OllamaClient` / `MockLLMClient`, các `ITool`, `InMemoryTaskRepository` / `SqliteTaskRepository`). Chỉ lưu ý `NativeEnvironment` cho phép mọi đường dẫn nhưng bị `ExecTool` từ chối chạy vì `!isSandbox()` — đây là kiểm tra bảo mật chủ đích qua hàm `isSandbox()` của interface, không phá vỡ hợp đồng LSP.

### 5.3. Bảng kiểm toán 4 Design Patterns bắt buộc

| Pattern | Context | File:Line | Implementation thực tế | Bằng chứng sử dụng | Vấn đề tồn tại | Status |
| :--- | :--- | :--- | :--- | :--- | :--- | :---: |
| **1. Strategy** | Hệ phân cấp `IEvaluator` chấm điểm Benchmark (+ ứng dụng phụ `PriorityStrategy` trong `Scheduler`) | `src/harness/evaluator.h:42–191` (`IEvaluator`, `KeywordEvaluator`, `FunctionalEvaluator`, `VLMEvaluator`);<br>`src/scheduler/priority_strategy.h:45–81` | `IEvaluator` là abstract interface có `evaluate(const Trajectory&, const BenchmarkTask&) const = 0`. `HarnessRunner` giữ `std::shared_ptr<IEvaluator> evaluator_` và gọi đa hình `evaluator_->evaluate(...)` tại `harness_runner.h:171`. | `tests/harness_contract_test.cpp:148,158,215` và `benchmark/run_eval.cpp:279`; `Scheduler` gọi `priorityStrategy_->evaluate()` tại `scheduler.cpp:202,547`. | Cấu trúc OOP của Strategy đúng 100%, nhưng thuật toán bên trong `FunctionalEvaluator` và `VLMEvaluator` còn sơ sài (chưa chạy `eval_script` / VLM thật), và `run_eval.cpp:279` đang hardcode `KeywordEvaluator` thay vì chọn strategy theo `task.eval_type`. | 🟡 **PARTIAL** |
| **2. Template Method** | Khung thuật toán vòng lặp ReAct trong `AgentLoop::run()` | `include/agent/agent_loop.h:101, 107–115`;<br>`src/agent/agent_loop.cpp:44–127` | `AgentLoop::run()` là hàm **non-virtual** cố định khung thuật toán: `onStart()` → lặp `1..max_steps_`: `observe()` → `think()` (gọi `parseDecision()`) → kiểm lặp `LoopDetector` → `isTerminal()` → `act()` → `reportStep()` → `finish()`/`onFinished()`. Tất cả 7 bước con đều là `protected virtual`. | `tests/agent_contract_test.cpp` (`DemoAgent` kế thừa `AgentLoop`, override `parseDecision`/`observe`) và `tests/harness_contract_test.cpp:54–63` (`ThrowingAgent` override `think()`). | Không có lỗi thiết kế. Đúng chuẩn Template Method kinh điển (non-virtual skeleton + protected virtual primitive operations). | ✅ **PASS** |
| **3. Registry / Factory** | Đăng ký, tra cứu, phân quyền và thực thi động Tool trong `ToolRegistry` (+ Factory `create_llm_client` & `AgentFactory`) | `src/agent/ToolRegistry.h:35–96`;<br>`src/agent/tool_registry.cpp:16–161` | Lưu `std::unordered_map<std::string, std::unique_ptr<ITool>> tools_`; `registerTool()` kèm C++20 concept `ToolType`; `findTool()`, `allowTool()`/`denyTool()` và `execute()` tra cứu O(1) qua hash map, hoàn toàn không dùng `if-else`/`switch` theo tên tool trong `AgentLoop`. | `src/agent/agent_loop.cpp:149–182, 255`, `src/agent/agent_cli.cpp:418–465`, `src/agent/schedule_cli.cpp:514–523`. | Không có lỗi. Hỗ trợ mở rộng tool mới mà không chạm vào `AgentLoop`. | ✅ **PASS** |
| **4. Observer / Hook** | Tách rời `HarnessRunner` và CLI logger khỏi `AgentLoop` qua `StepHook` (+ `ToolExecutionHook` ở `ToolRegistry`) | `include/agent/agent_loop.h:54–74, 83`;<br>`src/agent/agent_loop.cpp:129–134`;<br>`src/harness/harness_runner.h:116–124` | `using StepHook = std::function<void(const StepEvent&)>;` được inject qua `agent.setStepHook(...)`. `AgentLoop` phát `StepEvent` đồng bộ cuối mỗi bước mà không biết người nghe là ai. `HarnessRunner` dùng RAII `HookReset` để tự hủy đăng ký khi thoát `runTask()`. | `src/harness/harness_runner.h:116`, `src/agent/agent_cli.cpp:476`, `src/agent/schedule_cli.cpp:529`, `tests/agent_foundation_test.cpp`. | Thiết kế sạch, an toàn lifetime nhờ `HookReset`. (Chỉ hỗ trợ 1 listener tại một thời điểm — phù hợp yêu cầu `step_hook` của đề). | ✅ **PASS** |

*(Ghi chú thêm các Pattern bổ sung có thật trong code: **Proxy/Decorator** tại `PolicyCheckedWebSearch` và `ValidatedIcsExporter` trong `src/agent/agent_cli.cpp:38–50, 163–215` để cưỡng chế chính sách Registry & ConstraintValidator trước khi xuất ICS; **Adapter** tại `JsonCalculator` trong `src/agent/agent_cli.cpp:53–68`; **Repository** tại `ITaskRepository` / `InMemoryTaskRepository` / `SqliteTaskRepository`).*

### 5.4. Kiểm toán 4 Abstraction Layers bắt buộc

1. **`AgentLoop` không biết `Harness` tồn tại:** ✅ **PASS TUYỆT ĐỐI.** Kiểm tra `include/agent/agent_loop.h` và `src/agent/agent_loop.cpp`: chỉ include `client/llm_client.h`, `agent/loop_detector.h`, `agent/Tool.h`, `agent/SkillLoader.h`, `agent/ToolRegistry.h`, `client/tool_parser.h`. Không có bất kỳ `#include`, forward declaration hay tham chiếu nào tới `src/harness/*`.
2. **`Tool` implementations không phụ thuộc `AgentLoop`:** ✅ **PASS.** Kiểm tra toàn bộ `src/tools/*.h` và `src/tools/*.cpp`: không một tool nào include hay gọi `AgentLoop`. *(Lưu ý nhỏ: `ExecTool` và `TaskDecomposer` dùng `IEnvironment` ở `src/harness/environment.h`, và `ICSExporterTool` dùng `IcsExporter` đặt chung trong `src/harness/trajectory.h`, nhưng hoàn toàn không phụ thuộc `AgentLoop` hay `HarnessRunner`).*
3. **`Evaluator` không phụ thuộc cách `Agent` thực thi:** ✅ **PASS.** `src/harness/evaluator.h` chỉ include `trajectory.h` và thư viện chuẩn; hàm `evaluate()` chỉ đọc dữ liệu kết xuất `const Trajectory&` và `const BenchmarkTask&`, không nhận tham chiếu `AgentLoop` hay `LLMClient`.
4. **`LLMClient` đủ tổng quát để thay provider qua implementation mới:** ✅ **PASS.** `AgentLoop` và `DeadlineExtractor` chỉ làm việc với `LLMClient::chat(const std::vector<ChatMessage>&)`. Bằng chứng thực tế là hệ thống đã thay thế `OllamaClient` bằng `MockLLMClient`, `FakeLLM` và `ScriptedLLM` ở hơn 6 bộ test khác nhau mà không sửa một dòng nào trong `AgentLoop` hay `DeadlineExtractor`. *(Ghi chú nhỏ: một trường phụ trong `LLMResponse` tại `include/client/llm_client.h:112` đặt tên `ollama_total_duration_ms`, nên đổi tên trung lập hơn trong tương lai nhưng không ảnh hưởng khả năng thay provider).*

### 5.5. Kiểm toán sơ đồ UML

| Sơ đồ yêu cầu | Hiện trạng trong `docs/` | Đánh giá ký hiệu & Độ khớp code | Status |
| :--- | :--- | :--- | :---: |
| **1. Class Diagram toàn hệ thống** | Mới chỉ có Class Diagram cục bộ của riêng tầng dữ liệu/Scheduler (9 lớp) tại `docs/HEADER_ARCHITECTURE.md:52–101`. Thiếu hoàn toàn `LLMClient`/`OllamaClient`, `AgentLoop`, `LoopDetector`, `ToolRegistry`, `ITool` (11 tools), `SkillLoader`, `HarnessRunner`, `IEvaluator`, `Trajectory`, `ITaskRepository`. | Phần cục bộ dùng đúng ký hiệu composition (`*--`), association (`-->`), multiplicity (`"1"`, `"0..*"`), nhưng thiếu >70% hệ thống. | 🟡 **PARTIAL** |
| **2. Sequence Diagram của một Agent run** | Chưa có Sequence Diagram chuẩn của `AgentLoop::run()`. `docs/HEADER_ARCHITECTURE.md:277–299` là sequence thiết kế ban đầu của `Scheduler::createProposal`, còn `docs/TASK-025.md:209–227` là `flowchart TD`. | Chưa đúng loại biểu đồ `sequenceDiagram` cho chu trình `User/CLI -> AgentLoop -> SkillLoader -> LLMClient -> LoopDetector -> ToolRegistry -> ITool -> StepHook`. | ❌ **FAIL** |
| **3. Sequence Diagram của Harness batch evaluation** | Không tồn tại trong toàn bộ thư mục `docs/` và `README.md`. | Chưa vẽ. | ⚪ **MISSING** |
| **4. Component Diagram** | `docs/HEADER_ARCHITECTURE.md:24–44` chỉ là `flowchart LR` luồng nghiệp vụ khái niệm từ ngày 20/10/2026 (chưa có `OllamaClient`, `HarnessRunner`, `SQLite`, `ICSExporter`, `DeadlineExtractor`). | Không khớp kiến trúc thực tế hiện tại; chưa có bản tổng quan trong báo cáo và bản chi tiết bên ngoài. | 🟡 **PARTIAL** |

---

## 6. Modern C++ Feature Matrix (Phase 5)

**Cấu hình biên dịch thực tế:**
- Root `CMakeLists.txt:16–18`: `CMAKE_CXX_STANDARD 23`, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`.
- Root `CMakeLists.txt:22–27`: Kiểm tra compile-time `check_cxx_source_compiles` bắt buộc hỗ trợ `<expected>` (`std::expected`).
- Root `CMakeLists.txt:86` & `tests/core03/CMakeLists.txt:19`: `set_property(TARGET scheduler_core PROPERTY CXX_STANDARD 26)` — biên dịch thật `scheduler_core` với cờ `-std=gnu++26` / `-std=c++26` trên GCC 16.1.0!
- Liên kết runtime C++23 `<print>` trên MinGW/GCC: `target_link_libraries(... PRIVATE stdc++exp)` (`CMakeLists.txt:118`).

| Feature | Chuẩn C++ thực tế | Phân loại theo Bảng V Đề bài | File:Line tiêu biểu | Mục đích sử dụng thực tế | Được compile | Được sử dụng | Đủ điều kiện |
| :--- | :---: | :---: | :--- | :--- | :---: | :---: | :---: |
| **`std::filesystem`** | C++17 | Bảng V (C++17) | `src/agent/SkillLoader.cpp:137–195`, `src/tools/file_tool.cpp:49–204` | Duyệt thư mục `skills/`, chuẩn hóa đường dẫn `weakly_canonical`, tạo cây thư mục workspace/output | Có | Có | ✅ **Đạt** |
| **`std::variant` + `std::get_if` / `std::holds_alternative`** | C++17 | Bảng V (C++17) | `include/agent/agent_loop.h:32`, `src/agent/agent_loop.cpp:87,104,262` | Biểu diễn kiểu tổng an toàn `AgentDecision = std::variant<ToolCallAction, FinalAnswerAction>` | Có | Có | ✅ **Đạt** |
| **`std::optional`** | C++17 | Bảng V (C++17) | `include/agent/agent_loop.h:58–65`, `src/models/Task.h:19`, `src/agent/SkillLoader.h:35` | Biểu diễn giá trị có thể vắng mặt (`deadline`, `decision`, `tool_result`, `terminal_status`, `Skill`) không dùng magic value | Có | Có | ✅ **Đạt** |
| **Structured bindings (`auto [a, b]`)** | C++17 | Bảng V (C++17) | `src/agent/tool_registry.cpp:68,141`, `src/tools/calculator_tool.cpp:243`, `src/scheduler/scheduler.cpp:512` | Phân rã cặp `[name, tool]` khi duyệt `unordered_map` và `[ptr, ec]` từ `std::from_chars` | Có | Có | ✅ **Đạt** |
| **`std::string_view`** | C++17 | C++17 bổ sung | `src/agent/Tool.h:24–34`, `src/client/tool_parser.cpp:21–37` | Truyền chuỗi chỉ đọc zero-copy xuyên suốt `ITool`, `ToolRegistry`, `SkillLoader`, `tool_parser` | Có | Có | ✅ **Đạt** |
| **`std::from_chars` / `std::clamp` / `[[nodiscard]]`** | C++17 | C++17 bổ sung | `src/tools/calculator_tool.cpp:203,243`, `src/tools/ConflictCheckerTool.cpp:84`, `include/client/llm_client.h:24` | Parse số thực/nguyên không cấp phát vùng nhớ, kẹp điểm burnout/hệ số bù, cảnh báo bỏ quên giá trị trả về | Có | Có | ✅ **Đạt** |
| *`std::unique_ptr` / `std::shared_ptr`, `std::function` + lambda, `auto` + range-for, pure virtual* | *C++11 (có trong Bảng V)* | *Bảng V (Nền tảng)* | *Toàn bộ `OllamaClient`, `ToolRegistry`, `AgentLoop`, `HarnessRunner`* | *Quản lý RAII, callback `StepHook`, đa hình runtime (ghi nhận đúng chuẩn gốc C++11, không cần tính gian vào quota C++17 vì riêng C++17 chuẩn đã có >=6 kỹ thuật)* | *Có* | *Có* | *✅ Đạt* |
| **Concepts (`concept` + `std::derived_from`)** | **C++20** | **C++20 (#1)** | `src/agent/Tool.h:37–40`, `src/agent/ToolRegistry.h:48–51` | Ràng buộc kiểu tại thời điểm biên dịch `template <ToolType T> void registerTool(std::unique_ptr<T>)` | Có | Có | ✅ **Đạt** |
| **`std::span`** | **C++20** | **C++20 (#2)** | `src/scheduler/scheduler.h:99,104`, `src/harness/trajectory.h:112,118`, `src/client/tool_parser.cpp:72` | Truyền lát cắt mảng liên tiếp không copy (`std::span<const Task>`, `std::span<const IcsEvent>`) | Có | Có | ✅ **Đạt** |
| **`std::format`** | **C++20** | **C++20 (#3)** | `src/harness/trajectory.cpp:126–134, 172–197` | Định dạng chuỗi timestamp UTC `YYYYMMDDTHHMMSSZ` và nội dung lịch `.ics` chuẩn RFC 5545 | Có | Có | ✅ **Đạt** |
| **`std::chrono` Calendar (`year_month_day`, `sys_days`, `hh_mm_ss`)** | **C++20** | **C++20 (#4)** | `src/harness/trajectory.cpp:121–125`, `src/agent/deadline_extractor.cpp:447–450` | Tính toán lịch dương, kiểm tra ngày nhuận (29/02), đối chiếu thứ trong tuần và tách giờ UTC | Có | Có | ✅ **Đạt** |
| **`std::ranges` / `std::views` (`filter`, `transform`)** | **C++20** | **C++20 (#5)** | `src/scheduler/scheduler.cpp:597–605` | Pipeline lọc phiên `Planned`/`Completed` và ánh xạ sang `const TimeSlot&` không tạo mảng tạm | Có | Có | ✅ **Đạt** |
| **`starts_with` / `ends_with` & `unordered_map::contains`** | **C++20** | **C++20 (#6)** | `src/agent/agent_loop.cpp:278–285`, `src/agent/tool_registry.cpp:27,45` | Kiểm tra tiền tố/hậu tố chuỗi JSON/Markdown và tra khóa bảng băm gọn sạch | Có | Có | ✅ **Đạt** |
| **`std::expected` / `std::unexpected`** | **C++23** | **C++23 (#1)** | `include/client/llm_client.h:128`, `src/harness/trajectory.h:76`, `src/harness/harness_runner.h:218` | Xử lý lỗi có kiểu tường minh cho HTTP Client, JSON Tool Parser, DeadlineExtractor và File I/O | Có | Có | ✅ **Đạt** |
| **`std::print`** | **C++23** | **C++23 (#2)** | `src/harness/trajectory.cpp:7, 219` | Ghi trực tiếp nội dung lịch `.ics` nhị phân (`\r\n`) ra `std::FILE*` không qua `std::ostream` | Có | Có | ✅ **Đạt** |
| **`std::views::concat`** | **C++26** | **C++26 (#1)** | `src/scheduler/scheduler.cpp:607` (`CMakeLists.txt:86` đặt `CXX_STANDARD 26`) | Nối lười (lazy concatenation) hai view khác kiểu (`fixedSlots` và `studySlots`) trong `Scheduler::findAvailableSlots` mà không cấp phát vector trung gian | **Có (`-std=c++26`)** | **Có** | ✅ **Đạt** |

> **Kết luận Phase 5:** Đạt tuyệt đối yêu cầu đề bài (**6+ kỹ thuật C++17 chuẩn, 6 kỹ thuật C++20, 2 kỹ thuật C++23, 1 kỹ thuật C++26**). Tất cả đều nằm trong luồng chạy chính của chương trình, không có conditional compilation bỏ qua tính năng, không dùng thư viện ngoài giả danh std. *(Lưu ý duy nhất: `std::views::concat` hiện nằm trong thay đổi modified của `src/scheduler/scheduler.cpp` và `CMakeLists.txt` — bắt buộc phải `git commit` trước khi nộp!)*

---

## 7. Build, Runtime & Test Results (Phase 2)

Toàn bộ quá trình kiểm chứng được thực hiện độc lập trong thư mục tạm cô lập ngoài repo (`scratch/build-audit/`), tuyệt đối không chạm vào mã nguồn hay `build/` hiện có của người dùng.

### 7.1. Thông số môi trường kiểm toán
- **OS:** Windows (x86_64, MSYS2 UCRT64)
- **Compiler:** `g++.exe (Rev5, Built by MSYS2 project) 16.1.0` (`libstdc++` đi kèm GCC 16.1.0, hỗ trợ đầy đủ `__cpp_lib_expected`, `__cpp_lib_print`, `__cpp_lib_ranges_concat`)
- **Build Generator:** CMake `4.3.3` + Ninja `1.13.2` + CTest `4.3.3`
- **Dependencies phát hiện tự động:** `CURL 8.20.0`, `SQLite3` (`C:/msys64/ucrt64/include/sqlite3.h` → bật `EDUSCHEDULE_HAS_SQLITE=1`), `Python 3.14.5`
- **Sanitizers (ASan / UBSan / LSan / TSan):** Đã chạy probe `g++ -fsanitize=address` và `g++ -fsanitize=undefined`; toolchain MinGW-w64 UCRT64 trên Windows báo `cannot find -lasan` / `cannot find -lubsan` (giới hạn chuẩn của GCC trên Windows, **thuộc về môi trường toolchain**, không phải lỗi mã nguồn).

### 7.2. Kết quả Build & Kiểm thử thực tế

| Lần chạy / Suite | Lệnh thực thi chính | Kết quả thực tế | Phân loại nguyên nhân lỗi (nếu có) |
| :--- | :--- | :--- | :--- |
| **1. Root CMake mặc định (`BUILD_TESTING=ON`)** | `cmake -S . -B build-audit/root-testing-on -G Ninja -DBUILD_TESTING=ON` | ❌ **FAIL (`exit 1`)** — Configure xong nhưng Generate thất bại vì thiếu 5 file `.cpp` test ở dòng 330, 341, 354, 371, 383. | **(2) Cấu hình build / Thiếu file trong Git** (5 file test của Anh chưa được đưa vào repo). |
| **2. Root Product Clean Build (`BUILD_TESTING=OFF` + `-Wall -Wextra -Wpedantic`)** | `cmake -S . -B build-audit/root-product -G Ninja -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic"` → `cmake --build ... -j 4` | ✅ **PASS (`exit 0`)** — Biên dịch đủ 64/64 bước (`libagent_core.a`, `libscheduler_core.a` C++26, `ai_agent.exe` có SQLite3). **0 warning** trên toàn bộ code tự viết (chỉ có 1 deprecation warning `std::is_trivial` ở `nlohmann/json.hpp:16844` khi dịch dưới C++26). | Không có lỗi. Chất lượng mã C++ rất sạch. |
| **3. CLI Smoke & Ollama Unavailable Check** | `ai_agent.exe --help` và `ai_agent.exe --agent --url http://127.0.0.1:59999 --connect-timeout-ms 1000 --goal "Tinh 1 + 1"` | ✅ **PASS** — `--help` trả `exit 0`. Khi cổng 59999 không có Ollama, chương trình dừng sau 1008 ms, ghi JSON hợp lệ với `"status": "llm_error"`, `"terminal_status": "llm_error"` và trả `exit 2` đúng hợp đồng. | Không có lỗi. Xử lý mất kết nối an toàn. |
| **4. CORE-03 Suite (C++26 Scheduler & Tools)** | `cmake -S tests/core03 -B build-audit/core03` → `ctest --output-on-failure` | ✅ **PASS (7/7 — 100%, 1.31s)** — `scheduler_test`, `constraint_validator_test`, `recovery_test`, `schedule_solver_tool_test`, `conflict_checker_tool_test`, `core03_demo`, `core03_agent_integration_test`. | Không có lỗi. |
| **5. TASK-013 Suite (Multimodal Client & Tool Parser)** | `cmake -S tests/task013 -B build-audit/task013` → `ctest --output-on-failure` | ✅ **PASS (2/2 — 100%, 3.13s)** — `task13_parser` và `task13_client_transport` (HTTP mock). | Không có lỗi. |
| **6. Deadline Extractor & Confirmation (`Release` vs `Debug`)** | `cmake -S tests/deadline_extractor ... -DCMAKE_BUILD_TYPE=Release` vs `Debug` → `ctest` | 🟡 **Release: FAIL compile** (`-Werror=array-bounds` bên trong header GCC 16 `<bits/regex.h>`).<br>✅ **Debug: PASS (4/4 — 100%, 4.22s)**: `task17_unit` (84/84), `task17_http_integration` (8/8), `task17_live_criteria` (10/10), `task21_unit` (39/39). | **(2) Cấu hình build + (4) Compiler GCC 16 `-O3` diagnostic** (dùng `-Werror` quá gắt trên `std::regex` ở `-O3`). |
| **7. R06 Partial Regression Suite (11 nhóm)** | `cmake -S tests/r06/regression -B build-audit/r06-reg` → `ctest` | 🟡 **Out-of-tree CWD: 9/11 PASS, 2 FAIL** (`available_task025_http`, `r06_cli_skill_paths`).<br>✅ **Chạy `agent_http_test.py` từ gốc repo: 30/30 PASS (`exit 0`)**. Các nhóm `agent_contract`, `agent_foundation`, `task025_unit`, `harness`, `core03_agent`, `web_search_tool`, `ics_exporter_tool`, `r05_cli` (25/25), `r06_deterministic` (31/31) đều **PASS**. | **(1) Mã nguồn `find_repo_path()` trong `agent_cli.cpp:260`** không tìm thấy `skills/` và `assets/` khi binary nằm ở thư mục build ngoài cây repo và `cwd` là thư mục tạm. |
| **8. Standalone Tools, SQLite, R11 E2E & R13 Hard Benchmark** | Biên dịch & chạy `calculator_tool_test`, `memory_tool_test`, `sqlite_task_repository_test`, `r11_sqlite_ics_trajectory_test`, `run_eval` + `run_eval_cli_test.py`, `verify_r13.py` | ✅ **PASS 100% tất cả 6 chương trình:**<br>- `calculator_tool_test`: PASS<br>- `memory_tool_test`: PASS<br>- `sqlite_task_repository_test`: PASS<br>- `r11_e2e`: PASS (2 phiên SQLite → Scheduler → ICS → Trajectory 6 bước)<br>- `run_eval` (offline 2 task) & `run_eval_cli_test.py`: PASS<br>- `verify_r13.py` (BM-H01 & BM-H02 × 2 runs): **2/2 PASS** (~135 ms/run). | Không có lỗi ở các module này. |

---

## 8. EduSchedule Domain Logic Review (Phase 6)

### 8.1. Bảng kiểm kê đầy đủ toàn bộ Agent Tools (Cơ bản & Bổ sung)

| Tool (`name()`) | Nhóm chức năng | Nguồn tham khảo | Implementation | Runtime registration (`agent_cli` / `schedule_cli`) | Có thể gọi từ Agent | Test thực tế | Status |
| :--- | :--- | :--- | :--- | :--- | :---: | :--- | :---: |
| `exec` | Cơ bản #1: Thực thi lệnh sandbox | Đề bài chuẩn | `src/tools/exec_tool.cpp:50–91` (chỉ có 2 lệnh giả lập `workspace_info`, `list_files`) | Có (`agent_cli.cpp:424`, Default-Deny, bật qua `--allow-tool exec`) | Có | Thiếu `task18_exec_dag_test.cpp` trong repo | 🟡 **PARTIAL** |
| `read_file` / `write_file` *(tính chung 1 nhóm)* | Cơ bản #2: Đọc/ghi file giới hạn workspace (10 MB cap) | Đề bài chuẩn | `src/tools/file_tool.cpp:48–226` (`FileToolBase`, `ReadFileTool`, `WriteFileTool`) | Có (`agent_cli.cpp:422–423`) | Có | `agent_http_test.py` (`multi-tool`: write → read PASS); thiếu `task30_..._test.cpp` | ✅ **PASS** *(lưu ý bug `starts_with` prefix)* |
| `web_search` | Cơ bản #3: Tìm kiếm tài liệu học tập HTTP + fallback | Đề bài chuẩn (DuckDuckGo Instant Answer JSON + SearXNG/Mock fallback) | `src/tools/web_search_tool.cpp:126–480` (libcurl TLS verify + relevance tokenizer) | Có (`agent_cli.cpp:425`, nhưng constructor mặc định để `endpointUrl=""`!) | Có | `web_search_tool_test.cpp` PASS (cả HTTP mock server, SSL error, timeout, fallback) | 🟡 **PARTIAL** *(CLI chưa truyền URL online mặc định)* |
| `memory_save` / `memory_search` *(tính chung 1 nhóm)* | Cơ bản #4: Bộ nhớ bền vững SQLite | Đề bài chuẩn | `src/tools/memory_tool.cpp:143–349` (SQLite3 prepared statements, `ON CONFLICT DO UPDATE`, `LIKE`) | Có khi truyền `--db` (`agent_cli.cpp:433–434`) | Có | `memory_tool_test.cpp` PASS, `r11_e2e` PASS, `agent_http_test.py` (`sqlite-memory`) PASS | ✅ **PASS** |
| `calculator` | Cơ bản #5: Tính biểu thức số học & hàm bù giờ học | Đề bài chuẩn (+ mở rộng hàm miền học tập) | `src/tools/calculator_tool.cpp:27–400` (Recursive-descent parser `+,-,*,/,%,^`, ngoặc, `compensation_factor`, `adjusted_minutes`) + `JsonCalculator` (`agent_cli.cpp:53`) | Có (`agent_cli.cpp:421, 453`, allowed mặc định) | Có | `calculator_tool_test.cpp` PASS (chia 0, mod 0, đệ quy sâu >64, input không hợp lệ) | ✅ **PASS** |
| `task_lookup` + `task_manager` *(nhóm bổ sung #1)* | Bổ sung Loại 1: Quản lý trạng thái & truy vấn kho công việc (Task State CRUD) | Tham khảo kiến trúc State/Todo Tool của OpenClaw / Hermes | `src/tools/TaskLookupTool.cpp:46–168`, `src/tools/task_management_tool.cpp:24–182` | Có (`agent_cli.cpp:426–427, 247`) | Có | `agent_http_test.py` (`r10-domain`, `schema-task-manager`) PASS | ✅ **PASS** |
| `task_decomposer` *(nhóm bổ sung #2)* | Bổ sung Loại 2: Phân rã đồ án DAG & Khởi tạo cây thư mục học tập (Workspace Scaffolding) | Tham khảo Project Scaffolder / Subtask Planner của OpenClaw / Hermes | `src/tools/task_decomposer.cpp:50–508` (4 mẫu phân rã + `DependencyDAG` + `WorkspaceBootstrapper` sinh 5 file mẫu) | Có (`agent_cli.cpp:428`) | Có | `agent_http_test.py` (`session-a-decompose`) PASS; thiếu `task22_..._test.cpp` | ✅ **PASS** |
| `schedule_solver` + `conflict_checker` *(nhóm bổ sung #3)* | Bổ sung Loại 3: Lập lịch thỏa ràng buộc, phục hồi phiên học lỡ & chấm điểm Burnout | Tham khảo Calendar/Planner Tool + C++ Constraint Engine | `src/tools/ScheduleSolverTool.cpp:129–226`, `src/tools/ConflictCheckerTool.cpp:11–87` | Có (`agent_cli.cpp:249–255` khi có `--db --schedule --planning-end...`; `schedule_cli.cpp:516–518`) | Có | `schedule_solver_tool_test`, `conflict_checker_tool_test`, `core03_agent_integration`, `r05_cli`, `verify_r13.py` đều PASS | ✅ **PASS** |
| `ics_exporter` *(nhóm bổ sung #4)* | Bổ sung Loại 4: Xuất lịch chuẩn iCalendar RFC 5545 kèm link tài liệu tham khảo | Tham khảo Calendar Integration Tool | `src/tools/ics_exporter_tool.cpp:153–311` + `ValidatedIcsExporter` (`agent_cli.cpp:163–215`) | Có (`agent_cli.cpp:430, 449`; `schedule_cli.cpp:520`) | Có | `ics_exporter_tool_test`, `trajectory_ics_test`, `r11_e2e`, `agent_http_test.py` (`r10-ics-valid`) PASS | ✅ **PASS** |

> **Đánh giá riêng:**
> - **5 nhóm tool cơ bản:** Đạt **4.5 / 5** (4 nhóm hoạt động thực chất, an toàn; riêng `exec` mới ở mức liệt kê file trong sandbox, chưa chạy lệnh hệ thống thật).
> - **3 tool bổ sung thuộc 3 loại khác nhau:** **Đạt vượt mức (4 loại nghiệp vụ rõ rệt)**, tất cả đều là `ITool` thực thụ được đăng ký động vào `ToolRegistry` và Agent gọi được qua JSON tool call (không phải helper nội bộ trá hình). Chỉ cần bổ sung ghi chú nguồn tham khảo OpenClaw/Hermes trong tài liệu.

### 8.2. Đánh giá chi tiết các mô-đun miền EduSchedule

1. **Deadline Extraction & Grounding (`src/agent/deadline_extractor.cpp` — 1,092 dòng, `deadline_confirmation.cpp`):** ✅ **Xuất sắc.**
   - Hỗ trợ đồng thời văn bản đề cương và ảnh TKB (PNG/JPEG/WebP kiểm tra magic bytes tại `schedule_cli.cpp:53–66`).
   - **Cơ chế chống bịa đặt (Anti-hallucination) bằng C++:** Với văn bản, `evidence` bắt buộc phải xuất hiện nguyên văn trong nguồn; ngày/giờ được C++ tự bóc lại từ `date_text`/`evidence` chứ không tin timestamp chuẩn hóa của LLM. Nếu thiếu năm (và không truyền `reference_year`), năm 2 chữ số mơ hồ (`26`), sai lệch thứ–ngày (ví dụ thứ Sáu nhưng lịch dương năm 2026 là thứ Bảy), thiếu giờ, hoặc bằng chứng đến từ ảnh (`unverified_visual_evidence`), C++ gắn cờ `NeedsReview`/`Invalid`, **không cấp `TimePoint` tự động**, và buộc đi qua cổng `DeadlineConfirmation` (`--resume` + `--answers`).

2. **Task Decomposition & State (`src/tools/task_decomposer.cpp`, `src/tools/task_management_tool.cpp`):** ✅ **Tốt.**
   - Tạo subtasks với tỷ lệ thời lượng có tổng khớp chính xác `totalEstimatedMinutes` (`task_decomposer.cpp:329–335`), nội suy deadline trung gian, nối cạnh phụ thuộc tuần tự kiểm tra qua `DependencyDAG`, lưu vào `ITaskRepository` và sinh cây thư mục học tập (`README.md`, `docs/requirements.md`, `docs/references.md`, `src/main.cpp`, `reports/final_report.md`) có kiểm tra `environment_->isPathAllowed()`.
   - Hỗ trợ chuyển trạng thái `Todo` / `InProgress` / `Done` (tự về `remainingMinutes = 0`) / `Blocked` / `Cancelled`.

3. **Scheduling Algorithm & Hard Constraint Validation (`src/scheduler/scheduler.cpp`, `constraint_validator.cpp`, `priority_strategy.cpp`):** ✅ **Rất chặt chẽ (C++ kiểm chứng 100% ràng buộc cứng).**
   - **Thuật toán thực tế:**
     1. Kiểm tra tính hợp lệ của đồ thị phụ thuộc qua `ConstraintValidator::validateDependencies` (DFS 3 màu `White/Gray/Black` phát hiện mọi chu trình độ dài bất kỳ tại `constraint_validator.cpp:408–440`) + sắp xếp Topo bằng thuật toán **Kahn (`indegree` + `std::deque`)** trong `Scheduler::topologicalOrder` (`scheduler.cpp:481–535`). *(Lưu ý nhỏ: `DependencyDAG::addDependency` chỉ chặn trực tiếp tự khuyên và chu trình 2 đỉnh `A<->B`, nhưng chu trình >=3 đỉnh vẫn bị bắt hoàn toàn bởi cả DFS 3 màu lẫn Kahn `order.size() != tasks.size()`).*
     2. Lọc các task đủ điều kiện (`Todo`/`InProgress`, thời lượng hợp lệ, trừ phần `Planned` tương lai đã có để không xếp trùng).
     3. Vòng lặp Greedy theo mức độ sẵn sàng (Readiness): ở mỗi bước chỉ lấy tập `ready` (mọi dependency đã `satisfied`), chấm điểm bằng `PriorityStrategy::evaluate` (`importance`, `urgency = 1440 / (minUntilDeadline + 60)`, `slack = timeUntilDeadline - remainingMinutes`), chọn task điểm cao nhất, tính `earliestStart = max(now, max(dependency_end))` và `latestEnd = min(planningEnd, deadline)`.
     4. Quét khoảng trống `findAvailableSlots` theo từng ngày địa phương (`DailyStudyWindow`, mặc định `08:00–22:00 UTC+07`, tức khóa cứng khung ngủ `22:00–08:00`), hợp nhất `FixedEvent` và `StudySession` (`Planned`/`Completed`) bằng C++26 `std::views::concat`, căn biên `slotGranularity` (15 phút) và cắt phiên tối đa `preferredSessionLength` (60 phút).
     5. Kiểm tra kép từng phiên bằng `validateStudySession` và kiểm tra tổng thể cuối cùng bằng `validateSchedule`.
   - **Độ phức tạp thuật toán:**
     - Thời gian: Topo sort $O(V + E)$. Vòng lặp phân bổ chạy tối đa $V$ task; mỗi task duyệt $D$ ngày trong cửa sổ lập lịch và sắp xếp $M$ khoảng bận ($M = |F| + |S|$), kèm kiểm tra va chạm trên từng phiên mới. Tổng thời gian $O\big(V \cdot (V + E + D \cdot M \log M) + S_{\text{total}}^2\big)$, rất nhanh cho quy mô lịch cá nhân hàng trăm task/phiên (< 2 ms).
     - Không gian: $O(V + E + M + S_{\text{total}})$.
   - **Giới hạn của Greedy Heuristic & Phân biệt Infeasible:**
     - Vì thuật toán dùng **Greedy không quay lui (non-backtracking)** và ưu tiên theo heuristic `Urgency + Importance + Slack` (không phải EDF thuần hay ILP/Flow tối ưu), có những trường hợp tồn tại lịch khả thi nhưng Greedy đặt một task `Priority::High` deadline xa chiếm mất khung giờ duy nhất trước deadline gần của một task `Priority::Low`, dẫn đến kết quả `PartiallyScheduled` hoặc `Infeasible`. Code và `ScheduleSolverTool` đã trung thực báo `"No valid complete preview was produced"` thay vì khẳng định chứng minh toán học không tồn tại nghiệm.
     - **Khoảng trống ràng buộc so với Project Plan:** Hệ thống đã khóa khung giờ học trong ngày (`08:00–22:00`, tối đa 14h khung thức) và tính chỉ số cảnh báo quá tải `Burnout score` (0..100 ứng với 2h..6h/ngày trong `ConflictCheckerTool.cpp:64–86`), nhưng **chưa có hard constraint `maxDailyStudyMinutes`** (ví dụ chặn cứng không quá 6h hoặc 8h tự học/ngày ngay trong `Scheduler`/`ConstraintValidator` như `skills/study_habits_optimization.md:5` mô tả).
   - **Đối chiếu 15 kịch bản biên bắt buộc của Phase 6.3:**
     1. *Lịch hoàn toàn khả thi:* ✅ PASS (`scheduler_test.cpp:58–205`, 5 task + 2 lớp học).
     2. *Hai task/session bị trùng thời gian:* ✅ PASS (`constraint_validator_test.cpp:101–105`, `OverlapsStudySession`).
     3. *Dependency cycle:* ✅ PASS (`scheduler_test.cpp:207–223`, `constraint_validator_test.cpp:171–173`).
     4. *Deadline đã quá hạn:* ✅ PASS (`recovery_test.cpp:137–140`, trả `Infeasible`).
     5. *Duration bằng 0:* ✅ PASS (`constraint_validator_test.cpp:54–56`, `scheduler.cpp:139` từ chối `estimatedMinutes <= 0`).
     6. *Duration âm:* ✅ PASS (`Task::isValid()` và `scheduler.cpp:139–145` từ chối).
     7. *Không còn thời gian rảnh:* ✅ PASS (`scheduler_test.cpp:260–271`, `BM-H02` PASS).
     8. *Vượt giới hạn giờ học/ngày:* 🟡 PARTIAL (có chặn ngoài khung ngủ `08:00–22:00` và chấm `Burnout score` tới 100/100 khi >=6h/ngày, nhưng chưa có trần tổng số phút tự học tối đa/ngày trong `SchedulerConfig`).
     9. *Task phụ thuộc chưa hoàn thành:* ✅ PASS (`constraint_validator_test.cpp:139–164, 202–206`, `recovery_test.cpp:155–160`).
     10. *Khung giờ qua nửa đêm:* ✅ PASS (`constraint_validator_test.cpp:58–66, 225–235` — từ chối vượt 22:00 / qua ngày mới, cho phép chạm đúng 24:00 khi cấu hình `end = 24h`).
     11. *Nhiều deadline cùng thời điểm:* ✅ PASS (`Scheduler::rankReadyTasks` tại `scheduler.cpp:552–556` có tie-breaker tất định theo `score` → `deadline` → `task.id` với `std::stable_sort`).
     12. *Task kết thúc đúng deadline:* ✅ PASS (`scheduler_test.cpp:236–252`, `constraint_validator.cpp:139` dùng `session.time.end > *task.deadline` nên chạm đúng mốc `end == deadline` được chấp nhận).
     13. *Hai phiên có thời điểm kết thúc/bắt đầu trùng nhau (`[09:00, 10:00)` và `[10:00, 11:00)`):* ✅ PASS (`constraint_validator_test.cpp:78–81`, khoảng nửa mở `start < other.end && other.start < end`).
     14. *Dữ liệu đầu vào rỗng (`tasks` rỗng):* ✅ PASS (`Scheduler::createProposal` trả `Scheduled` với lịch giữ nguyên; `schedule_cli.cpp:463` trả `no_tasks` exit 3 an toàn).
     15. *Không đủ thời gian hoàn thành toàn bộ nhiệm vụ:* ✅ PASS (`scheduler_test.cpp:236–259` trả `PartiallyScheduled` kèm số phút còn thiếu của từng task, không làm hỏng deadline gốc).

4. **What-if, Preview/Confirm/Commit & Recovery (`ScheduleSolverTool`, `ConflictCheckerTool`, `Scheduler::createRecoveryProposal`):** 🟡 **PARTIAL (Mạnh ở Preview & Recovery, thiếu lệnh Commit/Undo lịch).**
   - Đã có: `recovery_preview` cho phiên `Missed` (giữ nguyên phiên `Missed` làm lịch sử, bảo toàn toàn bộ `FixedEvent` và `StudySession` có `isLocked = true`, không nhân đôi số phút đã có trong các phiên `Planned` còn lại, không tự lùi deadline chính thức), đánh giá `Burnout score`, cờ `"preview_only": true, "requires_confirmation": true, "committed": false`.
   - Còn thiếu so với Project Plan: Hệ thống hiện dừng ở bước xuất bản xem trước JSON (`committed = false`) và xuất `.ics`; **chưa có bảng SQLite lưu `study_sessions` / `fixed_events` kèm thao tác `Commit` lịch nháp vào DB hay `Undo` / `Snapshot` khôi phục phiên bản lịch đã lưu**, và chưa dựng bảng so sánh trực quan Before/After diff cho người dùng.

5. **Memory & SQLite (`src/tools/memory_tool.cpp`, `src/models/sqlite_task_repository.cpp`):** ✅ **PASS.**
   - Bật `PRAGMA foreign_keys = ON;` trên mọi kết nối, dùng `sqlite3_busy_timeout(5000)`, Transaction `BEGIN IMMEDIATE` ... `COMMIT` / `ROLLBACK` (`sqlite_task_repository.cpp:133–167`), 100% dùng Prepared Statements (`sqlite3_prepare_v2` + `sqlite3_bind_*`) chống hoàn toàn SQL Injection (đã có test `T'; DROP TABLE tasks;--` tại `sqlite_task_repository_test.cpp:96`).
   - *Điểm trừ thiết kế nhỏ:* `MemoryTool` tạo bảng `task_dependencies`, nhưng `SqliteTaskRepository` lại lưu danh sách phụ thuộc vào cột chuỗi `dependencies_json` bằng `ALTER TABLE` thay vì dùng bảng quan hệ `task_dependencies`. Dù vậy dữ liệu vẫn bền vững 100% qua nhiều phiên đóng/mở DB.

6. **ICS Export (`src/harness/trajectory.cpp:120–224`, `src/tools/ics_exporter_tool.cpp`):** ✅ **PASS (9/10 chuẩn RFC 5545).**
   - Có đầy đủ `BEGIN:VCALENDAR`, `VERSION:2.0`, `PRODID`, `CALSCALE:GREGORIAN`, `BEGIN:VEVENT`, `UID`, `DTSTAMP`, `DTSTART`, `DTEND` (chuẩn UTC `YYYYMMDDTHHMMSSZ`), `SUMMARY`, `DESCRIPTION`, `END:VEVENT`, `END:VCALENDAR`.
   - Escape đúng `\`, `;`, `,`, `\r\n`, `\n` (`escapeText`); ghi file ở chế độ binary `"wb"` nên giữ đúng dòng kết thúc `CRLF (\r\n)` trên Windows mà không bị nhân đôi thành `\r\r\n` (đã kiểm chứng tại `r11_sqlite_ics_trajectory_test.cpp:207–209`).
   - *Thiếu sót nhỏ duy nhất theo RFC 5545 mục 3.1:* Chưa cài đặt **Line Folding** (gập dòng dài quá 75 octets bằng `\r\n ` khi `DESCRIPTION` chứa nhiều URL tham khảo dài). Phần lớn ứng dụng lịch hiện đại (Google Calendar, Outlook) vẫn import bình thường, nhưng thêm hàm `foldIcsLine(75)` chỉ mất ~15 dòng code để đạt chuẩn RFC 5545 tuyệt đối.

7. **An toàn hệ thống (System Security):** ✅ **Tốt (có 1 lỗi nhỏ cần vá).**
   - Không lộ secret: `LLMConfig` đọc `EDUSCHEDULE_API_USERNAME` / `EDUSCHEDULE_API_PASSWORD` từ biến môi trường, không lưu/in ra log, tắt `CURLOPT_UNRESTRICTED_AUTH` (`0L`) để không rò Basic Auth khi HTTP redirect, bắt buộc HTTPS + TLS verify khi `backend == "kaggle_remote"` (`ollama_client.cpp:87–97, 401–417`).
   - Giới hạn tài nguyên: JSON tool response giới hạn 4 MiB / 64 calls (`tool_parser.cpp:12–13`), `ReadFileTool` giới hạn 10 MB (`file_tool.cpp:15`), `CalculatorTool` giới hạn 256 ký tự & độ sâu đệ quy 64 (`calculator_tool.cpp:16–17`), `ExecTool` giới hạn 100 mục thư mục.
   - Chống Prompt Injection từ Skill & Tool output: `AgentLoop::onStart` đóng khung rõ Skill và Tool output là dữ liệu không tin cậy, không thể cấp quyền vượt qua `ToolRegistry` Default-Deny (`agent_loop.cpp:146, 187–194`), đã kiểm chứng bằng test `R06` và `PolicyCheckedWebSearch`.
   - *Lỗ hổng cần vá:* Thay `starts_with` bằng `lexically_relative` trong `FileToolBase::isPathSafe` (`src/tools/file_tool.cpp:82`) và `SkillLoader::load` (`src/agent/SkillLoader.cpp:153`).

---

## 9. Benchmark & Evaluation Review (Phase 7)

### 9.1. Hiện trạng các bài toán Benchmark trong Repository

Yêu cầu chính thức: **Tối thiểu 10 task (4 dễ, 4 trung bình, 2 khó)** đi qua `AgentLoop` + `HarnessRunner`.
Hiện tại dữ liệu benchmark đang **bị chia cắt ở 3 nơi khác nhau** và chưa tạo thành bộ 10 task chạy thật:

| Task ID | Nguồn file hiện tại | Difficulty | Công cụ / Luồng thực thi | Expected Result | Actual Result (Kiểm toán thực thi) | Evaluator sử dụng | Status | Failure / Issue Reason |
| :--- | :--- | :---: | :--- | :--- | :--- | :--- | :---: | :--- |
| `BM-S01` | `benchmark/tasks.json` | Easy | `OfflineAgent` + `ScriptedLLM` + `FakeLookupTool` (`lookup`) | Trả lời chứa `"Thong tin T1"` sau 2 bước | Offline: **PASS** (2 steps, score 1.0). Live Ollama: **FAIL (`exit 1`)** | `KeywordEvaluator` | 🟡 **PARTIAL** | Chỉ là task mẫu dùng tool giả `lookup` và kịch bản đóng sẵn `fake_script`; không chạy được `--mode ollama`. |
| `BM-S02` | `benchmark/tasks.json` | Medium | `OfflineAgent` + `ScriptedLLM` + `FakeLookupTool` (`T1`, `T2` lỗi → phục hồi) | Trả lời chứa `"T1"`, `"T2"` sau 3 bước | Offline: **PASS** (3 steps, score 1.0). Live Ollama: **FAIL (`exit 1`)** | `KeywordEvaluator` | 🟡 **PARTIAL** | Chỉ dùng 1 tool giả `lookup` (không phải kết hợp 2–3 tool thật có điều kiện). |
| *4 Task Easy thật (`BM-01..BM-04`)* | *(Chưa có trong `benchmark/`)* | Easy | Dự kiến: `calculator`, `read_file`/`write_file`, `task_lookup`, `memory_save` | — | **Chưa chạy (0/4)** | — | ⚪ **MISSING** | Chưa được biên tập vào `benchmark/tasks.json`. |
| `BM-05` | `benchmark/fixtures/r15.json` & `expected.json` | Medium | `read_file` → `schedule_solver` → `conflict_checker` | Đọc `valid_request.json`, xếp A trước B (60p + 60p), không xung đột | **Chưa chạy qua `run_eval`** (chỉ có đặc tả JSON fixture, chưa có wiring trong `run_eval.cpp`) | Khai báo `functional` (`eval_script: ""`) | 🟡 **PARTIAL** | Chưa tích hợp vào `benchmark/tasks.json` & `run_eval.cpp`; `FunctionalEvaluator` chưa kiểm chứng được `expected.json`. |
| `BM-06` | `benchmark/fixtures/r15.json` & `expected.json` | Medium | `schedule_solver` → `ics_exporter` (`source=proposal`) | Xuất `study.ics` chuẩn CRLF khớp phiên `Planned` | **Chưa chạy qua `run_eval`** (tương đương luồng đã PASS ở `r11_e2e`) | Khai báo `functional` (`eval_script: ""`) | 🟡 **PARTIAL** | Chưa tích hợp vào `run_eval.cpp`. |
| `BM-07` | `benchmark/fixtures/r15.json`, `bm07_memory.sql` | Medium | `memory_search` → `calculator` (`compensation_factor`) → `calculator` (`adjusted_minutes`) | Tìm bản ghi `uml-02` gần nhất (120→150p), tính hệ số `1.25` và `113` phút | **Chưa chạy qua `run_eval`** | Khai báo `functional` (`eval_script: ""`) | 🟡 **PARTIAL** | Chưa nạp `bm07_memory.sql` vào sandbox DB trong `run_eval.cpp`. |
| `BM-08` | `benchmark/fixtures/r15.json`, `bm08_timetable.png` | Medium | Vision TKB → hỏi xác nhận → `schedule_solver` → `conflict_checker` | Chặn chưa xác nhận ở lượt 1; sau resume xếp `T1` 180p ngoài giờ lớp `08:00–09:00` | **Chưa chạy qua `run_eval`** (tương đương luồng R05 CLI) | Khai báo `functional` (`eval_script: ""`) | 🟡 **PARTIAL** | Luồng multi-turn `--schedule --resume` chưa nối vào `HarnessRunner`. |
| `BM-H01` | `benchmark/r13/bm_h01_recovery.json` + `verify_r13.py` | Hard | `ai_agent --schedule` (`recovery_preview` phiên `S_CODE_MISSED` + dependency `T_UML`) | Phục hồi đủ 120p sau `T_UML`, giữ nguyên `FixedEvent` & phiên khóa, `committed=false` | **Mock HTTP: PASS (2/2 runs, avg 140.5 ms)**. Live Ollama: **UNVERIFIED** | Oracle Python độc lập `check_oracle()` | 🟡 **PARTIAL** | Oracle C++/Python rất chặt, nhưng đi qua `--schedule` (prompt đã gợi ý thứ tự gọi solver → checker) thay vì `--agent` tự quyết thứ tự tool, và chưa gộp vào `run_eval`. |
| `BM-H02` | `benchmark/r13/bm_h02_infeasible.json` + `verify_r13.py` | Hard | `ai_agent --schedule` (lịch kín, thiếu 90p + 120p) | Báo `Infeasible`, `new_sessions = 0`, giữ nguyên lịch gốc, giải thích đúng số phút thiếu | **Mock HTTP: PASS (2/2 runs, avg 130.5 ms)**. Live Ollama: **UNVERIFIED** | Oracle Python độc lập `check_oracle()` | 🟡 **PARTIAL** | Giống `BM-H01`: cần chuyển/bổ sung kịch bản `--agent` tự chủ trên `HarnessRunner`. |

### 9.2. Báo cáo chỉ số Benchmark thực tế (Không tạo số liệu giả)

- **Chế độ `run_eval` chuẩn (`benchmark/tasks.json`):**
  - Tổng số task hiện có trong `tasks.json`: **2 / 10** (thiếu 8 task).
  - Chế độ `--mode offline` (ScriptedLLM + FakeLookupTool): Đã chạy **2**, Thành công **2**, Thất bại **0** → Success Rate Offline mẫu = `2/2 = 100%`, Average Latency = `< 1 ms`, Token usage = `null` (offline không sinh token giả). *Lưu ý: Con số này chỉ kiểm chứng đường ống `HarnessRunner`, KHÔNG được tính là kết quả benchmark năng lực Agent.*
  - Chế độ `--mode ollama` (Live LLM): Đã chạy **0**, Chưa chạy **10**, Lỗi cấu hình/chưa mở khóa: `run_eval` thoát với `exit 1`. **Live Benchmark Success Rate hiện tại: CHƯA XÁC ĐỊNH (`UNVERIFIED / NOT IMPLEMENTED`).**
- **Chế độ `verify_r13.py` (2 task Hard với Mock HTTP Server):**
  - Số task đã chạy: **2** (`BM-H01`, `BM-H02`, mỗi task lặp 2 lần): Thành công **2/2 (100% trên HTTP Mock)**, Average Latency = **135.5 ms**, Conflict count = **0**, Deadline coverage: `BM-H01` đạt `100%` (120/120 phút phục hồi hợp lệ), `BM-H02` phát hiện chính xác bất khả thi (`0` phiên bịa đặt).

### 9.3. Danh sách các bài kiểm thử (Tests) còn thiếu cần bổ sung

| Test ID | Module | Input | Expected Output | Mức độ ưu tiên |
| :--- | :--- | :--- | :--- | :---: |
| `TST-M01..M05` | `ToolRegistry`, `SkillLoader`, `ExecTool`, `TaskDecomposer`, `FileTool` | Khôi phục hoặc viết lại 5 file test đang khai báo trong `CMakeLists.txt:330–399` (`task18`, `task22`, `task26`, `task30`, `core02`) | Root `cmake -S . -B build -DBUILD_TESTING=ON` và `ctest` chạy PASS 100% không lỗi configure | **P0 (Blocker)** |
| `TST-EVAL-NEG` | `FunctionalEvaluator` (`src/harness/evaluator.h`) | Trajectory có `isSuccess() == true`, `final_answer = "Da xep lich xong"` nhưng Agent không tạo file `.ics` hoặc tính sai `15 + 17 = 99` | `EvaluationResult.passed == false`, `score == 0.0`, ghi rõ `failure_reason` từ `eval_script` / oracle | **P0 (Blocker)** |
| `TST-PATH-SIBLING` | `FileToolBase::isPathSafe` & `SkillLoader::load` | Workspace là `/tmp/ws`, truyền đường dẫn `/tmp/ws_secret/flag.txt` | Phải từ chối (`isPathSafe == false` / `load == std::nullopt`), không bị lọt qua `starts_with` | **P1 (High)** |
| `TST-OUTOFTREE-CLI` | `agent_cli.cpp` (`find_repo_path`) | Đặt binary `ai_agent.exe` ở thư mục `/tmp/audit-build` ngoài repo, chạy với `cwd = /tmp/work` | Tìm đúng `skills/` và `assets/mock_web_search.json` (qua macro fallback hoặc biến môi trường), `r06_cli_skill_paths` PASS | **P1 (High)** |
| `TST-EXEC-PROC` | `ExecTool` (`src/tools/exec_tool.cpp`) | Lệnh allowlisted thật + lệnh bị cấm (`rm -rf`) + lệnh treo quá timeout | Lệnh hợp lệ trả `stdout`/`stderr`; lệnh cấm bị chặn; lệnh quá hạn dừng đúng timeout, không treo Agent | **P1 (High)** |
| `TST-ICS-FOLD` | `IcsExporter::toIcsString` | `IcsEvent` có `DESCRIPTION` dài 250 ký tự UTF-8 chứa nhiều link | Mỗi dòng vật lý trong `.ics` <= 75 bytes, dòng tiếp nối bắt đầu bằng `\r\n ` theo RFC 5545 mục 3.1 | **P2 (Medium)** |

---

## 10. Git & Team Contribution Review (Phase 8)

### 10.1. Thống kê tổng quan lịch sử Git
- **Trạng thái kho chứa:** Full Git clone (`git rev-parse --is-shallow-repository` = `false`), remote `https://github.com/vhnam1408/AI-Agent.git`.
- **Tổng số commit:** **69 commits** trên nhánh `HEAD` (`feature/r06-latest-integration`), **76 commits** trên toàn bộ các nhánh (`--all`).
- **Khoảng thời gian hoạt động:** Từ `2026-10-14T11:58:32+07:00` (`06b67a9`) đến `2026-12-06T23:52:23+07:00` (`fa65006`).

### 10.2. Phân tích đóng góp theo từng thành viên (Gộp theo email định danh thực tế)

*Phương pháp thống kê công bằng:* Gom các biệt danh Git (`Vo Hoang Nam` + `vhnam_HCMUS`; `HongAnh` + `Ririlaa` + `Tran-Hong-Anh`; `Do Hong An` + `Đỗ Ân`; `Truong Huy` + `truonghuy`) theo đúng 4 địa chỉ email. Loại trừ hoàn toàn merge commits (`--no-merges`), loại trừ thư viện bên thứ ba `include/nlohmann/json.hpp` (25,000+ dòng), loại trừ file `.ipynb` (JSON sinh tự động hàng chục nghìn dòng) và build artifacts.

| Thành viên (Email) | Tổng commits (`HEAD`, gồm merge) | Non-merge commits (`HEAD`) | Số ngày hoạt động | Dòng Source C++/CMake thêm (`src/`, `include/`) | Tỷ lệ Source thêm (%) | Dòng Test thêm (`tests/`, `benchmark/`) | Dòng Docs/Skills thêm (`.md`) | Module chính thực tế đã đóng góp |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **Võ Hoàng Nam** (`vhnam1408@gmail.com`) | 22 | 15 | 12 | 5,985 *(xóa 1,873)* | **40.5%** | 9,801 | 2,476 | `LLMClient`, `OllamaClient` (+Base64/ToolChat), `tool_parser`, `DeadlineExtractor`, `DeadlineConfirmation`, `AgentLoop`, `LoopDetector`, `agent_cli`, `schedule_cli`, `CMakeLists.txt` |
| **Trần Hồng Anh** (`tranhonganh22052007@gmail.com`) | 22 | 11 | 10 | 3,226 *(xóa 341)* | **21.8%** | **0** *(thiếu 5 file test)* | 222 | `ITool`, `ToolRegistry`, `SkillLoader`, `skills/*.md`, `FileTool`, `ExecTool`, `DependencyDAG`, `TaskDecomposer` (+`WorkspaceBootstrapper`), `TaskManagementTool`, `TaskLookupTool`, `TaskRepository` |
| **Trương Hoàng Huy** (`truonghoanghuy991@gmail.com`) | 11 | 7 | 5 | 2,797 *(xóa 132)* | **18.9%** | 1,968 | 400 | `Scheduler` (+C++26 `views::concat` local), `ConstraintValidator`, `PriorityStrategy`, `CalculatorTool`, `ScheduleSolverTool`, `ConflictCheckerTool` |
| **Đỗ Hồng Ân** (`dohongan7153@gmail.com`) | 14 | 10 | 6 | 2,785 *(xóa 274)* | **18.8%** | 1,843 | 563 | `MemoryTool` (SQLite), `SqliteTaskRepository`, `WebSearchTool`, `Trajectory` & `IcsExporter`, `ICSExporterTool`, `IEnvironment`, `IEvaluator`, `HarnessRunner`, `benchmark/run_eval.cpp` |
| **TỔNG CỘNG (4 người)** | **69** | **43** | — | **14,793** | **100.0%** | **13,612** | **3,661** | **Tất cả 4 thành viên đều có đóng góp source code C++ cốt lõi thực chất.** |

### 10.3. Kiểm tra đối chiếu với Quy chế chính thức & Phương pháp tính độ lệch 20%

1. **Rủi ro quy mô nhóm 4 thành viên (Cần xác nhận giảng viên):**
   - Đề bài chuẩn quy định nhóm 1–3 người (tối thiểu 6 / 12 / 18 commit). Nhóm hiện có **4 thành viên**. Với 69 commit (43 non-merge commits, tối thiểu mỗi người 7 non-merge commits / 11 tổng commits), nhóm đã vượt xa ngưỡng tổng số commit (kể cả khi ngoại suy 24 commit hay so với mục tiêu nội bộ), nhưng **bắt buộc phải có xác nhận cho phép nhóm 4 người của giảng viên**.
2. **Vi phạm khoảng cách giữa các commit liên tiếp (<= 7 ngày):** ❌ **VI PHẠM TRÊN LỊCH SỬ GIT.**
   - Quét toàn bộ chuỗi thời gian 69 commit trên `HEAD` (kể cả merge commits) phát hiện 2 khoảng nghỉ lớn nhất:
     - `2026-10-23T18:09` (`1a9fd18`) → `2026-10-29T12:27` (`945f374`): **5.76 ngày** (Hợp lệ <= 7 ngày).
     - `2026-11-07T12:36` (`8d4d618`) → `2026-11-27T10:31` (`f5bf31e`): **19.91 ngày** (**Vượt ngưỡng 7 ngày**, nhiều khả năng rơi vào đợt thi giữa kỳ học kỳ 1). Không được phép dùng `git rebase` sửa lùi lịch sử; nhóm cần chuẩn bị lời giải thích trung thực nếu giảng viên kiểm tra.
3. **Kiểm tra chênh lệch đóng góp mã nguồn (<= 20%):** 🟡 **VƯỢT NGƯỠNG NHẸ Ở CHỈ SỐ GROSS ADDITIONS.**
   - Vì đề bài không quy định công thức duy nhất, báo cáo công bố minh bạch 2 cách đo phổ biến:
     - **Cách 1 — Chênh lệch điểm phần trăm đóng góp Gross Source Additions (`max% - min%`):** Nam (`40.5%`) − Ân (`18.8%`) = **21.7 điểm phần trăm** (> 20%, vượt 1.7%).
     - **Cách 2 — Chênh lệch Net Source LOC (`src_add - src_del`):** Nam (`4,112` = `33.2%`), Anh (`2,885` = `23.3%`), Huy (`2,665` = `21.5%`), Ân (`2,511` = `20.3%`) → `max% - min%` = `33.2% - 20.3%` = **12.9 điểm phần trăm** (<= 20%, Đạt!). *(Sở dĩ Gross của Nam cao hơn Net nhiều là do Nam thực hiện 1,873 dòng refactor/dọn code ở `deadline_extractor.cpp` và CLI).*
   - **Điểm yếu cần khắc phục ngay:** Trần Hồng Anh hiện có **`test_add = 0`** trên Git và chính là người giữ 5 file test đang bị thiếu trong `CMakeLists.txt`. Khi Anh commit bổ sung 5 file test này và Ân/Huy commit phần mở rộng `run_eval` + `FunctionalEvaluator`, tỷ lệ đóng góp cả Gross lẫn Net sẽ cân bằng hoàn toàn dưới ngưỡng 20%.

---

## 11. Documentation & Submission Review (Phase 9)

| Hạng mục hồ sơ | Trạng thái | Bằng chứng & Sự thiếu nhất quán phát hiện được |
| :--- | :---: | :--- |
| **`README.md` (Dependency, Build, Run, Ollama, Model, Benchmark)** | ❌ **FAIL** | Có hướng dẫn MSYS2/CMake cơ bản nhưng: (1) Ghi `CMake >= 3.20` trong khi `CMakeLists.txt:1` yêu cầu `VERSION 3.30` (sai lệch phiên bản!); (2) Lệnh hướng dẫn `cmake -S . -B build -DBUILD_TESTING=ON` tại dòng 42 **chạy thực tế bị lỗi `exit 1`**; (3) Mục Skill Markdown (dòng 81–115) khẳng định 3 file `skills/*.md` là placeholder **0 byte** và `SkillLoader.cpp` rỗng không link được — hoàn toàn sai với code hiện tại; (4) Ghi `benchmark/` chỉ có `.gitkeep`, thiếu hướng dẫn chạy `run_eval` và `verify_r13.py`; (5) Thiếu hướng dẫn cài Ollama, `ollama pull` model cụ thể (text vs vision) và danh sách đầy đủ cờ CLI `--schedule` / `--agent`. |
| **Báo cáo tổng kết PDF** | ⚪ **MISSING** | Không tìm thấy bất kỳ file `.pdf` hoặc bản thảo báo cáo tổng kết hoàn chỉnh nào trong repo (`docs/` hiện là tập hợp các biên bản bàn giao rời rạc theo mã task: `TASK-017.md`, `TASK-021.md`, `TASK-025.md`, `R01-R05-R06.md`, `R09.md`, `R10_Tool_Registry.md`). |
| **4 sơ đồ UML Mermaid (Tổng quan + Chi tiết zoom được)** | 🟡 **PARTIAL** | Thiếu Class Diagram toàn hệ thống, Sequence Diagram Agent run chuẩn, Sequence Diagram Harness batch và Component Diagram cập nhật; chưa tách phiên bản tổng quan trong báo cáo và file chi tiết bên ngoài. |
| **Video Demo YouTube (Unlisted)** | ⚪ **MISSING** | Không tìm thấy URL YouTube trong `README.md` hay `docs/`. |
| **Cấu trúc thư mục & Vệ sinh Repository khi nộp ZIP** | 🟡 **PARTIAL** | 1) Tồn tại song song 2 thư mục `skill/` (legacy, có 2 file 0 byte) và `skills/` (runtime thật, 4 file).<br>2) `include/harness/` và `include/tools/` chỉ có `.gitkeep`, trong khi header thật đặt ở `src/harness/` và `src/tools/`, đồng thời có 3 header chuyển tiếp trùng tên ở `src/agent/` và `src/client/`.<br>3) `config/` có 3 file JSON **0 byte** (`deadline_extraction.json`, `schedule_tasks.json`, `task_lookup.json`).<br>4) Thư mục `kaggle/` đang có `demo-ai-agent.ipynb`, lệch tên với `kaggle/EduSchedule-Agent.ipynb` được ghi ở đầu `README.md:7`.<br>5) Gốc repo còn 3 file output `.ics` và 26 file modified chưa commit. |
| **Bảo mật PAT / API Key & Quyền truy cập Repo** | ✅ **PASS / 🔵 UNVERIFIED** | Đã quét source và cấu hình: không lưu cứng bất kỳ API key, GitHub PAT hay mật khẩu ngrok nào trong repo. Quyền truy cập GitHub private cho giảng viên và tên file ZIP cuối cùng: **🔵 UNVERIFIED** (cần kiểm tra trên GitHub Settings / Moodle). |

---

## 12. Detailed Scoring Rubric (Phase 11)

*Nguyên tắc chấm: Nghiêm khắc theo đúng bằng chứng thực thi hiện có tại thời điểm kiểm toán; không phạt hai lần cho cùng một nguyên nhân (ví dụ: việc `FunctionalEvaluator` sơ sài được trừ ở mục **D2** nên mục **A3** Strategy chỉ trừ nhẹ phần chưa nối đa hình theo `eval_type` trong runner; việc thiếu 5 file test làm hỏng root CMake được phản ánh ở rủi ro P0 và mục **E1** hướng dẫn build).*

| Tiêu chí Rubric chính thức | Điểm tối đa | Điểm ước tính hiện tại | Khoảng điểm hợp lý | Bằng chứng xác nhận | Lý do mất điểm | Cách cải thiện để đạt điểm tối đa |
| :--- | :---: | :---: | :---: | :--- | :--- | :--- |
| **A1. Class Diagram đầy đủ, đúng UML** *(kèm bộ 4 UML)* | **5.0** | **2.0** | 1.5 – 2.5 | `docs/HEADER_ARCHITECTURE.md:52–101, 277`, `docs/TASK-025.md:209` | Mới chỉ có Class Diagram của riêng cụm Scheduler/Model; thiếu các lớp `AgentLoop`, `LLMClient`, `ToolRegistry`, `ITool`, `HarnessRunner`, `IEvaluator` và thiếu Sequence Diagram của Harness batch. | Vẽ đủ 4 sơ đồ UML Mermaid khớp 100% chữ ký lớp hiện tại (bản tổng quan trong PDF + file `.mmd`/`.svg` chi tiết). |
| **A2. Inheritance hierarchy hợp lý, không vi phạm LSP** | **5.0** | **5.0** | 4.5 – 5.0 | `LLMClient`, `ITool`, `ITaskRepository`, `PriorityStrategy`, `IEvaluator`, `IEnvironment` | Cây kế thừa phẳng (1–2 tầng), 100% có `virtual` destructor, tuân thủ LSP, ưu tiên composition hơn kế thừa sâu. | Dọn bỏ các file mồ côi `TaskDomain` / `TaskStatus.cpp` để cây mã nguồn gọn tuyệt đối. |
| **A3. Đủ 4 Design Patterns, đúng context** | **10.0** | **9.0** | 8.5 – 9.5 | `evaluator.h` (Strategy), `agent_loop.h/.cpp` (Template Method), `ToolRegistry.h/.cpp` (Registry), `StepHook` + `harness_runner.h` (Observer) | Cả 4 pattern đều có thật và đúng context; mất 1.0đ vì `run_eval.cpp:279` chưa dùng đa hình Strategy để chọn `KeywordEvaluator` / `FunctionalEvaluator` / `VLMEvaluator` theo `task.eval_type`. | Thêm factory chọn `IEvaluator` động theo `task.eval_type` trong `run_eval.cpp`. |
| **A4. Separation of concerns, Agent không biết Harness** | **5.0** | **5.0** | 4.5 – 5.0 | `include/agent/agent_loop.h`, `src/agent/agent_loop.cpp`, `src/harness/harness_runner.h` | `AgentLoop` hoàn toàn độc lập với `HarnessRunner`; `Tool` không biết `AgentLoop`; `Evaluator` chỉ đọc `Trajectory`. | Tách `IcsExporter` ra khỏi `src/harness/trajectory.h` (tùy chọn làm sạch thêm). |
| **B1. Đủ kỹ thuật C++ theo yêu cầu mục V (17/20/23/26)** | **12.0** | **12.0** *(nếu đã commit)* | 11.0 – 12.0 | `CMakeLists.txt:16,86`, `scheduler.cpp:607` (`views::concat`), `llm_client.h` (`expected`), `trajectory.cpp` (`print`, `format`), `Tool.h` (`concept`) | Đủ và vượt số lượng ở cả 4 chuẩn C++17, C++20, C++23, C++26; biên dịch và chạy thật. *(Rủi ro: nếu quên commit `scheduler.cpp` lên Git thì mất C++26 -> trừ 3đ).* | Commit ngay các thay đổi R09 (`scheduler.cpp`, `CMakeLists.txt`) vào nhánh nộp bài. |
| **B2. Memory management và smart pointers** | **4.0** | **4.0** | 4.0 – 4.0 | `ollama_client.h:17–36`, `memory_tool.cpp:17–35`, `harness_runner.h:121–132` | 0 raw `new`/`delete`; quản lý `CURL*`, `sqlite3*`, `FILE*`, `StepHook` hoàn toàn bằng RAII + `unique_ptr` custom deleter. | Giữ nguyên. |
| **B3. Exception handling có ý nghĩa** | **4.0** | **4.0** | 3.5 – 4.0 | `tool_registry.cpp:114–120`, `agent_loop.cpp:221–248`, `harness_runner.h:139–150`, `ollama_client.cpp:338` | Chặn exception đi qua C callback của `libcurl` (`noexcept`); bọc lỗi tool vào `ToolResult`; kết hợp hài hòa exception cho bất biến và `std::expected` cho I/O/API. | Giữ nguyên. |
| **C1. 5 tool cơ bản (+3 tool bổ sung) hoạt động đúng** | **10.0** | **8.0** | 7.5 – 8.5 | `calculator`, `file_tool`, `web_search`, `memory_tool`, `exec_tool` + 6 tool miền EduSchedule | `ExecTool` chỉ giả lập 2 lệnh nội bộ chưa chạy lệnh thật có timeout (-1.5đ); `WebSearchTool` trong CLI mặc định để rỗng URL online & `FileTool` dùng `starts_with` (-0.5đ). | Cài đặt thực thi lệnh allowlist thật có timeout cho `ExecTool`; truyền URL mặc định cho `WebSearchTool` trong `agent_cli.cpp`; sửa `isPathSafe`. |
| **C2. Agent loop và loop detection** | **5.0** | **5.0** | 4.5 – 5.0 | `agent_loop.cpp:44–310`, `loop_detector.h:48–136`, `r06_test.cpp` (31/31 PASS) | ReAct multi-step, strict JSON + format repair, `max_steps`, Repeat & Ping-Pong warning/critical và reset hoạt động chuẩn xác. | Giữ nguyên. |
| **C3. Skill system load và inject đúng** | **5.0** | **4.5** | 4.0 – 5.0 | `SkillLoader.cpp:50–254`, `skills/*.md` (4 skills), `agent_loop.cpp:184–196` | Đọc `.md` thật, chọn theo keyword và inject an toàn vào system prompt. Trừ 0.5đ vì `skills/adaptive_recovery.md:27` hướng dẫn sai tên field JSON của `schedule_solver` và lỗi `find_repo_path` khi out-of-tree. | Sửa JSON mẫu trong `skills/adaptive_recovery.md` thành `"operation": "recovery_preview"` và sửa `find_repo_path`. |
| **C4. Harness runner và trajectory output** | **5.0** | **4.5** | 4.0 – 5.0 | `harness_runner.h:81–311`, `trajectory.cpp:29–114`, `harness_contract_test.cpp` PASS | Xuất đủ JSON `task_id`, `model`, `success`, `total_time_ms`, `total_tokens` (null khi không có), `steps` đầy đủ. Trừ 0.5đ vì `Step::thought` mới là chuỗi tĩnh `"Goi cong cu"` / `"Dua ra dap an"`. | Cho phép parser giữ trường `"thought"` tùy chọn từ JSON LLM phản hồi để ghi vào `StepEvent.thought`. |
| **D1. 10 task benchmark hợp lệ và đa dạng (4-4-2)** | **5.0** | **1.5** | 1.0 – 2.0 | `benchmark/tasks.json` (2 task giả), `benchmark/fixtures/r15.json` (4 spec), `benchmark/r13/` (2 task hard) | `benchmark/tasks.json` mới chỉ có 2 task mẫu dùng `FakeLookupTool`; 4 task dễ chưa có; `run_eval --mode ollama` bị khóa cứng. | Xây dựng đủ 10 task thật (4 Easy, 4 Medium, 2 Hard) trong `benchmark/tasks.json` và nối `ToolRegistry` thật vào `run_eval.cpp`. |
| **D2. Evaluator hoạt động đúng và JSON hợp lệ** | **5.0** | **2.5** | 2.0 – 3.0 | `src/harness/evaluator.h:58–191`, `eval_summary.json` | JSON hợp lệ, `KeywordEvaluator` chạy đúng; nhưng `FunctionalEvaluator` bỏ qua `eval_script` và chấm PASS mọi câu trả lời khác rỗng (lỗi logic nghiêm trọng). | Cài đặt thực thi kiểm chứng đầu ra / `eval_script` thật cho `FunctionalEvaluator` kèm negative test. |
| **D3. Báo cáo success rate có phân tích** | **5.0** | **0.0** | 0.0 – 1.0 | Chưa có kết quả chạy 10 task thật và chưa có báo cáo phân tích lỗi | Chưa chạy được 10 task trên Ollama thật nên chưa có bảng Success Rate, Latency, Token usage và phân tích nguyên nhân thất bại. | Chạy 10 task với Ollama thật (local hoặc Kaggle), xuất `eval_summary.json` và phân tích chi tiết các ca trượt trong Báo cáo PDF. |
| **E1. README đầy đủ build/run/Ollama** | **4.0** | **1.5** | 1.0 – 2.0 | `README.md:1–151` | `README.md` chứa thông tin cũ sai sự thật (báo SkillLoader & benchmark chưa có), ghi sai phiên bản CMake, lệnh build mặc định bị lỗi vì thiếu 5 file test, thiếu hướng dẫn cài model Ollama. | Viết lại `README.md` ngắn gọn, chính xác 100% theo code mới sau khi sửa xong root CMake. |
| **E2. Báo cáo thiết kế, khó khăn, kết quả, tự đánh giá** | **6.0** | **0.0** *(rải rác ~1.5đ nếu nộp docs/ lẻ)* | 0.0 – 1.5 | Chỉ có các file `.md` bàn giao nội bộ trong `docs/`, chưa có Báo cáo PDF tổng hợp | Chưa biên soạn Báo cáo PDF chính thức gồm Kiến trúc, OOP/Patterns, Khó khăn kỹ thuật, Kết quả Benchmark, Phân tích lỗi và Bảng tự đánh giá Rubric. | Tổng hợp từ các tài liệu kỹ thuật rất tốt sẵn có (`R01-R05-R06.md`, `R09.md`, `R10`, `HEADER_ARCHITECTURE.md`) thành Báo cáo PDF chuẩn. |
| **E3. YouTube demo Unlisted** | **5.0** | **0.0** | 0.0 – 0.0 | Chưa có link video | Chưa quay và đăng video demo chế độ Unlisted. | Quay video demo 5–10 phút (build, chạy `--agent`, `--schedule` text+ảnh, loop detection, benchmark `run_eval`, mở file `.ics` trên Calendar) và đặt link Unlisted vào README + PDF. |
| **TỔNG CỘNG CƠ BẢN** | **100.0** | **68.5** | **64.0 – 70.0** | — | Mất ~31.5 điểm chủ yếu ở **Mục D (Benchmark: -11đ)**, **Mục E (Tài liệu & Video: -13.5đ)** và **UML/ExecTool (-5đ)**. | Hoàn thành các mục P0–P1 sẽ nâng tổng điểm lên **91 – 96 / 100**. |

### Tổng hợp 5 con số dự báo điểm theo yêu cầu Phase 11
1. **Điểm có bằng chứng xác nhận chắc chắn trên code/test hiện tại:** **68.5 / 100** *(với điều kiện nhóm `git commit` working tree hiện tại; nếu chấm trên GitHub remote chưa commit R06/R09/R10 thì điểm tụt xuống ~55–60)*.
2. **Khoảng điểm ước tính hợp lý nếu nộp ngay:** **64 – 70 / 100** *(chưa tính rủi ro bị trừ điểm quy chế nếu không sửa lỗi `cmake -DBUILD_TESTING=ON` hoặc bị phạt gap Git 19.9 ngày)*.
3. **Điểm có thể đạt nếu giải quyết dứt điểm các vấn đề P0 & P1:** **91 – 96 / 100**.
4. **Điểm thưởng (Bonus) có đủ bằng chứng hiện tại:** **0 / +6 điểm** (chi tiết tại Mục 14).
5. **Những yếu tố chưa thể xác định (`🔵 UNVERIFIED`):** Kết quả live inference với Ollama + model `qwen` thực tế trên 10 task benchmark; xác nhận ngoại lệ nhóm 4 người từ giảng viên; quyền truy cập GitHub private và quy cách đặt tên gói ZIP trên Moodle.

---

## 13. Project Plan Progress (Phase 12)

*(Lưu ý minh bạch: Vì tệp `PROJECT PLAN — EduSchedule-Agent.docx` không có mặt trong workspace, danh sách đối chiếu dưới đây được tái lập từ toàn bộ các mã `TASK-01..TASK-33` và `R01..R19` xuất hiện thực tế trong lịch sử Git commit, CMakeLists và thư mục `docs/`. Tỷ lệ phần trăm được công bố kèm công thức và mẫu số rõ ràng).*

### 13.1. Bảng đối chiếu các Task được ghi nhận trong Repository

| Task / Gói công việc | Nội dung | Người phụ trách | Bằng chứng trong Repo | Status | Phần còn thiếu |
| :--- | :--- | :--- | :--- | :---: | :--- |
| `TASK-01` | Khảo sát `libcurl`, `nlohmann/json`, Ollama `/api/chat` text & vision | Võ Hoàng Nam | `docs/technical_spike.md`, `src/main.cpp`, commit `6833fe5` | ✅ **PASS** | — |
| `TASK-04` | Thiết kế SQLite schema, RFC 5545 `.ics`, Trajectory JSON & khảo sát Vector Search | Đỗ Hồng Ân | `docs/PERSISTENCE_SQLITE_VECTOR_ICS_TRAJECTORY.md`, commit `080b5b0` | ✅ **PASS** | — |
| `TASK-05` | Chốt kiến trúc G1, CMake gốc, giao diện `LLMClient`, `AgentLoop`, `LoopDetector` | Võ Hoàng Nam | `CMakeLists.txt`, `include/agent/*.h`, `include/client/llm_client.h`, commit `3de46ab` | ✅ **PASS** | — |
| `TASK-06` | Chuẩn hóa giao diện `ITool`, `ToolRegistry`, `SkillLoader` header & `Task` domain | Trần Hồng Anh | `src/agent/Tool.h`, `ToolRegistry.h`, `SkillLoader.h`, `src/models/*`, `docs/HEADER_ARCHITECTURE.md` | ✅ **PASS** | — |
| `TASK-07` *(suy từ G1 header)* | Khung header `Scheduler`, `ConstraintValidator`, `PriorityStrategy` | Trương Hoàng Huy | `src/scheduler/*.h`, commit `07a4b9d` | ✅ **PASS** | — |
| `TASK-08` | Thiết kế interfaces `IEnvironment`, `HarnessRunner`, `IEvaluator`, `Trajectory` | Đỗ Hồng Ân | `src/harness/*.h`, commit `1a9fd18` | ✅ **PASS** | — |
| `TASK-09` | Hiện thực `OllamaClient` (URL, model, temp, max_tokens, `std::expected`, RAII curl) | Võ Hoàng Nam | `src/client/ollama_client.cpp`, `tests/ollama_client_smoke_test.cpp`, commit `867d098` | ✅ **PASS** | — |
| `TASK-10` | Hiện thực `ToolRegistry` (Default-Deny, ownership) & `Task_domain` | Trần Hồng Anh | `src/agent/tool_registry.cpp`, commit `b2ddae6` | ✅ **PASS** | Dọn lớp `TaskDomain` cũ không còn dùng. |
| `TASK-11` | Hiện thực `CalculatorTool` kèm hàm hệ số bù giờ học | Trương Hoàng Huy | `src/tools/calculator_tool.cpp`, `tests/calculator_tool_test.cpp`, commit `b2baf72` | ✅ **PASS** | — |
| `TASK-12` | Thiết lập SQLite3 & `MemorySaveTool` / `MemorySearchTool` | Đỗ Hồng Ân | `src/tools/memory_tool.cpp`, `tests/memory_tool_test.cpp`, commit `36c3071` | ✅ **PASS** | — |
| `TASK-13` | Multimodal Base64 Image trong `OllamaClient` + `tool_parser` JSON & `chat_with_tools` | Võ Hoàng Nam | `src/client/tool_parser.cpp`, `ollama_tool_chat.cpp`, `tests/task013/`, commit `e8a002b` | ✅ **PASS** | — |
| `TASK-14` | Hiện thực `ReadFileTool`, `WriteFileTool` & `InMemoryTaskRepository` | Trần Hồng Anh | `src/tools/file_tool.cpp`, `src/models/TaskRepository.cpp`, commit `face5bc` | 🟡 **PARTIAL** | Sửa `starts_with` trong `FileToolBase::isPathSafe`. |
| `TASK-15` | Thuật toán phân bổ lịch `Scheduler`, `ConstraintValidator`, `UrgencySlackPriorityStrategy` | Trương Hoàng Huy | `src/scheduler/*.cpp`, `tests/scheduler_test.cpp`, `constraint_validator_test.cpp` | ✅ **PASS** | — |
| `TASK-16` | Hiện thực `trajectory.cpp` & `IcsExporter` (C++20 `std::format`, C++23 `std::print`) | Đỗ Hồng Ân | `src/harness/trajectory.cpp`, `tests/trajectory_ics_test.cpp`, commit `75ee696` | ✅ **PASS** | Bổ sung line folding 75 octets (P2). |
| `TASK-17` | `DeadlineExtractor` bóc tách môn, hạn nộp, giờ học từ văn bản & ảnh TKB | Võ Hoàng Nam | `src/agent/deadline_extractor.cpp`, `tests/deadline_extractor/` (84 unit cases), commit `dea9fea` | 🟡 **PARTIAL** | Bỏ `-Werror` hoặc thêm `-Wno-error=array-bounds` cho GCC 16 `-O3`. |
| `TASK-18` | `ExecTool` trong `SandboxEnvironment` & đồ thị `DependencyDAG` | Trần Hồng Anh | `src/tools/exec_tool.cpp`, `src/tools/dependency_dag.cpp`, commit `6a5df96` | ❌ **FAIL** | Thiếu `tests/task18_exec_dag_test.cpp` làm gãy CMake; `ExecTool` chưa chạy lệnh process thật. |
| `TASK-19` | Tích hợp Topological Sort & phát hiện chu trình vào `Scheduler` | Trương Hoàng Huy | `src/scheduler/scheduler.cpp:481–535`, `constraint_validator.cpp:408–440` | ✅ **PASS** | — |
| `TASK-20` | Hiện thực `WebSearchTool` (DuckDuckGo + fallback) & `SqliteTaskRepository` | Đỗ Hồng Ân | `src/tools/web_search_tool.cpp`, `src/models/sqlite_task_repository.cpp`, commit `6ae93bc` | ✅ **PASS** | Truyền endpoint mặc định khi đăng ký trong `agent_cli.cpp`. |
| `TASK-21` | Xử lý thiếu trường, ngày mơ hồ & quy trình `DeadlineConfirmation` | Võ Hoàng Nam | `src/agent/deadline_confirmation.cpp` (39 unit cases), commit `8d8a7a0` | ✅ **PASS** | — |
| `TASK-22` | `TaskDecomposer` + `WorkspaceBootstrapper` | Trần Hồng Anh | `src/tools/task_decomposer.cpp`, commit `01e3a33` | 🟡 **PARTIAL** | Thiếu `tests/task22_decomposer_bootstrapper_test.cpp` trong Git. |
| `TASK-23` | Đóng gói `ScheduleSolverTool` (Tool 6) & `ConflictCheckerTool` + Burnout (Tool 7) | Trương Hoàng Huy | `src/tools/ScheduleSolverTool.cpp`, `ConflictCheckerTool.cpp`, commit `dc195c8` | ✅ **PASS** | — |
| `TASK-24` | Đóng gói `ICSExporterTool` (Tool 8) nối link tài liệu từ `WebSearchTool` | Đỗ Hồng Ân | `src/tools/ics_exporter_tool.cpp`, `tests/ics_exporter_tool_test.cpp`, commit `b34ce3a` | ✅ **PASS** | — |
| `TASK-25` | `AgentLoop::run()` (Template Method), quản lý history, `max_steps` & CLI `--agent` | Võ Hoàng Nam | `src/agent/agent_loop.cpp`, `agent_cli.cpp`, `tests/task025/`, commit `5705f40` | ✅ **PASS** | Sửa `find_repo_path` cho out-of-tree build. |
| `TASK-26` | Chuẩn hóa thực thi `ToolRegistry`, `TaskManagementTool` & đồng bộ `TaskRepository` | Trần Hồng Anh | `src/agent/tool_registry.cpp`, `src/tools/task_management_tool.cpp`, commit `a93cc62`, `7d803cb` | 🟡 **PARTIAL** | Thiếu `tests/task26_tool_registry_repository_test.cpp` trong Git. |
| `TASK-27` / `CORE-02` | Hiện thực `SkillLoader` đọc `.md`, chọn theo keyword & viết 4 file `skills/*.md` | Trần Hồng Anh | `src/agent/SkillLoader.cpp`, `skills/*.md`, commit `d9081da`, `d53b4dc` | 🟡 **PARTIAL** | Thiếu `tests/core02_skill_loader_registry_test.cpp`; sửa JSON mẫu trong `adaptive_recovery.md`. |
| `TASK-28` / `CORE-04A` | Đồng bộ `HarnessRunner` theo `StepEvent` & CLI `benchmark/run_eval.cpp` | Đỗ Hồng Ân | `src/harness/harness_runner.h`, `benchmark/run_eval.cpp`, commit `884f804`, `d2c4586` | 🟡 **PARTIAL** | Mở khóa `--mode ollama` và sửa `FunctionalEvaluator`. |
| `TASK-29` / `R05` | Luồng E2E `--schedule`: Text/Ảnh → Confirm → Repo → Solver → Checker → Lý do | Võ Hoàng Nam | `src/agent/schedule_cli.cpp`, `tests/r05/cli_test.py` (25/25 PASS), commit `fa65006` | ✅ **PASS** | Commit các bản sửa working tree hiện tại. |
| `TASK-30` | Tích hợp `FileTool` → `TaskRepository` → `ScheduleSolverTool` | Trần Hồng Anh | CMake khai báo `task30_file_repo_scheduler_integration_test` | ❌ **FAIL** | Thiếu file `tests/task30_file_repo_scheduler_integration_test.cpp` trong Git. |
| `TASK-31` / `CORE-03` | Adaptive Recovery (`createRecoveryProposal`) cho phiên học `Missed` | Trương Hoàng Huy | `src/scheduler/scheduler.cpp:333–475`, `tests/recovery_test.cpp`, commit `4ee973a` | ✅ **PASS** | — |
| `TASK-32` / `R10–R11` | Tích hợp E2E SQLite (2 phiên) → Scheduler → Checker → ICS → Trajectory & CLI R10 | Đỗ Hồng Ân & Nam | `tests/r11_sqlite_ics_trajectory_test.cpp`, `src/agent/agent_cli.cpp`, `docs/R10_Tool_Registry.md` | ✅ **PASS** | Commit thay đổi R10 đang modified vào Git. |
| `TASK-33` / `R06` | Hoàn thiện `LoopDetector` (Repeat/Ping-Pong), Strict JSON protocol & Skill policy | Võ Hoàng Nam | `include/agent/loop_detector.h`, `tests/r06/r06_test.cpp` (31/31 PASS) | ✅ **PASS** | — |
| `R09` | Kiểm kê & tích hợp C++26 (`std::views::concat`) cùng bộ kỹ thuật C++17/20/23 | Trương Hoàng Huy & Nam | `src/scheduler/scheduler.cpp:597–614`, `CMakeLists.txt:86`, `docs/R09.md` | ✅ **PASS** | Commit thay đổi R09 đang modified vào Git. |
| `R13–R15` (G6) | Bộ 10 bài toán Benchmark (4 Easy, 4 Medium, 2 Hard) & chạy đánh giá thực nghiệm | Ân & Toàn nhóm | Mới có `benchmark/r13/` (2 Hard mock), `benchmark/fixtures/r15.json` (4 Medium spec), `tasks.json` (2 fake) | ❌ **FAIL** | Chưa gộp đủ 10 task, chưa chạy live qua `run_eval`. |
| `G6 Bonus` | Multi-agent Planner–Critic / Vector Search `nomic-embed-text` / Commit-Undo DB | Nam & Ân | Chỉ mới có thiết kế trong `docs/PERSISTENCE_...md` và bảng SQL trống `memory_embeddings` | ⚪ **MISSING** | Chưa triển khai trong C++. |
| `G7–G8` (`TASK-57..64`) | Đồng bộ README, 4 sơ đồ UML, Báo cáo PDF, Video YouTube Unlisted, đóng gói ZIP | Toàn nhóm | Chưa thực hiện; `README.md` còn cũ | ⚪ **MISSING** | Toàn bộ gói tài liệu nghiệm thu cuối kỳ. |

### 13.2. Đánh giá 8 Milestones (G1 → G8)

| Milestone | Deliverable dự kiến | Deliverable thực tế đã có bằng chứng | Điều kiện còn thiếu / Blocker | Mức độ hoàn thành |
| :--- | :--- | :--- | :--- | :---: |
| **G1 — Architecture Freeze** | CMake, cấu trúc thư mục, toàn bộ public headers & hợp đồng dữ liệu | `CMakeLists.txt`, `include/`, `src/*/*.h`, `docs/HEADER_ARCHITECTURE.md` | Không có blocker. | **100%** |
| **G2 — Infrastructure & Multimodal** | `OllamaClient` HTTP/TLS, Base64 Image, JSON `tool_parser`, SQLite schema | `ollama_client.cpp`, `tool_parser.cpp`, `memory_tool.cpp` (PASS toàn bộ unit/HTTP mock) | Xác minh lại live VLM trên bản build cuối. | **95%** |
| **G3 — Tools & Topological Sort** | 5 nhóm tool cơ bản, `ToolRegistry`, `DependencyDAG`, TopoSort + `Scheduler` cơ bản | `ToolRegistry`, `Calculator`, `FileTool`, `MemoryTool`, `WebSearchTool`, `Scheduler` + Kahn/DFS | `ExecTool` chưa chạy lệnh hệ thống thật; thiếu 5 file test của Anh trong Git. | **85%** |
| **G4 — ReAct MVP E2E** | `AgentLoop`, `LoopDetector`, `DeadlineExtractor`, `SkillLoader`, luồng lập lịch E2E | `agent_loop.cpp`, `loop_detector.h`, `deadline_extractor.cpp`, `SkillLoader.cpp`, `schedule_cli.cpp` | Sửa `-Werror` GCC 16 ở `tests/deadline_extractor` Release và `find_repo_path`. | **92%** |
| **G5 — Adaptive Agent** | `DeadlineConfirmation` (`--resume`/`--answers`), `createRecoveryProposal`, Burnout score, ICS | `deadline_confirmation.cpp`, `scheduler.cpp` recovery, `ConflictCheckerTool`, `ICSExporterTool` | Chưa có lệnh `Commit`/`Undo` lịch nháp vào bảng session SQLite (dừng ở Preview + ICS). | **85%** |
| **G6 — Multi-Agent & Benchmark** | 10 bài toán Benchmark (4-4-2), `HarnessRunner` + Evaluators chấm thật, (tùy chọn Multi-agent) | `HarnessRunner` + `Trajectory` đã chạy; 2 Hard tasks PASS qua `verify_r13.py` | **Blocker:** `tasks.json` mới có 2 task giả, `run_eval --mode ollama` bị khóa, `FunctionalEvaluator` chấm hình thức. | **35%** |
| **G7 — Release Candidate** | Clean build & full CTest PASS từ gốc repo, working tree sạch, freeze tính năng | Product build sạch (`BUILD_TESTING=OFF`), các bộ test con chạy lẻ PASS | **Blocker:** Root `cmake -DBUILD_TESTING=ON` lỗi `exit 1`; còn 26 file modified chưa commit. | **40%** |
| **G8 — Final Release** | `README.md` chuẩn, 4 UML diagrams, Báo cáo PDF, Video YouTube Unlisted, gói nộp ZIP | Mới có các file `.md` kỹ thuật nội bộ | **Blocker:** `README.md` lỗi thời, thiếu 2/4 UML, thiếu PDF Report, thiếu Video Unlisted. | **15%** |

### 13.3. Tỷ lệ tiến độ định lượng theo từng trục (Công bố rõ công thức & mẫu số)

*(Lưu ý: Tỷ lệ theo số hạng mục chỉ phản ánh số lượng đầu việc đã kiểm chứng, không đồng nhất mọi task có cùng độ phức tạp).*

- **Official Requirements Compliance:** Công thức $(\text{Số REQ PASS} + 0.5 \times \text{Số REQ PARTIAL}) / 15 = (8 + 0.5 \times 5) / 15 =$ **70.0%** *(8 PASS, 5 PARTIAL, 2 FAIL trên 15 nhóm yêu cầu tại Mục 4)*.
- **Implementation (Core & Domain Modules):** $(24 \text{ hoàn chỉnh} + 0.5 \times 6 \text{ một phần}) / 32 \text{ đầu việc kỹ thuật G1–G5} =$ **84.4%**.
- **Integration (Nối luồng CLI, Registry, CMake & Benchmark Runner):** **68.0%** *(2 CLI nối tốt, nhưng root CMake test gãy và `run_eval` chưa nối `ToolRegistry` thật)*.
- **Testing (Unit + HTTP Mock + Live Verification):** **72.0%** *(Unit/Mock rất mạnh >200 assertions PASS, nhưng thiếu 5 file test đã đăng ký trong CMake, thiếu negative test cho `FunctionalEvaluator`, và chưa chạy Live Ollama trên bản hiện tại)*.
- **Documentation & Submission Artifacts:** $(0.5 \text{ README} + 1.5 \text{ UML} + 1.0 \text{ nội bộ docs}) / 10 \text{ hạng mục bàn giao G8} =$ **30.0%**.
- **Bonus Features:** $0 / 3 =$ **0.0%**.

---

## 14. Bonus Eligibility (Phase 10)

| Hạng mục Bonus | Điểm tối đa | Hiện trạng trong mã nguồn | Đủ điều kiện nhận điểm? | Bằng chứng & Lý do |
| :--- | :---: | :--- | :---: | :--- |
| **Bonus 1 — GUI Agent** (Screenshot, VLM, Click/Type/Key press, Demo thực tế) | **+2.0** | ⚪ **MISSING** | **KHÔNG (0.0đ)** | Quét toàn bộ `src/` và `include/` không có bất kỳ mã chụp màn hình hay điều khiển chuột/bàn phím (`SendInput`, `X11`, v.v.) nào. `VLMEvaluator` chỉ là hàm kiểm tra chuỗi khác rỗng. |
| **Bonus 2 — Persistent Memory Vector Search** (Embedding qua Ollama, lưu vector, Cosine similarity C++, Semantic retrieval, Fallback) | **+2.0** | ⚪ **MISSING** *(chỉ có DDL bảng trống)* | **KHÔNG (0.0đ)** | `src/tools/memory_tool.cpp:126–134` có lệnh `CREATE TABLE IF NOT EXISTS memory_embeddings (... embedding BLOB NOT NULL)` và `docs/PERSISTENCE_...md` có tài liệu khảo sát `nomic-embed-text`, nhưng **0 dòng C++** gọi `/api/embed`, **0 dòng** ghi/đọc bảng `memory_embeddings`, và **0 dòng** tính Cosine Similarity. `MemorySearchTool` chỉ chạy SQL `WHERE content LIKE ?1` — theo đúng đề bài, keyword search SQLite không đủ điều kiện nhận bonus. |
| **Bonus 3 — Multi-agent Coordination** (`HarnessRunner` tạo sub-agent, `std::thread`/`jthread`, message queue, `std::mutex`, 2 agent song song) | **+2.0** | ⚪ **MISSING** | **KHÔNG (0.0đ)** | Quét toàn bộ `src/` và `include/` cho `std::thread`, `std::jthread`, `std::mutex`, `condition_variable` cho kết quả **0 dòng**. Toàn bộ hệ thống C++ hiện chạy đơn luồng tuần tự. |
| *Design Patterns bổ sung ngoài 4 pattern bắt buộc* | *(Không cộng điểm riêng)* | ✅ **Có cài đặt tốt** | *(Ghi nhận chất lượng ở mục A)* | Nhóm có áp dụng thực chất **Proxy/Decorator** (`PolicyCheckedWebSearch`, `ValidatedIcsExporter`), **Adapter** (`JsonCalculator`) và **Repository** (`ITaskRepository`). Giúp củng cố vững chắc điểm mục A (Thiết kế OOP), không tự cộng điểm ngoài thang rubric. |

> **Khuyến nghị chiến lược về Bonus:** **TUYỆT ĐỐI KHÔNG phát triển tính năng Bonus ở thời điểm hiện tại.** Nhóm đang để hở khoảng **30 điểm cơ bản** ở Root CMake, Benchmark 10 task, `FunctionalEvaluator`, `ExecTool`, Báo cáo PDF, 4 UML và Video YouTube. Đầu tư thời gian vào Bonus lúc này sẽ làm trễ hạn hoàn thiện yêu cầu bắt buộc và có nguy cơ gây mất ổn định bản build.

---

## 15. Adversarial Review & 20 Defense Questions (Phase 13 & 16)

### 15.1. Trả lời thẳng 13 câu hỏi thẩm vấn của Giám khảo khó tính

1. **Có class nào được tạo chỉ để thể hiện OOP hình thức?**
   - **Có 3 điểm cần chỉ ra:** (a) `VLMEvaluator` (`src/harness/evaluator.h:171–191`) chỉ kiểm tra `!finalAnswer.empty() && isSuccess()`, hoàn toàn không gọi VLM nào; (b) `TaskDomain` (`src/tools/Task_domain.h`, `task_domain.cpp`) và `Course` (`src/models/Course.h/.cpp`) hiện không được gắn vào bất kỳ luồng thực thi nào của ứng dụng (bị thay bởi `ITaskRepository` và chuỗi `courseId`); (c) `ExecTool` đặt tên là thực thi lệnh nhưng thực chất chỉ gọi `std::filesystem::directory_iterator`.
2. **Có pattern nào bị sử dụng sai mục đích?**
   - 4 pattern chính đều đúng ngữ cảnh, nhưng **Strategy tại `IEvaluator`** đang bị dùng nửa vời trong `benchmark/run_eval.cpp:279`: dù `BenchmarkTask` có trường `eval_type` (`"keyword"`, `"functional"`, `"vlm"`), `run_eval.cpp` lại truyền cứng `std::make_shared<KeywordEvaluator>()` cho mọi task và chỉ in dòng cảnh báo ra `stderr`!
3. **Có feature C++ nào được thêm vào chỉ để đủ số lượng?**
   - Phần lớn feature (`std::expected`, `std::optional`, `std::variant`, `std::filesystem`, `std::span`, `std::chrono` calendar, `std::format`) được dùng rất tự nhiên và xuyên suốt. Hai tính năng có dấu hiệu "được đưa vào có chủ đích để đạt chuẩn mục V" là C++23 `std::print` (chỉ gọi đúng 1 lần tại `src/harness/trajectory.cpp:219` để ghi chuỗi ra `FILE*` thay cho `fwrite`) và C++26 `std::views::concat` (refactor 1 vòng lặp trong `src/scheduler/scheduler.cpp:607`). Tuy nhiên, cả hai đều giải quyết bài toán thật trong luồng chính (giữ chuẩn binary CRLF và tránh tạo `std::vector<TimeSlot>` gộp trung gian), có giá trị kỹ thuật rõ ràng chứ không phải dead code.
4. **Agent có thực sự tự lựa chọn tool không?**
   - **Ở chế độ `--agent` (`agent_cli.cpp`): CÓ 100%.** System prompt chỉ liệt kê danh sách tool + JSON Schema được phép; LLM tự quyết định gọi tool nào, tham số gì, bao nhiêu bước và khi nào dừng `final_answer`.
   - **Ở chế độ `--schedule` (`schedule_cli.cpp:531–538`): BÁN TỰ ĐỘNG (Guided Workflow).** C++ chạy `DeadlineExtractor` trước, rồi mớm sẵn câu lệnh trong `goal_prefix`: *"Call schedule_solver with ..., then conflict_checker with {}, then give a final answer."* Giám khảo chắc chắn sẽ xoáy vào điểm này nếu nhóm chỉ dùng `--schedule` để chứng minh năng lực tự chủ của Agent!
5. **Nếu thay model, hệ thống còn hoạt động không?**
   - **Còn hoạt động ở tầng C++ client/loop** (chỉ cần đổi `--model <tag>` hoặc biến `EDUSCHEDULE_MODEL`), **NHƯNG rất nhạy cảm với khả năng tuân thủ Strict JSON của model nhỏ**. Vì `agent_cli.cpp:471–472` bật `setStrictJsonProtocol(true)` với chỉ `1` lần `format_repair` và dùng prompt-based JSON (`LLMClient::chat`) thay vì grammar-constrained decoding (`format: "json"`) hay native `chat_with_tools()`, các model nhỏ (3B–7B) nếu thêm lời dẫn ngoài dấu `{...}` quá 1 lần sẽ bị dừng với `InvalidDecision`.
6. **Nếu bỏ LLM, phần nào của hệ thống vẫn hoạt động?**
   - Toàn bộ phần giá trị cốt lõi nhất của C++ vẫn chạy độc lập 100%: `Scheduler` (TopoSort, Greedy allocation, Recovery), `ConstraintValidator` (kiểm tra va chạm, giờ ngủ, chu trình, deadline), `UrgencySlackPriorityStrategy`, `DeadlineExtractor::parse_response` & `DeadlineConfirmation` (chuẩn hóa ngày giờ/bằng chứng), `ToolRegistry`, toàn bộ các Tools (`Calculator`, `FileTool`, `MemoryTool`, `SqliteTaskRepository`, `IcsExporter`) và `HarnessRunner` (chạy với `ScriptedLLM`).
7. **Scheduler có thực sự kiểm tra ràng buộc không?**
   - **CÓ, rất nghiêm ngặt.** C++ kiểm tra trực tiếp mọi ràng buộc cứng trong `ConstraintValidator` cả trong lúc xếp từng phiên lẫn hậu kiểm toàn bộ lịch (`validateSchedule`), tuyệt đối không giao phó việc chống trùng lịch cho LLM.
8. **Evaluator có thể đánh giá nhầm kết quả sai thành đúng không?**
   - **CÓ, mức độ nghiêm trọng cao!** Như đã chứng minh tại Mục 3 (#3), `FunctionalEvaluator` (`src/harness/evaluator.h:161`) dùng phép `OR`: `hasSuccessfulToolCall || !trajectory.getFinalAnswer().empty()`. Một Agent ảo giác trả lời `"Em đã tính xong: 2 + 2 = 5"` mà không gọi tool nào, hoặc gọi tool nhưng làm sai yêu cầu, đều được chấm **PASSED (1.0 điểm)**. Ngay cả `KeywordEvaluator` nếu cấu hình từ khóa quá ngắn (như `["T1", "T2"]` trong `BM-S02`) cũng sẽ chấm đậu câu trả lời ngược nghĩa (`"T1 không tồn tại, T2 tồn tại"`!).
9. **Benchmark có đo năng lực Agent hay chỉ đo workflow cố định?**
   - Hiện tại `benchmark/tasks.json` (`BM-S01`, `BM-S02`) đang phát lại `fake_script` cố định 100% (chỉ đo đường ống C++), còn `verify_r13.py` đi qua `--schedule` có prompt hướng dẫn sẵn thứ tự 2 tool. Nhóm **chưa có** lượt chạy benchmark đo năng lực tự hoạch định thực sự của LLM qua `--agent` / `run_eval --mode ollama`.
10. **Có tính năng nào README tuyên bố nhưng code chưa hỗ trợ (và ngược lại)?**
    - Có sự lệch pha hai chiều rõ rệt: `README.md:7` nói notebook chính là `kaggle/EduSchedule-Agent.ipynb` nhưng thư mục `kaggle/` chỉ có `demo-ai-agent.ipynb`; `README.md:42–45` nói `cmake -DBUILD_TESTING=ON` + `ctest` đạt 16/16 PASS nhưng thực tế hiện tại configure lỗi `exit 1`. Ngược lại, code đã hỗ trợ đầy đủ `SkillLoader`, 4 file `skills/*.md`, `schedule_cli` và `run_eval.cpp` nhưng `README.md:91–124` lại tuyên bố chúng rỗng 0 byte!
11. **Nếu clone repository sang máy mới, có build được không?**
    - **Nếu làm đúng theo từng dòng lệnh trong `README.md:42`: KHÔNG BUILD ĐƯỢC** (gãy ngay ở `cmake -DBUILD_TESTING=ON` do thiếu 5 file test chưa commit, và máy mới có CMake 3.20–3.29 cũng sẽ bị chặn bởi `cmake_minimum_required(VERSION 3.30)` dù README ghi `>= 3.20`). Ngoài ra bản clone từ GitHub sẽ thiếu toàn bộ 26 file đang modified trên máy local của Nam.
12. **Những lỗi nào dễ xảy ra nhất khi demo trực tiếp?**
    - (1) Chạy `ai_agent.exe` từ một thư mục làm việc khác ngoài repo mà quên truyền `--skills-dir` → không nạp được Skill hoặc `WebSearchTool` không thấy `mock_web_search.json`;
    - (2) Model trên Ollama/Kaggle bật chế độ suy nghĩ ẩn hoặc bọc câu trả lời trong ` ```json ... ``` ` quá 1 lần khiến `strict_json_protocol_` báo `InvalidDecision`;
    - (3) Quên truyền đủ bộ 3 cờ `--db`, `--schedule`, `--planning-end-utc-seconds` (hoặc truyền mốc `planning-end` nhỏ hơn giờ đồng hồ thực `system_clock::now()` lúc đang đứng thuyết trình!) khiến `agent_cli.cpp:225` ném lỗi `--planning-end-utc-seconds must be after now`;
    - (4) Tunnel ngrok tới Kaggle hết hạn hoặc cold-start model 27B mất >3 phút làm lố thời gian demo.
13. **Những phần nào nhóm có nguy cơ không giải thích được khi bị hỏi sâu về implementation?**
    - (1) Sự tương tác giữa `std::views::concat` (C++26) với lifetime của reference `const TimeSlot&` trả về từ lambda `std::views::transform` trong `scheduler.cpp:597–607`;
    - (2) Tại sao `OllamaClient` đã viết sẵn `chat_with_tools()` (`ollama_tool_chat.cpp`) nhưng `AgentLoop` lại không gọi nó mà tự nhúng JSON protocol vào `ChatMessage::system` qua `chat()`;
    - (3) Chi tiết kiểm chứng bằng chứng nguyên văn (substring grounding) và xử lý múi giờ/thứ trong `deadline_extractor.cpp` (dài 1,092 dòng với nhiều regex phức tạp);
    - (4) Ý nghĩa chính xác của đơn vị cấu hình `critical_threshold` đối với `PingPong` (`critical_threshold / 2 + 1` cặp) trong `loop_detector.h:132`.

---

### 15.2. Bộ 20 câu hỏi phản biện dự kiến trong buổi bảo vệ (Defense Questions)

#### Câu 1: Tại sao `OllamaClient` có hàm `chat_with_tools()`, nhưng `AgentLoop` chỉ gọi `LLMClient::chat()` với JSON trong `content`?
- **Lý do hỏi:** Kiểm tra nhóm có thực sự hiểu điểm giao tiếp LLM ↔ C++ và tính trừu tượng của `LLMClient` không.
- **File liên quan:** `include/client/llm_client.h:145`, `src/client/ollama_tool_chat.cpp:9`, `src/agent/agent_loop.cpp:140, 222, 270`.
- **Câu trả lời theo code thực tế:** Giao diện cơ sở `LLMClient` chỉ định nghĩa hàm thuần ảo `chat(messages)` để giữ tính tổng quát cho mọi provider (kể cả model hoặc mock không hỗ trợ native tool-calling API). `AgentLoop::onStart()` hướng dẫn model trả về một JSON object trong `content`, sau đó `AgentLoop::parseDecision()` bọc `raw_text` vào một envelope giả lập rồi tái sử dụng `parse_chat_response()` của `tool_parser.cpp`. Còn `OllamaClient::chat_with_tools()` là API mở rộng riêng của lớp dẫn xuất `OllamaClient` (được test ở `task013`), chưa được đưa lên interface `LLMClient`.
- **Kiến thức cần nắm:** Sự đánh đổi giữa Prompt-based ReAct JSON và Native Function Calling API, nguyên lý Dependency Inversion (DIP).

#### Câu 2: Hãy chứng minh `AgentLoop` hoàn toàn không biết `HarnessRunner` tồn tại. Khi `agent.run()` ném exception giữa chừng thì `StepHook` trong `HarnessRunner` có gây dangling reference không?
- **Lý do hỏi:** Đây là tiêu chí chấm điểm trực tiếp (5 điểm mục A4 + 4 điểm mục B2 RAII).
- **File liên quan:** `include/agent/agent_loop.h:74, 83`, `src/harness/harness_runner.h:114–133`.
- **Câu trả lời theo code thực tế:** `AgentLoop` chỉ khai báo `using StepHook = std::function<void(const StepEvent&)>;` và không `#include` bất kỳ file nào của `src/harness/`. Trong `HarnessRunner::runTask()`, lambda hook capture biến cục bộ `&trajectory` trên stack. Để ngăn `agent` giữ reference treo tới `trajectory` sau khi `runTask()` kết thúc (hoặc khi `agent.run()` ném exception), dòng `121–124` định nghĩa struct RAII `HookReset` gọi `agent.setStepHook({})` trong destructor `~HookReset()`.
- **Kiến thức cần nắm:** Observer/Callback pattern, Stack unwinding khi có exception, RAII scope guard.

#### Câu 3: Giải thích đoạn code C++26 `std::views::concat` trong `Scheduler::findAvailableSlots`. Tại sao lambda trong `views::transform` phải khai báo rõ kiểu trả về `-> const TimeSlot&`?
- **Lý do hỏi:** Kiểm tra thành viên có hiểu sâu về C++20/26 Ranges & lifetime hay chỉ chép code cho đủ tiêu chí C++26.
- **File liên quan:** `src/scheduler/scheduler.cpp:597–614`, `CMakeLists.txt:86`.
- **Câu trả lời theo code thực tế:** `fixedEvents` và `studySessions` là hai vector chứa hai kiểu struct khác nhau nhưng cùng có trường `.time` kiểu `TimeSlot`. `std::views::transform` chiếu cả hai về dãy `const TimeSlot&`, và `std::views::concat(fixedSlots, studySlots)` nối lười hai view này trong một vòng `for` duy nhất mà không cần cấp phát vector tạm. Phải ghi rõ `-> const TimeSlot&` vì mặc định lambda không ghi kiểu trả về sẽ suy diễn theo giá trị (`TimeSlot` prvalue copy); trả về `const TimeSlot&` giúp `concat` có chung `reference_t` là `const TimeSlot&` trỏ trực tiếp vào phần tử còn sống trong `schedule`, tránh copy.
- **Kiến thức cần nắm:** C++20 `std::views::filter`/`transform`, C++26 `std::views::concat` (`P2542`), value categories & lambda return type deduction.

#### Câu 4: Nếu một tool trả về kết quả chứa câu lệnh tấn công (Prompt Injection) yêu cầu Agent gọi một tool nhạy cảm như `exec` hoặc `write_file`, hệ thống chặn ở đâu?
- **Lý do hỏi:** Kiểm tra kiến trúc bảo mật nhiều lớp (Defense-in-Depth) của AI Agent.
- **File liên quan:** `src/agent/ToolRegistry.h:87–90`, `src/agent/tool_registry.cpp:85–112`, `src/agent/agent_cli.cpp:38–50, 452–465`.
- **Câu trả lời theo code thực tế:** Hệ thống không tin vào lời dặn trong System Prompt làm chốt chặn duy nhất, mà cưỡng chế bằng C++ tại `ToolRegistry` theo nguyên tắc **Default-Deny**: mọi tool vừa `registerTool()` đều không nằm trong `allowedTools_`. Trong `agent_cli.cpp`, mặc định chỉ có `calculator` được `allowTool`. Kể cả khi LLM bị đánh lừa và sinh JSON `{"tool_name":"exec",...}`, `ToolRegistry::execute()` kiểm tra `isToolAllowed("exec") == false` và chặn ngay trước khi gọi `tool->execute()`. Ngay cả đường gọi gián tiếp từ `ICSExporterTool` sang `WebSearchTool` cũng bị bọc qua lớp Proxy `PolicyCheckedWebSearch` để đi qua `registry_.execute()`.
- **Kiến thức cần nắm:** Default-Deny authorization, Proxy Pattern, Prompt Injection mitigation.

#### Câu 5: Cùng một tool `task_lookup` được gọi 4 lần liên tiếp với 4 ID khác nhau: `T1`, `T2`, `T3`, `T4`. `LoopDetector` có báo lặp nhầm (false positive) không? Còn nếu LLM đổi thứ tự key hoặc thêm khoảng trắng trong JSON arguments thì sao?
- **Lý do hỏi:** Kiểm tra thiết kế `action_signature` và canonicalization giữa Parser và `LoopDetector`.
- **File liên quan:** `src/agent/agent_loop.cpp:91–92`, `src/client/tool_parser.cpp:96`, `tests/r06/r06_test.cpp:168–177`.
- **Câu trả lời theo code thực tế:** `AgentLoop` ghép chữ ký hành động là `tool_call->tool_name + ":" + tool_call->arguments`. Với `T1..T4`, chuỗi `arguments` khác nhau nên `repeat_count` luôn reset về 1 — **không bị false positive** (đã test ở `R06-E02`). Ngược lại, nếu LLM gửi `{"id": 1, "a": 2}` rồi bước sau gửi `{"a":   2, "id":1}`, `tool_parser.cpp:96` đã parse bằng `nlohmann::json` (dùng `std::map` sắp xếp key theo thứ tự từ điển) rồi `.dump()` lại thành chuỗi JSON chuẩn hóa duy nhất `{"a":2,"id":1}`, nên `LoopDetector` vẫn bắt chính xác đó là cùng một hành động lặp (đã test ở `R06-E03`).
- **Kiến thức cần nắm:** JSON canonicalization, `std::map` key ordering trong `nlohmann::json`, false positive / false negative trong Loop Detection.

#### Câu 6: Với cấu hình mặc định của `LoopDetector` (`warning_threshold = 2`, `critical_threshold = 4`), chuỗi hành động `A B A B A B` dừng ở bước thứ mấy và `tool->execute()` đã chạy thực tế bao nhiêu lần?
- **Lý do hỏi:** Kiểm tra sự nắm vững luồng điều khiển chính xác đến từng bước trong `AgentLoop::run()` và `LoopDetector`.
- **File liên quan:** `include/agent/loop_detector.h:93–112, 131–133`, `src/agent/agent_loop.cpp:90–112`, `tests/r06/r06_test.cpp:113–121`.
- **Câu trả lời theo code thực tế:** Với Ping-Pong, `LoopDetector` đếm theo **số cặp `B -> A` hoặc `A -> B` từ cuối chuỗi ngược lên**. `criticalPairs()` tính `max(2, 2, 4/2 + 1) = 3` cặp (tương ứng 6 hành động). Ở bước 4 (`A B A B` = 2 cặp), `check.isWarning()` bật `true`, tool vẫn chạy và chèn cảnh báo lặp vào `Observation`. Đến bước 6 (`A B A B A B` = 3 cặp), `check.isCritical()` bật `true` tại dòng `95` **trước khi gọi `act(decision)` ở dòng `111`**, nên vòng lặp dừng ngay với `AgentStatus::LoopDetected` ở bước 6 và tool thực tế chỉ mới chạy **5 lần**.
- **Kiến thức cần nắm:** Thuật toán quét ngược `rbegin()` trên `std::deque`, thứ tự kiểm tra lặp trước khi thực thi side-effect.

#### Câu 7: Tại sao `FunctionalEvaluator` hiện tại trong `src/harness/evaluator.h` có thể chấm đậu một câu trả lời hoàn toàn sai? Nhóm cần sửa như thế nào?
- **Lý do hỏi:** Điểm yếu rõ nhất trong module Harness/Evaluator hiện tại.
- **File liên quan:** `src/harness/evaluator.h:130–166`.
- **Câu trả lời theo code thực tế:** Hiện tại dòng `161` của `FunctionalEvaluator::evaluate()` viết `result.passed = hasSuccessfulToolCall || !trajectory.getFinalAnswer().empty();` và chưa sử dụng trường `task.eval_script`. Do đó bất kỳ lượt chạy nào `AgentStatus::Completed` có câu trả lời không rỗng đều đạt `passed = true`. Để sửa đúng chuẩn: `FunctionalEvaluator` phải kiểm tra điều kiện thành công thực chất (chạy hàm validator C++ đã đăng ký theo mã bài toán hoặc thực thi `task.eval_script` trong sandbox kiểm tra trạng thái file/SQLite/JSON output, trả exit code `0` mới cho `passed = true`).
- **Kiến thức cần nắm:** Nguyên lý Oracle Testing, Negative Testing trong QA, phân biệt syntactic completion vs semantic correctness.

#### Câu 8: Thuật toán lập lịch trong `Scheduler::createProposal()` có đảm bảo luôn tìm được lịch hợp lệ nếu bài toán có nghiệm không? Độ phức tạp của nó là bao nhiêu?
- **Lý do hỏi:** Kiểm tra kiến thức Cấu trúc dữ liệu & Giải thuật ứng dụng trong C++.
- **File liên quan:** `src/scheduler/scheduler.cpp:90–331, 481–645`.
- **Câu trả lời theo code thực tế:** **Không đảm bảo tối ưu toàn cục (incomplete / heuristic).** Thuật toán kiểm tra điều kiện cần bằng Topo sort Kahn $O(V+E)$, sau đó dùng chiến lược **Greedy không quay lui**: tại mỗi bước chọn 1 task trong tập `ready` có điểm `PriorityStrategy` cao nhất và lấp vào các slot trống sớm nhất (`preferredSessionLength = 60` phút). Vì `PriorityStrategy` cộng cả `importance` (trọng số 25) lẫn `urgency` và `slack`, một task `High` nhưng deadline xa có thể chiếm slot sớm khiến một task `Low` có deadline sát không còn đủ chỗ, dẫn đến `PartiallyScheduled` dù cách xếp EDF thuần có thể khả thi. Tuy nhiên, mọi lịch mà `Scheduler` trả về với trạng thái `Scheduled` đều **đảm bảo đúng 100% ràng buộc cứng** nhờ hậu kiểm `ConstraintValidator::validateSchedule`.
- **Kiến thức cần nắm:** Kahn's Topological Sort, Greedy Heuristic vs Exact Solver (Backtracking / EDF / Max-Flow), phân biệt Soundness (đúng đắn) và Completeness (đầy đủ).

#### Câu 9: Hệ thống làm thế nào để đảm bảo LLM không tự bịa ra hạn nộp bài (hallucinated deadline) khi đọc đề cương thiếu năm hoặc đọc từ ảnh thời khóa biểu?
- **Lý do hỏi:** Kiểm tra chiều sâu thiết kế an toàn dữ liệu của `DeadlineExtractor` và `DeadlineConfirmation`.
- **File liên quan:** `src/agent/deadline_extractor.cpp:230–292, 439–450`, `src/agent/deadline_confirmation.cpp`, `src/agent/schedule_cli.cpp:377–458`.
- **Câu trả lời theo code thực tế:** `DeadlineExtractor` không yêu cầu và không tin timestamp ISO do LLM sinh ra. LLM chỉ được phép trích chuỗi nguyên văn `date_text` và `evidence`. Với nguồn text, C++ kiểm tra `evidence` phải là chuỗi con nguyên văn của văn bản gốc; sau đó chính C++ dùng regex và `std::chrono::year_month_day` phân tích ngày/giờ/thứ. Nếu thiếu năm (và caller không truyền `reference_year`), hoặc thứ mâu thuẫn với ngày dương lịch, hoặc nguồn là ảnh (không thể đối chiếu chuỗi nguyên văn → gắn cờ `unverified_visual_evidence`), C++ để `deadline = std::nullopt`, đánh dấu `NeedsReview`/`Invalid`, và `schedule_cli` dừng ở mã thoát `3` (`needs_confirmation`) yêu cầu người dùng xác nhận qua `--resume` + `--answers` trước khi gọi `Scheduler`.
- **Kiến thức cần nắm:** Neuro-symbolic grounding (LLM trích xuất thô + C++ xác minh hình thức), Human-in-the-loop confirmation.

#### Câu 10: Trong `FileToolBase::isPathSafe()` và `SandboxEnvironment::isPathAllowed()`, hai cách chặn Path Traversal khác nhau thế nào? Cách nào có lỗ hổng?
- **Lý do hỏi:** Câu hỏi kinh điển về bảo mật đường dẫn C++17 `std::filesystem`.
- **File liên quan:** `src/tools/file_tool.cpp:68–87`, `src/agent/SkillLoader.cpp:150–155`, `src/harness/environment.h:94–109`.
- **Câu trả lời theo code thực tế:** `SandboxEnvironment::isPathAllowed()` dùng `canonicalTarget.lexically_relative(canonicalSandbox)` rồi kiểm tra component đầu tiên khác `".."` — cách này so sánh theo **thành phần đường dẫn (path components)** nên an toàn. Ngược lại, `FileToolBase::isPathSafe()` và `SkillLoader::load()` chuyển hai đường dẫn sang `std::string` rồi gọi `targetStr.starts_with(rootStr)`. Cách `starts_with` có lỗ hổng **Sibling Prefix Bypass**: nếu `workspaceRoot_` là `E:\work\proj`, thì đường dẫn ngoài vùng `E:\work\proj_secret\data.txt` vẫn thỏa `starts_with("E:\\work\\proj")`!
- **Kiến thức cần nắm:** `std::filesystem::weakly_canonical`, `lexically_relative`, lỗi kinh điển Partial Path Traversal (CWE-22).

#### Câu 11: Tại sao `LLMClient`, `CurlGlobalGuard`, `ToolRegistry` và `SqliteTaskRepository` đều xóa copy constructor (`= delete`), và tại sao `CurlGlobalGuard` xóa luôn cả move constructor?
- **Lý do hỏi:** Kiểm tra Rule of Five và quản lý vòng đời tài nguyên hệ thống trong C++.
- **File liên quan:** `include/client/llm_client.h:138–143`, `include/client/ollama_client.h:55–58, 74–75`, `src/agent/ToolRegistry.h:39–42`, `src/models/sqlite_task_repository.h`.
- **Câu trả lời theo code thực tế:** `OllamaClient` nắm `CURL*`, `SqliteTaskRepository` nắm `sqlite3*`, `ToolRegistry` nắm map `std::unique_ptr<ITool>`. Các handle C và `unique_ptr` không thể sao chép nông (sẽ gây double-free) và cũng không có ngữ nghĩa sao chép sâu hợp lý, nên phải xóa copy nhưng cho phép move (`= default`) để chuyển quyền sở hữu an toàn. Riêng `CurlGlobalGuard` gọi `curl_global_init()` trong constructor và `curl_global_cleanup()` trong destructor: nếu cho phép move bằng mặc định, đối tượng nguồn sau khi bị move vẫn sẽ gọi `curl_global_cleanup()` lúc hủy, tắt nhầm thư viện libcurl đang chạy! Do đó `CurlGlobalGuard` phải là **non-copyable và non-movable** (pinned scope guard).
- **Kiến thức cần nắm:** Rule of Zero / Rule of Five, Move semantics, Global C library initialization lifecycle.

#### Câu 12: So sánh `std::expected<T, E>` (C++23) và `throw std::exception`. Nhóm đang áp dụng quy ước nào để chọn giữa hai cơ chế này?
- **Lý do hỏi:** Kiểm tra tiêu chí B3 (Exception handling có ý nghĩa — 4 điểm).
- **File liên quan:** `include/client/llm_client.h:128`, `src/client/tool_parser.cpp:140`, `src/harness/trajectory.cpp:80`, `src/agent/agent_loop.cpp:29, 221–248`.
- **Câu trả lời theo code thực tế:** Nhóm dùng **Exceptions** cho các lỗi vi phạm tiền điều kiện / bất biến lập trình tại thời điểm khởi tạo (ví dụ `max_steps < 1`, `LoopDetector` thresholds không hợp lệ, `Scheduler` truyền dependency `nullptr`, tham số dòng lệnh CLI sai), và dùng **`std::expected<T, E>`** cho các lỗi vận hành dự kiến xảy ra thường xuyên ở biên hệ thống (mạng timeout, HTTP 500, JSON từ LLM bị cắt/sai cú pháp, không ghi được file trajectory). Đặc biệt ở `OllamaClient::write_callback` (`noexcept`, được gọi từ C stack của `libcurl`), mọi ngoại lệ C++ đều bị chặn bằng `try/catch(...)` trả `0` để không gây Undefined Behavior xuyên qua thư viện C.
- **Kiến thức cần nắm:** C++23 `std::expected`, FFI exception safety qua C callbacks, Precondition vs Operational errors.

#### Câu 13: Khi `Scheduler::createRecoveryProposal()` chạy cho một phiên học bị `Missed`, làm sao hệ thống tránh việc xếp bù dư thời lượng hoặc làm xáo trộn các buổi học khác của sinh viên?
- **Lý do hỏi:** Kiểm tra logic nghiệp vụ Adaptive Recovery (CORE-03 / TASK-31).
- **File liên quan:** `src/scheduler/scheduler.cpp:333–475`, `src/scheduler/constraint_validator.cpp:445–496`.
- **Câu trả lời theo code thực tế:** (1) Phiên `Missed` được giữ nguyên trong `proposal.studySessions` như dữ liệu lịch sử nhưng hàm `occupiesTime(SessionStatus::Missed)` trả `false`, nên khung giờ quá khứ đó không gây lỗi, đồng thời `ConstraintValidator::validateProtectedEntriesUnchanged()` đảm bảo mọi `FixedEvent` và mọi `StudySession` có `isLocked == true` không bị dịch chuyển hay xóa mất. (2) `Scheduler` không cộng mù quáng độ dài của phiên `Missed`, mà tính `needed = max(0, task.remainingMinutes - futurePlannedMinutes)`, nhờ đó nếu gọi recovery lặp lại hoặc đã có phiên `Planned` khác gánh một phần thì không bao giờ xếp trùng lặp công việc.
- **Kiến thức cần nắm:** Idempotency trong lập lịch phục hồi, bất biến bảo vệ dữ liệu lịch sử & phiên khóa.

#### Câu 14: Tại sao `IcsExporter::saveToFile()` phải mở file bằng `std::fopen(..., "wb")` kết hợp `std::print` thay vì dùng `std::ofstream` ở chế độ văn bản mặc định trên Windows?
- **Lý do hỏi:** Kiểm tra sự am hiểu về hệ điều hành Windows, C++23 `std::print` và đặc tả RFC 5545.
- **File liên quan:** `src/harness/trajectory.cpp:172–223`, `tests/r11_sqlite_ics_trajectory_test.cpp:207–209`.
- **Câu trả lời theo code thực tế:** Chuẩn iCalendar RFC 5545 bắt buộc mỗi dòng kết thúc bằng đúng chuỗi byte `CRLF` (`\r\n`, tức `0x0D 0x0A`). `toIcsString()` đã ghép sẵn `\r\n`. Nếu mở file ở text mode (`"w"` hoặc `std::ofstream` không có `std::ios::binary`) trên Windows, CRT sẽ tự dịch mỗi `\n` thành `\r\n`, biến `\r\n` sẵn có thành `\r\r\n` (`0x0D 0x0D 0x0A`) làm hỏng định dạng RFC 5545! Mở bằng `"wb"` bọc trong `UniqueFilePtr` (`fclose` RAII) và ghi qua `std::print(file.get(), "{}", icsContent)` giữ chính xác từng byte `\r\n`.
- **Kiến thức cần nắm:** Text mode vs Binary mode line-ending translation trên Windows, RFC 5545 CRLF requirement.

#### Câu 15: Trong `SqliteTaskRepository`, chuyện gì xảy ra nếu `add()` hoặc `update()` gặp lỗi giữa chừng sau khi đã tự chèn `course_id` vào bảng `courses`?
- **Lý do hỏi:** Kiểm tra tính nguyên tử (Atomicity) và chống SQL Injection trong tầng SQLite.
- **File liên quan:** `src/models/sqlite_task_repository.cpp:123–167`.
- **Câu trả lời theo code thực tế:** Hàm `executeWrite()` mở giao dịch `BEGIN IMMEDIATE;` ngay đầu hàm. Cả bước `ensureCourse()` (`INSERT OR IGNORE INTO courses`) lẫn bước thực thi prepared statement trên bảng `tasks` đều nằm trong cùng một transaction này. Nếu prepare lỗi, `sqlite3_step() != SQLITE_DONE`, hoặc `update` không sửa dòng nào (`sqlite3_changes(db) <= 0`), lambda `rollback()` lập tức thực thi `ROLLBACK;`, hủy bỏ luôn cả dòng `courses` vừa chèn tạm, đảm bảo tính nguyên tử ACID.
- **Kiến thức cần nắm:** SQLite Transactions (`BEGIN IMMEDIATE`), Prepared Statements (`SQLITE_TRANSIENT`), ACID Atomicity.

#### Câu 16: Hai công cụ `ScheduleSolverTool` và `ConflictCheckerTool` giao tiếp dữ liệu lịch nháp với nhau bằng cách nào khi `ITool::execute(std::string_view)` chỉ nhận chuỗi JSON từ LLM?
- **Lý do hỏi:** Kiểm tra cách phối hợp trạng thái giữa các Tool trong kiến trúc Agent.
- **File liên quan:** `src/tools/ScheduleProposalStore.h`, `src/tools/ScheduleSolverTool.cpp:154–157, 218–220`, `src/tools/ConflictCheckerTool.cpp:40–47`, `src/agent/agent_cli.cpp:152–215`.
- **Câu trả lời theo code thực tế:** Nếu bắt LLM chép lại toàn bộ JSON `proposed_schedule` hàng trăm dòng từ output của `schedule_solver` sang input của `conflict_checker` và `ics_exporter`, LLM rất dễ làm rơi hoặc sửa sai timestamp. Thay vào đó, nhóm truyền chung một đối tượng chia sẻ `std::shared_ptr<ScheduleProposalStore>` cho cả 3 tool. Đầu mỗi lần chạy `schedule_solver`, `latestProposal.reset()` xóa bản cũ để chống đọc nhầm dữ liệu cũ, sau đó ghi proposal mới vào store. `ConflictCheckerTool` và `ValidatedIcsExporter` đọc trực tiếp cấu trúc C++ có kiểu từ `ScheduleProposalStore`, đồng thời `ProposalExportGuard` bắt buộc cờ `conflictChecked == true` mới cho xuất file `.ics`.
- **Kiến thức cần nắm:** Shared state injection qua `std::shared_ptr`, phòng chống LLM transcription corruption giữa chuỗi tool calls.

#### Câu 17: Trong `CalculatorTool`, biểu thức số học được tính như thế nào? Làm sao chống tràn ngăn xếp (Stack Overflow) khi LLM gửi `((((((...))))))` lồng nhau hàng vạn lần?
- **Lý do hỏi:** Kiểm tra kỹ năng viết bộ phân tích cú pháp C++ an toàn không dùng `eval()` bên ngoài.
- **File liên quan:** `src/tools/calculator_tool.cpp:16–332`.
- **Câu trả lời theo code thực tế:** `CalculatorTool` tự cài đặt một bộ **Recursive-Descent Parser** (`ExpressionParser`) phân cấp đúng thứ tự ưu tiên toán tử: `parseExpression` (`+`, `-`) → `parseTerm` (`*`, `/`, `%`) → `parseUnary` (`+`, `-`) → `parsePower` (`^`, kết hợp phải) → `parsePrimary` (ngoặc `()`, hàm 2 tham số `compensation_factor`/`adjusted_minutes`, số thực qua `std::from_chars`). Để chống tràn stack và cạn tài nguyên, input bị chặn ở `kMaximumInputLength = 256` bytes, mọi phép toán đều qua `requireFinite()` chặn `NaN`/`Inf` và chia cho `0`, đồng thời lớp RAII `RecursionGuard` đếm độ sâu đệ quy và ném `ParseError` ngay khi vượt `kMaximumRecursionDepth = 64`.
- **Kiến thức cần nắm:** Văn phạm phi ngữ cảnh (CFG), Recursive-descent parsing, RAII recursion depth guard, IEEE-754 `std::isfinite`.

#### Câu 18: Tại sao khi kiểm toán chạy `cmake -S . -B build -DBUILD_TESTING=ON` lại thất bại, và tại sao `tests/deadline_extractor` lỗi biên dịch ở chế độ Release trên GCC 16?
- **Lý do hỏi:** Giám khảo chắc chắn sẽ hỏi ngay nếu gặp lỗi build khi chấm bài trên máy chấm.
- **File liên quan:** `CMakeLists.txt:330–399`, `tests/deadline_extractor/CMakeLists.txt:24`.
- **Câu trả lời theo code thực tế:** (1) Root `CMakeLists.txt` đã đăng ký trước 5 target unit/integration test cho phần Tool/Skill (`task18`, `task22`, `task26`, `task30`, `core02`), nhưng 5 file `.cpp` tương ứng chưa được commit vào thư mục `tests/` trên nhánh hiện tại (khi tắt `-DBUILD_TESTING=OFF` thì sản phẩm chính `ai_agent.exe` build sạch 100%). (2) `tests/deadline_extractor/CMakeLists.txt` bật cứng `-Werror` cùng `-O3`; trên GCC 16.1.0, bộ tối ưu hóa inline sâu destructor của `std::regex` và `nlohmann::json::dump()` sinh ra cảnh báo giả `-Warray-bounds` bên trong header chuẩn `<bits/regex.h>` và biến nó thành lỗi biên dịch do `-Werror` (khi build `Debug` không bật `-O3` thì cả 4/4 test suite với 123 ca đều biên dịch và PASS 100%).
- **Kiến thức cần nắm:** CMake target generation phase, sự nguy hiểm của việc bật cứng `-Werror` trên nhiều phiên bản compiler mới.

#### Câu 19: `SkillLoader::selectSkills()` chọn skill bằng thuật toán gì? Chuyện gì xảy ra nếu một file `.md` trong `skills/` chứa chỉ thị độc hại bảo Agent bỏ qua định dạng JSON hoặc tự mở quyền gọi mọi tool?
- **Lý do hỏi:** Kiểm tra tiêu chí C3 (Skill system — 5 điểm) và biên giới tin cậy.
- **File liên quan:** `src/agent/SkillLoader.cpp:50–111, 207–254`, `src/agent/agent_loop.cpp:184–202`.
- **Câu trả lời theo code thực tế:** `SkillLoader` quét 20 dòng đầu của mỗi file `.md` trong `skills/` để đọc dòng khai báo `Keywords:` hoặc `<!-- keywords: ... -->`, kết hợp với bảng từ khóa mặc định song ngữ Việt–Anh (`kDefaultKeywords`), chuyển câu truy vấn về chữ thường (`asciiToLower`), chấm điểm từng skill theo cặp `(số từ khóa khớp hits, tổng độ dài ký tự khớp matchedChars, tên file)` và lấy tối đa `maxResults = 2` skill đứng đầu. Khi đưa vào `AgentLoop::onStart()`, nội dung skill chỉ là văn bản hướng dẫn nghiệp vụ nằm kẹp giữa hai hàng rào cảnh báo của system prompt, và quan trọng nhất là **quyền chạy tool do `ToolRegistry` kiểm soát trong bộ nhớ C++**, còn định dạng đầu ra bị kiểm soát bởi `parseDecision()` + `strict_json_protocol_`, nên nội dung `.md` không có bất kỳ API nào để nâng quyền runtime.
- **Kiến thức cần nắm:** Keyword scoring & tie-breaking, phân tách Control Plane (C++ Registry/Parser) khỏi Data/Guidance Plane (Markdown Skills).

#### Câu 20: Hãy giải thích khoảng trống không có commit 19.9 ngày trên Git (07/11 → 27/11) và sự chênh lệch dòng code giữa các thành viên trong nhóm.
- **Lý do hỏi:** Kiểm tra tính trung thực học thuật và mức độ đóng góp thực chất của từng cá nhân (Phase 8).
- **File liên quan:** Lịch sử `git log` của repository.
- **Câu trả lời dựa trên bằng chứng thực tế:** Trong giai đoạn 14/10 – 07/11, cả 4 thành viên làm việc liên tục (hoàn thành G1→G4 từ `TASK-01` đến `TASK-26`). Từ 07/11 đến 27/11 nhóm tạm gián đoạn commit trên remote và quay lại tích hợp mạnh từ 27/11 đến 12/12 (`CORE-01A..04A`, `R01..R13`). Dù Gross Additions của Nam cao hơn (`40.5%` do gánh thêm phần refactor `DeadlineExtractor` và 2 CLI tích hợp, xóa 1,873 dòng), nếu tính theo **Net Source LOC** thì cả 4 thành viên đều đóng góp rất đồng đều vào mã nguồn C++ cốt lõi: Nam `33.2%` (`4,112` dòng), Anh `23.3%` (`2,885` dòng), Huy `21.5%` (`2,665` dòng), Ân `20.3%` (`2,511` dòng) — chênh lệch Net chỉ `12.9%`, không có ai chỉ làm báo cáo hay chỉ viết test. Mỗi thành viên đều nắm trọn vẹn một phân hệ C++ độc lập và sẵn sàng trả lời trực tiếp trên code của mình.
- **Kiến thức cần nắm:** Nắm vững toàn bộ code phân hệ mình phụ trách và điểm giao tiếp với phân hệ của đồng đội.

---

## 16. Prioritized Remediation Roadmap (Phase 14)

*(Thứ tự xử lý được sắp xếp chặt chẽ theo chuỗi phụ thuộc kỹ thuật và tỷ suất hoàn vốn điểm Rubric: **Khơi thông Build & Git → Khép kín Evaluator & 10 Benchmark Tasks → Sửa ExecTool & Bảo mật đường dẫn → Hoàn thiện UML, README, PDF Report & Video Demo**).*

| ID | Priority | Vấn đề | File liên quan | Root cause | Tác động (Điểm / Rủi ro) | Cách sửa cụ thể | Acceptance criteria | Effort dự kiến | Người phụ trách đề xuất |
| :--- | :---: | :--- | :--- | :--- | :--- | :--- | :--- | :---: | :--- |
| **REM-01** | **P0** | Root CMake `BUILD_TESTING=ON` lỗi Generate `exit 1` do thiếu 5 file test | `CMakeLists.txt:330–399`, `tests/task18_*.cpp`, `task22_*.cpp`, `task26_*.cpp`, `task30_*.cpp`, `core02_*.cpp` | Trần Hồng Anh đã đăng ký 5 target vào `CMakeLists.txt` nhưng chưa commit 5 file `.cpp` vào `tests/` | **Blocker nộp bài** + cải thiện cân bằng Git test cho Anh | Anh bổ sung/commit đủ 5 file test `.cpp` thật kiểm thử `ExecTool`/`DAG`, `TaskDecomposer`, `ToolRegistry`, `FileTool`→`Scheduler`, `SkillLoader` (hoặc đồng bộ đúng tên file) | `cmake -S . -B build-clean -DBUILD_TESTING=ON` + `cmake --build build-clean` + `ctest --test-dir build-clean` đạt **100% PASS (`exit 0`)** | 3 – 4 giờ | **Trần Hồng Anh** *(Nam review CMake)* |
| **REM-02** | **P0** | 26 file modified chưa commit & 3 file `.ics` rác ở gốc repo | Working tree hiện tại, `.gitignore` | Các bản vá R05, R06, R09 (C++26), R10, R13 chưa được commit lên nhánh chính | Mất tính năng C++26, R10 CLI và R13 nếu chấm từ GitHub | Xóa/dời 3 file `.ics` tạm ở gốc repo; review `git diff` từng cụm và commit sạch theo đúng tác giả/nhiệm vụ; merge/đồng bộ nhánh nộp bài | `git status` báo `working tree clean`; GitHub remote có đủ C++26 `views::concat` và R10/R13 | 1 – 2 giờ | **Võ Hoàng Nam** *(cùng Huy & Ân)* |
| **REM-03** | **P0** | `FunctionalEvaluator` chấm đậu giả tạo & `run_eval` chưa chọn Evaluator theo `eval_type` | `src/harness/evaluator.h:130–191`, `benchmark/run_eval.cpp:279` | `FunctionalEvaluator` bỏ qua `eval_script` và dùng `\|\| !finalAnswer.empty()` | Mất **3–4 điểm** mục D2 & A3 Strategy; trượt câu hỏi phản biện | (1) Sửa `FunctionalEvaluator` thực thi kiểm chứng trạng thái đầu ra / `eval_script` (exit 0 mới PASS, bắt buộc kiểm cả đáp án/artifact); (2) Tạo hàm chọn `IEvaluator` đa hình theo `task.eval_type`; (3) Thêm negative test bắt đáp án sai | `harness_contract_test` có ca negative test: Agent trả lời sai hoặc thiếu file `.ics` bị `FunctionalEvaluator` chấm **FAIL (`passed == false`)** | 3 – 4 giờ | **Đỗ Hồng Ân** |
| **REM-04** | **P0** | Thiếu bộ 10 bài toán Benchmark chuẩn (4-4-2) và `run_eval --mode ollama` bị khóa | `benchmark/tasks.json`, `benchmark/run_eval.cpp:252–283`, `benchmark/fixtures/*` | `run_eval` mới nối `OfflineAgent` (`FakeLookupTool`), chưa nối `ToolRegistry` thật & `OllamaClient` | Mất **8–11 điểm** mục D1 & D3 | Nối `OllamaClient` + `ToolRegistry` thật + `SkillLoader` + `SandboxEnvironment` per-task vào `run_eval.cpp`; biên tập đủ **10 task** trong `benchmark/tasks.json` (4 Easy: calc, file, lookup, memory; 4 Medium: `BM-05..08`; 2 Hard: `BM-H01..02` tự chủ); chạy live với Ollama và lưu `eval_summary.json` + trajectories | `run_eval --mode ollama --model <MODEL> --tasks benchmark/tasks.json` chạy qua đủ 10 task thật, xuất 10 file `trajectory_*.json` + `eval_summary.json` hợp lệ | 6 – 8 giờ | **Đỗ Hồng Ân** *(phối hợp Nam & Huy)* |
| **REM-05** | **P0** | `README.md` mâu thuẫn nghiêm trọng với code thật; thiếu Báo cáo PDF & Video YouTube Unlisted | `README.md`, `docs/`, Báo cáo PDF, Video YouTube | Tài liệu chưa được cập nhật sau đợt tích hợp tháng 12/2026 | Mất **12–13.5 điểm** mục E1, E2, E3 | (1) Viết lại `README.md` khớp 100% phiên bản CMake 3.30, cách cài/chạy Ollama, model tag, `--agent`, `--schedule`, `run_eval`; (2) Biên soạn Báo cáo PDF (kiến trúc, OOP/4 patterns, bảng C++17–26, kết quả benchmark 10 task & phân tích ca lỗi, tự chấm rubric); (3) Quay video demo Unlisted 5–10 phút | Mọi lệnh trong `README.md` copy-paste chạy đúng ngay lần đầu; PDF có đủ mục yêu cầu; link YouTube Unlisted mở xem được ở chế độ ẩn danh | 8 – 10 giờ | **Toàn nhóm** *(Nam chủ biên kiến trúc, Ân phần benchmark, Huy phần thuật toán, Anh phần Tool/Skill)* |
| **REM-06** | **P1** | Thiếu bộ 4 sơ đồ UML Mermaid chuẩn (bản tổng quan + bản chi tiết zoom được) | `docs/uml/` (tạo mới), Báo cáo PDF, `README.md` | Mới vẽ sơ đồ cục bộ lúc chốt header tháng 10 | Mất **3.0 điểm** mục A1 | Vẽ đủ 4 sơ đồ Mermaid chuẩn UML: (1) Full Class Diagram, (2) Agent Run Sequence Diagram, (3) Harness Batch Sequence Diagram, (4) System Component Diagram; xuất cả bản rút gọn cho PDF và file `.mmd`/`.svg` chi tiết | Cả 4 sơ đồ render không lỗi cú pháp Mermaid, đúng quan hệ kế thừa/composition/dependency và khớp tên class thật trong `include/` & `src/` | 3 – 4 giờ | **Trần Hồng Anh & Trương Hoàng Huy** |
| **REM-07** | **P1** | `ExecTool` chưa chạy lệnh hệ thống thật và thiếu xử lý timeout | `src/tools/exec_tool.h`, `src/tools/exec_tool.cpp` | Mới cài đặt 2 nhánh `workspace_info` và `list_files` bằng `std::filesystem` | Mất **1.5–2.0 điểm** mục C1 | Mở rộng `ExecTool` cho phép chạy tập lệnh allowlist an toàn (ví dụ kiểm tra/chạy lệnh đọc thông tin hoặc script kiểm tra trong `SandboxEnvironment`) bằng tiến trình con có giới hạn thời gian (timeout) và thu `stdout`/`stderr`, giữ nguyên chặn ký tự shell injection (`;`, `\|`, `&`, `` ` ``, `..`) | Unit test chứng minh `ExecTool` chạy lệnh hợp lệ trả `stdout`, chặn lệnh ngoài allowlist, và ngắt đúng khi vượt `timeout_ms` | 3 – 4 giờ | **Trần Hồng Anh** |
| **REM-08** | **P1** | `tests/deadline_extractor` gãy build ở chế độ Release (`-O3`) trên GCC 16 do `-Werror=array-bounds` | `tests/deadline_extractor/CMakeLists.txt:24, 47, 54` | Bật cứng `-Werror` kích hoạt false-positive `-Warray-bounds` của GCC 16 trong `<bits/regex.h>` | Gãy test suite TASK-17/21 khi chấm ở `CMAKE_BUILD_TYPE=Release` | Bỏ `-Werror` mặc định (chuyển thành option `EDUSCHEDULE_WERROR OFF`) hoặc thêm `-Wno-error=array-bounds` cho GCC | `cmake -S tests/deadline_extractor -B build-dl -DCMAKE_BUILD_TYPE=Release` build sạch và `ctest` PASS **4/4** | 0.5 giờ | **Võ Hoàng Nam** |
| **REM-09** | **P1** | Out-of-tree build làm trượt 2 test Python; `WebSearchTool` thiếu URL mặc định trong CLI; JSON mẫu trong `adaptive_recovery.md` sai tên trường | `src/agent/agent_cli.cpp:260, 425`, `skills/adaptive_recovery.md:27` | `find_repo_path` chỉ leo cây cha từ binary/cwd; `WebSearchTool(mock_search)` bỏ trống `endpointUrl`; tài liệu skill lệch schema tool | Làm trượt test khi giảng viên build ở `/tmp`; LLM đọc skill gọi sai tham số `schedule_solver` | (1) Truyền fallback đường dẫn source hoặc đọc `EDUSCHEDULE_REPO_ROOT` trong `find_repo_path`; (2) Truyền URL DuckDuckGo mặc định (hoặc env `EDUSCHEDULE_SEARCH_URL`) cho `WebSearchTool` trong `agent_cli.cpp`; (3) Sửa `adaptive_recovery.md:27` thành `"operation": "recovery_preview"` | Build ở thư mục ngoài cây repo chạy `ctest` đạt **11/11 PASS**; skill khớp 100% schema của `ScheduleSolverTool` | 1.5 giờ | **Võ Hoàng Nam & Trần Hồng Anh** |
| **REM-10** | **P2** | Lỗ hổng `starts_with` prefix trong `FileToolBase` & `SkillLoader`; thiếu Line Folding 75 octets trong `IcsExporter` | `src/tools/file_tool.cpp:82`, `src/agent/SkillLoader.cpp:153`, `src/harness/trajectory.cpp:169` | So sánh tiền tố chuỗi thay vì path component; chưa gập dòng dài `.ics` | Lỗ hổng bảo mật sibling directory; vi phạm nhỏ RFC 5545 mục 3.1 | Áp dụng cùng hàm `lexically_relative` đã viết đúng ở `SandboxEnvironment::isPathAllowed` cho `FileToolBase` và `SkillLoader`; thêm hàm gập dòng 75 byte UTF-8-safe trong `IcsExporter::toIcsString` | Test `/tmp/ws_secret` bị chặn 100%; file `.ics` import sạch vào Google Calendar/Outlook validator không có cảnh báo line length | 2 giờ | **Trần Hồng Anh & Đỗ Hồng Ân** |
| **REM-11** | **P2** | Xác nhận quy chế nhóm 4 người & giải trình gap Git 19.9 ngày | Hồ sơ nộp bài / Email giảng viên | Đề chuẩn ghi 1–3 người; đợt nghỉ giữa kỳ tạo gap 19.9 ngày | Rủi ro quy chế hành chính | Kiểm tra lại email/thông báo xác nhận nhóm 4 người của giảng viên và đính kèm xác nhận (nếu cần) trong mục Tự đánh giá của Báo cáo PDF; không can thiệp sửa lịch sử Git | Rõ ràng, minh bạch về quy chế trước ngày bảo vệ | 0.5 giờ | **Võ Hoàng Nam** (Trưởng nhóm) |
| **REM-12** | **P3** | Dọn file 0-byte, thư mục `skill/` trùng lặp và trích xuất trường `"thought"` thật vào `StepEvent` | `config/*.json`, `skill/`, `src/agent/TaskStatus.cpp`, `src/models/Course.cpp`, `src/tools/task_domain.cpp`, `src/agent/agent_loop.cpp:88` | Lịch sử chuyển giao các task cũ để lại file trống / code mồ côi | Làm người chấm rối mắt khi duyệt cây mã nguồn | Xóa hoặc điền dữ liệu cấu hình thật cho `config/*.json`; gộp/xóa `skill/` cũ sau khi Anh xác nhận; cho phép JSON decision có trường tùy chọn `"thought"` để ghi vào Trajectory sinh động hơn | Cây thư mục gọn sạch, không còn file `.cpp`/`.md`/`.json` 0 byte vô nghĩa | 2 giờ | **Toàn nhóm** |

---

## 17. Final Submission Checklist (Phase 15.17)

Trước khi nén file ZIP và nộp lên Moodle, nhóm phải đánh dấu `[x]` toàn bộ 15 mục kiểm tra cuối cùng sau:

- [ ] **1. Working tree sạch hoàn toàn:** `git status` trên nhánh nộp bài báo `nothing to commit, working tree clean`; đã xóa các file `.ics` tạm ở gốc repo và không đưa `build/`, `output/`, `.venv/` vào Git/ZIP.
- [ ] **2. Clean Out-of-tree Build & Full CTest PASS:** Copy repo sang một thư mục mới hoàn toàn, chạy `cmake -S . -B /tmp/test-build -DBUILD_TESTING=ON && cmake --build /tmp/test-build --parallel && ctest --test-dir /tmp/test-build --output-on-failure` đạt **100% PASS (`exit 0`)** ở cả chế độ `Debug` và `Release`.
- [ ] **3. Kiểm chứng Modern C++ đã lên Git:** Commit trên GitHub có đủ C++17 (>=4), C++20 (>=2), C++23 (`std::expected`, `std::print`) và C++26 (`std::views::concat` trong `scheduler.cpp` với `CXX_STANDARD 26`).
- [ ] **4. Bộ 10 Benchmark Tasks hoàn chỉnh:** `benchmark/tasks.json` có đủ tối thiểu 10 task (4 Easy, 4 Medium, 2 Hard) dùng tool thật.
- [ ] **5. `run_eval --mode ollama` chạy thật:** Đã chạy `run_eval --mode ollama` với model thật trên Ollama, lưu đủ 10 file `trajectory_<id>.json` và `eval_summary.json`.
- [ ] **6. `FunctionalEvaluator` có kiểm chứng âm tính (Negative Test):** Đã chứng minh Evaluator chấm trượt khi Agent trả lời sai hoặc không tạo đúng kết quả.
- [ ] **7. `ExecTool` và `WebSearchTool` hoàn chỉnh:** `ExecTool` chạy lệnh allowlist thật có timeout + bắt `stdout`/`stderr`; `WebSearchTool` có endpoint mặc định và fallback an toàn.
- [ ] **8. Vá lỗi `starts_with` Path Traversal:** Cả `SandboxEnvironment`, `FileToolBase` và `SkillLoader` đều dùng `lexically_relative` an toàn và khớp schema với `skills/*.md`.
- [ ] **9. Đủ 4 sơ đồ UML Mermaid:** Class Diagram toàn hệ thống, Sequence Diagram Agent Run, Sequence Diagram Harness Batch, Component Diagram (có bản tổng quan trong PDF và file chi tiết zoom được).
- [ ] **10. `README.md` đồng bộ 100% với thực tế:** Ghi đúng `CMake >= 3.30`, hướng dẫn cài thư viện, cài Ollama & pull model, lệnh build, lệnh chạy `--agent`, `--schedule`, lệnh chạy benchmark `run_eval`.
- [ ] **11. Báo cáo PDF hoàn chỉnh:** Có mô tả kiến trúc, OOP & 4 Design Patterns, bảng Modern C++, khó khăn & cách giải quyết, bảng kết quả 10 task benchmark + phân tích nguyên nhân các task thất bại, bảng tự chấm điểm theo Rubric.
- [ ] **12. Video Demo YouTube Unlisted:** Đã kiểm tra mở link trong cửa sổ ẩn danh (Incognito), âm thanh/hình ảnh rõ, demo thực tế không cắt ghép giả.
- [ ] **13. Không rò rỉ Secret / PAT:** Kiểm tra lại lần cuối không có API key, password ngrok hay GitHub PAT trong mã nguồn, `.ipynb` output cells và `.git/config`.
- [ ] **14. Quyền truy cập GitHub & Xác nhận nhóm 4 người:** Đã cấp quyền truy cập repository private cho tài khoản GitHub của giảng viên (theo hướng dẫn môn học) và xác nhận quy chế nhóm 4 thành viên.
- [ ] **15. Quy cách đóng gói ZIP:** Đặt tên file `.zip` đúng chuẩn MSSV/Tên nhóm theo quy định trên Moodle, giải nén thử trên máy sạch để kiểm tra không lỗi đường dẫn.

---

## Trả lời trực tiếp 8 câu hỏi kết luận cuối cùng

### 1. Dự án hiện tại có đáp ứng yêu cầu đồ án không?
**Đáp ứng khoảng 70–75% về mặt kỹ thuật cốt lõi (đặc biệt rất mạnh ở Thiết kế OOP, 4 Design Patterns, Modern C++17/20/23/26 và Thuật toán Lập lịch C++), NHƯNG CHƯA ĐÁP ỨNG ĐẦY ĐỦ để nghiệm thu cuối kỳ** do thiếu bộ 10 task benchmark chạy qua `run_eval --mode ollama`, `FunctionalEvaluator` còn chấm hình thức, `ExecTool` mới giả lập liệt kê file, root CMake với `BUILD_TESTING=ON` đang lỗi vì thiếu 5 file test, và thiếu gói tài liệu nộp bài (README cập nhật, 4 UML hoàn chỉnh, Báo cáo PDF, Video YouTube Unlisted).

### 2. Nếu nộp ngay, khoảng điểm hợp lý là bao nhiêu?
**Khoảng 64 – 70 / 100 điểm** *(giả định nhóm commit toàn bộ working tree hiện tại trước khi nén nộp; nếu chấm trực tiếp trên bản GitHub remote chưa có các thay đổi local hoặc giảng viên phạt nặng lỗi gãy lệnh `cmake -DBUILD_TESTING=ON`, điểm có thể giảm xuống mức **55 – 62 / 100**)*. Điểm thưởng Bonus hiện tại là **0 điểm**.

### 3. Ba nguyên nhân có khả năng làm mất điểm nhiều nhất?
1. **Hồ sơ Tài liệu, UML & Video chưa hoàn thiện (-16.5 điểm ước tính):** `README.md` chứa thông tin lỗi thời tự phủ nhận tính năng đã làm, chưa có Báo cáo PDF (6đ), chưa có Video YouTube Unlisted (5đ) và thiếu 2/4 sơ đồ UML chuẩn (3đ).
2. **Hệ thống Benchmark & Evaluator chưa khép kín (-11.0 điểm ước tính):** `benchmark/tasks.json` mới có 2/10 task (dùng tool giả), `run_eval --mode ollama` bị chặn cứng trả lỗi `exit 1`, và `FunctionalEvaluator` chấm đậu mọi câu trả lời khác rỗng.
3. **Lỗi gãy Build/Test mặc định ở Root CMake & Quy chế Git:** Lệnh `cmake -S . -B build -DBUILD_TESTING=ON` thất bại ngay lập tức do thiếu 5 file test của Trần Hồng Anh; working tree còn 26 file modified chưa commit; lịch sử Git có khoảng trống 19.9 ngày và nhóm 4 thành viên cần xác nhận ngoại lệ.

### 4. Năm việc cần thực hiện ngay lập tức?
1. **Khôi phục/viết bù 5 file test bị thiếu** trong `tests/` (`task18`, `task22`, `task26`, `task30`, `core02`) và bỏ `-Werror` ở `tests/deadline_extractor/CMakeLists.txt` để lệnh chuẩn `cmake -S . -B build && cmake --build build && ctest` chạy **PASS 100%** từ gốc repo (**REM-01, REM-08**).
2. **Dọn các file `.ics` rác và `git commit` sạch toàn bộ 26 file thay đổi** (đặc biệt là C++26 `std::views::concat` và tích hợp R05/R06/R10/R13) lên nhánh nộp bài (**REM-02**).
3. **Sửa `FunctionalEvaluator` chấm thực chất + Mở khóa `run_eval --mode ollama` + Gộp đủ 10 bài toán Benchmark (4 Easy, 4 Medium, 2 Hard)** vào `benchmark/tasks.json` rồi chạy lấy số liệu thật với Ollama (**REM-03, REM-04**).
4. **Nâng cấp `ExecTool` chạy lệnh allowlist thật có timeout**, truyền endpoint mặc định cho `WebSearchTool` trong CLI, sửa `starts_with` thành `lexically_relative` trong `FileToolBase`/`SkillLoader`, và sửa `find_repo_path` cho out-of-tree build (**REM-07, REM-09, REM-10**).
5. **Viết lại `README.md`, vẽ đủ 4 sơ đồ UML Mermaid, xuất Báo cáo PDF và quay Video YouTube Unlisted** (**REM-05, REM-06**).

### 5. Điều kiện tối thiểu để đạt mốc 80 điểm?
Hoàn thành **REM-01** (root CMake + CTest chạy xanh 100%), **REM-02** (commit sạch code C++26 & R10 lên Git), **REM-05** (cập nhật `README.md` chính xác + có Báo cáo PDF cơ bản + có Video YouTube Unlisted hoạt động) và có ít nhất bộ 10 task trong `benchmark/tasks.json` xuất được `eval_summary.json`. Chỉ riêng việc hoàn tất sạch build, README, PDF và Video đã kéo dự án từ ~68 lên **82 – 85 điểm**.

### 6. Điều kiện cần thiết để hướng tới mục tiêu 90–100 điểm?
Ngoài điều kiện mốc 80 điểm, nhóm bắt buộc phải:
1. Sửa `FunctionalEvaluator` có oracle/script kiểm chứng thật và có negative test chứng minh không bị false positive (**+2.5đ**);
2. Mở khóa `run_eval --mode ollama`, chạy thực nghiệm đủ 10 task (4-4-2) trên Ollama thật, xuất đủ 10 file `trajectory_*.json` + `eval_summary.json` và viết mục phân tích sâu nguyên nhân các task thất bại/độ trễ/token trong Báo cáo PDF (**+8.5đ**);
3. Vẽ đầy đủ, đúng chuẩn ký hiệu UML cả 4 sơ đồ Mermaid khớp với code (**+3.0đ**);
4. Nâng cấp `ExecTool` chạy tiến trình con allowlist có timeout + vá lỗi `starts_with` path prefix & JSON mẫu trong `adaptive_recovery.md` (**+2.5đ**);
5. Chuẩn bị kỹ 20 câu hỏi phản biện tại Mục 15.2 để cả 4 thành viên đều trả lời trôi chảy khi vấn đáp.

### 7. Có nên tiếp tục phát triển Bonus ở thời điểm hiện tại?
**KHÔNG.** Cả 3 hạng mục Bonus (GUI Agent, Vector Search, Multi-agent đa luồng) hiện đang ở mức 0% code C++ thực thi và đòi hỏi khối lượng cài đặt cũng như rủi ro lỗi đa luồng/mạng rất lớn. Toàn bộ 100% thời gian còn lại phải dồn cho lộ trình **P0 → P1** để lấy trọn 25–28 điểm cơ bản đang bị bỏ ngỏ. Chỉ khi nào toàn bộ 15 mục trong *Final Submission Checklist* đã đánh dấu `[x]` hoàn tất mà vẫn còn dư ít nhất 3 ngày trống thì mới nên cân nhắc Bonus 2 (gọi `/api/embed` của Ollama + tính Cosine Similarity trên bảng `memory_embeddings` đã tạo sẵn).

### 8. Phần nào vẫn chưa đủ dữ liệu để kết luận (`🔵 UNVERIFIED`)?
1. **Nội dung nguyên bản của 2 tệp `.docx`** (`OOP Project 2026 AI Agent(3).docx` và `PROJECT PLAN — EduSchedule-Agent.docx` không nằm trong workspace) và các điều chỉnh riêng trên lớp/Moodle của giảng viên (đặc biệt là **quy chế chấp thuận nhóm 4 thành viên**, hạn nộp chính xác và quy tắc đặt tên file ZIP).
2. **Hiệu năng & Success Rate thực tế trên Live Ollama Daemon** (tốc độ sinh token, tỷ lệ tuân thủ Strict JSON của model `qwen` thực tế trên đủ 10 task benchmark, và độ chính xác OCR thực tế của model Vision trên `bm08_timetable.png` với bản code hiện tại).
3. **Kiểm chứng Memory Leak / Undefined Behavior động bằng ASan/UBSan/Valgrind trên Linux:** Toolchain MinGW UCRT64 trên máy Windows hiện tại không đi kèm thư viện `libasan`/`libubsan` (nên chạy kiểm tra nhanh một lượt trên Linux/WSL hoặc Kaggle Linux container với `-fsanitize=address,undefined` trước khi nộp).
