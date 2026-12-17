# KẾ HOẠCH KHẮC PHỤC TOÀN DIỆN — EDUSCHEDULE-AGENT (OOP 2026)

- **Ngày lập kế hoạch:** 14/12/2026
- **Repository:** `E:/AntiGravity/AI Agent/AI-Agent` (nhánh hiện tại: `feature/r06-latest-integration`, HEAD `fa65006`)
- **Tài liệu đầu vào:** [PROJECT_AUDIT_REPORT.md](PROJECT_AUDIT_REPORT.md) và kiểm chứng trực tiếp mã nguồn C++/CMake/Python hiện hành.
- **Mục tiêu cốt lõi:**
  - Khắc phục triệt để toàn bộ lỗi build, lỗi tích hợp và lỗ hổng chức năng bắt buộc.
  - Nâng điểm dự báo Rubric từ **64 – 70 / 100** (xác nhận hiện tại: **68.5 / 100**) lên **93 – 97 / 100** điểm cơ bản (chưa tính Bonus).
  - **Không phá vỡ** các tính năng và bộ test đang hoạt động tốt (CORE-03 7/7, TASK-013 2/2, TASK-017/021 4/4, R05 25/25, R06 31/31, R11 E2E, R13 Hard).
  - **Hạn chế tối đa refactor không cần thiết** — ưu tiên sửa đúng điểm nghẽn, giữ nguyên interface đã chốt và kiến trúc OOP dễ giải thích cho từng thành viên khi bảo vệ.
  - **Phạm vi bước này:** Lập kế hoạch chi tiết, chưa chỉnh sửa mã nguồn.

---

## 1. Kết quả kiểm chứng chéo `PROJECT_AUDIT_REPORT.md` với mã nguồn thực tế

Trước khi chốt giải pháp kỹ thuật, toàn bộ các nhận định trọng yếu trong `PROJECT_AUDIT_REPORT.md` đã được đối chiếu lại trực tiếp trên các file header/source và `git diff`. Kết quả:

### 1.1. Các phát hiện trọng yếu ĐƯỢC XÁC NHẬN CHÍNH XÁC 100%
1. **Root CMake gãy ở bước Generate khi `BUILD_TESTING=ON`:** `CMakeLists.txt:330–399` khai báo 5 target test (`task18_exec_dag_test`, `task22_decomposer_bootstrapper_test`, `task26_tool_registry_repository_test`, `task30_file_repo_scheduler_integration_test`, `core02_skill_loader_registry_test`) nhưng 5 file `.cpp` tương ứng không tồn tại trong `tests/`.
2. **Working tree chứa 26 file modified (+2,185 / -193 dòng) chưa commit:** Bao gồm thay đổi C++26 `std::views::concat` (`src/scheduler/scheduler.cpp:597–614`, `CMakeLists.txt:86`), đăng ký toàn bộ tool vào `ai_agent` (`CMakeLists.txt:100–126`, `src/agent/agent_cli.cpp`), R05/R06/R10 và 2 file `.ics` rác chưa ignore ở gốc repo (`CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`).
3. **`FunctionalEvaluator` và `VLMEvaluator` chấm đậu hình thức:** `src/harness/evaluator.h:161` dùng `hasSuccessfulToolCall || !trajectory.getFinalAnswer().empty()` và bỏ qua hoàn toàn `task.eval_script`; `src/harness/evaluator.h:183` chỉ kiểm tra `!empty() && isSuccess()`.
4. **`benchmark/tasks.json` thiếu 8/10 task và `run_eval --mode ollama` bị khóa cứng:** `benchmark/tasks.json` mới có 2 task mẫu (`BM-S01`, `BM-S02`) dùng `FakeLookupTool`; `benchmark/run_eval.cpp:252–257` trả `exit 1` cho `--mode ollama` và dòng `279` hardcode `KeywordEvaluator` cho mọi task.
5. **`ExecTool` chưa thực thi tiến trình hệ thống thực tế:** `src/tools/exec_tool.h:11–15` và `src/tools/exec_tool.cpp:63–91` chỉ hỗ trợ 2 thao tác nội bộ (`workspace_info`, `list_files`) qua `std::filesystem`, không mở tiến trình con, không thu `stdout`/`stderr` process và không có timeout.
6. **Lỗ hổng prefix đường dẫn & lệch schema Skill:** `src/tools/file_tool.cpp:82` và `src/agent/SkillLoader.cpp:153` dùng `targetStr.starts_with(rootStr)` (trong khi `src/harness/environment.h:98–105` đã dùng `lexically_relative` an toàn). `skills/adaptive_recovery.md:27` ghi sai khóa JSON mẫu `"action": "preview_recovery"` trong khi `src/tools/ScheduleSolverTool.cpp:178–196` yêu cầu `"operation": "recovery_preview"`.
7. **Lỗi biên dịch Release trên GCC 16 & Out-of-tree path:** `tests/deadline_extractor/CMakeLists.txt:24` bật cứng `-Werror` gây lỗi `-Werror=array-bounds` bên trong `<bits/regex.h>` ở `-O3`. `src/agent/agent_cli.cpp:260–287` (`find_repo_path`) không tìm được `skills/` và `assets/mock_web_search.json` khi binary nằm ngoài cây repo.
8. **Hồ sơ nộp bài & Bonus:** `README.md:32, 42, 81–125` lỗi thời nghiêm trọng; thiếu bộ 4 sơ đồ UML chuẩn, Báo cáo PDF, Video YouTube Unlisted; 3 hạng mục Bonus đều ở mức 0% code C++ thực thi.

### 1.2. 4 điểm hiệu chỉnh chính xác hóa từ kiểm chứng mã nguồn (tránh sửa nhầm / tránh regression)
1. **`WebSearchTool` đã có URL mặc định DuckDuckGo (`src/tools/web_search_tool.h:25–28`):** Constructor khai báo `std::string endpointUrl = "https://api.duckduckgo.com/"`. Do đó `agent_cli.cpp:425` (`WebSearchTool(mock_search)`) **đã gọi online DuckDuckGo trước**, không phải để rỗng `""` như ghi nhận ban đầu trong Audit Report. Nguyên nhân `web_search` thất bại ở out-of-tree `task025_http` là do (a) HTTPS gặp `ssl_error` khi chưa đặt `CURL_CA_BUNDLE`, và (b) `find_repo_path()` không thấy `assets/mock_web_search.json` để fallback. Kế hoạch chỉ cần thêm tùy chọn env `EDUSCHEDULE_SEARCH_URL` + sửa `find_repo_path()`, **không cần sửa constructor mặc định**.
2. **Bẫy regression ẩn trong `tests/run_eval_cli_test.py:58–86`:** File test Python này đang assert cứng `total_tasks == 2`, chuỗi `"[1/2] [PASS] BM-S01"` và assert rằng `--mode ollama` **phải trả `exit 1`** với chuỗi `"ToolRegistry"` trên `stderr`! Khi nâng cấp `benchmark/tasks.json` lên 10 task và mở khóa `--mode ollama`, bắt buộc phải cập nhật đồng bộ `tests/run_eval_cli_test.py` (tách fixture 2 task riêng trong test cho ca offline nhanh và thêm HTTP mock server cho ca `--mode ollama`).
3. **Bất nhất nhỏ trong `create_llm_client()` (`src/client/ollama_client.cpp:558–565`):** Hàm factory chỉ nhận `backend == "ollama"`, trong khi `LLMConfig::backend` (`include/client/llm_client.h:40`) quy định `"local_ollama"` hoặc `"kaggle_remote"`. Cần bổ sung nhận cả 3 giá trị này để `run_eval` dùng được factory nhất quán.
4. **Thông số kỹ thuật chính xác của Scheduler & BM-H01 để ghi đúng trong Báo cáo PDF:** `src/scheduler/scheduler.h:23–28` dùng `slotGranularity = 30 phút`, `preferredSessionLength = 120 phút`, `maximumSessionLength = 180 phút`; `src/scheduler/priority_strategy.h:45–47` đặt mặc định `PriorityWeights{1.0, 1.0, 1.0}`; và `benchmark/r13/bm_h01_recovery.json:76` yêu cầu phục hồi `90 phút` cho `T_CODE` (không phải 120 phút).

---

## 2. Lộ trình khắc phục chi tiết theo 8 Giai đoạn (Phases 1 – 8)

> **Quy ước ký hiệu:**
> - **Mức độ ưu tiên:** `P0 — BLOCKER` (bắt buộc để build/nộp bài/đạt >=80đ), `P1 — HIGH` (tác động mạnh để đạt 90–100đ), `P2 — MEDIUM` (ổn định, bảo mật sâu, sạch code), `P3 — OPTIONAL` (chỉ làm khi Phase 1–7 đạt 100%).
> - **Tổng điểm cải thiện Rubric:** Tính không trùng lặp (non-overlapping), cộng dồn từ mức nền xác nhận **68.5 / 100** lên mục tiêu **93 – 97 / 100**.

---

### Phase 1: Build stability và critical blockers

#### REM-101: Khôi phục / bổ sung 5 file test thiếu để khơi thông Root CMake (`BUILD_TESTING=ON`)
- **Task ID:** `REM-101`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** Khả năng clean build & test từ gốc repository (Phase 2); Quy định đóng góp test + source (Phase 8); Mục E1 hướng dẫn build/test.
- **Hiện trạng:** `CMakeLists.txt:330–399` đăng ký 5 target (`task18_exec_dag_test`, `task22_decomposer_bootstrapper_test`, `task26_tool_registry_repository_test`, `task30_file_repo_scheduler_integration_test`, `core02_skill_loader_registry_test`), nhưng 5 file `.cpp` tương ứng không có trong `tests/`, làm `cmake -S . -B build -DBUILD_TESTING=ON` thất bại với `exit 1`.
- **Root cause:** Trần Hồng Anh đã commit phần đăng ký target vào `CMakeLists.txt` nhưng chưa commit 5 file nguồn kiểm thử (hoặc chưa đưa từ nhánh/máy cá nhân lên nhánh tích hợp; thống kê Git cho thấy `test_add = 0` đối với Anh).
- **File cần chỉnh sửa:**
  - Tạo/khôi phục: `tests/task18_exec_dag_test.cpp`, `tests/task22_decomposer_bootstrapper_test.cpp`, `tests/task26_tool_registry_repository_test.cpp`, `tests/task30_file_repo_scheduler_integration_test.cpp`, `tests/core02_skill_loader_registry_test.cpp`.
  - Kiểm tra đối chiếu (chỉ sửa nếu link thiếu lib trên Windows/Linux): `CMakeLists.txt:330–399`.
- **Giải pháp kỹ thuật:**
  - Bước 1: Kiểm tra máy cá nhân / nhánh `origin/Tran-Hong-Anh` của Trần Hồng Anh xem đã có sẵn 5 file test chưa; nếu có thì khôi phục và rà soát khớp API hiện tại.
  - Bước 2: Nếu không còn bản gốc, Anh viết 5 file test gọn, trực tiếp, không phụ thuộc thư viện ngoài (dùng `assert`/hàm `check()` chuẩn giống `calculator_tool_test.cpp`), mỗi file kiểm thử thực chất đúng hợp đồng của module liên quan:
    - `task18_exec_dag_test.cpp`: `ExecTool` trong `SandboxEnvironment` vs `NativeEnvironment` + `DependencyDAG` (thêm task, phụ thuộc, chặn tự khuyên/chu trình 2 đỉnh/trùng ID).
    - `task22_decomposer_bootstrapper_test.cpp`: `TaskDecomposer` (4 pattern, bảo toàn tổng phút, DAG) + `WorkspaceBootstrapper` (tạo 5 template trong thư mục tạm, chặn `..`).
    - `task26_tool_registry_repository_test.cpp`: `ToolRegistry` (Default-Deny, `allowTool`/`denyTool`, duplicate/unknown, `exportToolsSchemaJson`, `autoSyncResults`) + `TaskLookupTool` + `TaskManagementTool`.
    - `task30_file_repo_scheduler_integration_test.cpp`: `WriteFileTool` → `ReadFileTool` → `InMemoryTaskRepository` → `ScheduleSolverTool` (luồng tích hợp dữ liệu thật).
    - `core02_skill_loader_registry_test.cpp`: `SkillLoader::load`, `loadAll`, `selectSkills` (khớp từ khóa Việt–Anh, `maxResults`, chặn path traversal) kết hợp `ToolRegistry` (skill không tự nâng quyền).
- **Dependency:** Không có (làm ngay đầu tiên).
- **Acceptance criteria:**
  1. `cmake -S . -B build-verify -G Ninja -DBUILD_TESTING=ON` thoát `0` (0 lỗi configure/generate).
  2. `cmake --build build-verify --parallel` biên dịch toàn bộ target thành công `exit 0`.
  3. Cả 5 test mới chạy riêng qua `ctest --test-dir build-verify -R "(task18|task22|task26|task30|core02)" --output-on-failure` đều **PASS 100%**.
- **Test case cần bổ sung:** Chính là bộ assertion tích cực + âm tính (input lỗi, path traversal, Default-Deny, chu trình DAG) trong 5 file `.cpp` trên.
- **Ước lượng thời gian:** 3 – 4 giờ (giảm còn 1 giờ nếu Anh còn file gốc trên máy).
- **Người phụ trách đề xuất:** **Trần Hồng Anh** *(Võ Hoàng Nam review CMake linking)*.
- **Điểm rubric có thể cải thiện:** **Gỡ Blocker toàn cục** (ngăn trừ điểm nặng ở bước chấm build mặc định) + gián tiếp đóng góp **+1.0 điểm** độ tin cậy ở E1 & cân bằng Git (`test_add` của Anh từ 0 lên ~600–900 dòng).
- **Rủi ro regression:** Rất thấp (chỉ thêm file test mới, không sửa production code). Lưu ý dùng `std::filesystem::temp_directory_path()` và dọn thư mục tạm sau khi test xong để không để rác trong repo.

---

#### REM-102: Dọn vệ sinh working tree và commit có cấu trúc 26 file thay đổi lên Git
- **Task ID:** `REM-102`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** Git hygiene, đồng bộ source thực tế lên remote GitHub (Phase 8), đưa C++26 `std::views::concat` và R10 lên lịch sử Git.
- **Hiện trạng:** Working tree nhánh `feature/r06-latest-integration` có 26 file modified chưa commit (`+2,185 / -193`), 2 file `.ics` sinh tạm chưa ignore ở gốc repo (`CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`) cùng `task24_schedule.ics`, và 5 đường dẫn untracked (`benchmark/fixtures/`, `benchmark/r13/`, `docs/R09.md`, `docs/R10_Tool_Registry.md`, `kaggle/`).
- **Root cause:** Nhóm liên tục tích hợp R05/R06/R09/R10/R13 cục bộ trên máy của Nam nhưng chưa tách commit bàn giao sạch sau khi kiểm thử cục bộ.
- **File cần chỉnh sửa:**
  - Xóa file rác sinh tạm ở gốc repo: `CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`, `task24_schedule.ics`.
  - Cập nhật nhẹ `.gitignore` (nếu cần chặn `output/`, các file `.ics` tạm ở root).
  - Stage & commit theo từng cụm logic rõ ràng toàn bộ 26 file modified và `benchmark/fixtures/`, `benchmark/r13/`, `docs/R09.md`, `docs/R10_Tool_Registry.md` (giữ nguyên quy ước `AGENTS.md`: không `git add .` bừa bãi, không commit `build/`, kiểm tra tên notebook `kaggle/`).
- **Giải pháp kỹ thuật:**
  - Kiểm tra `git diff` từng nhóm file để xác nhận không có API key/password hay debug print thừa.
  - Chia thành 3–4 commit sạch theo đúng nội dung (ví dụ: `feat(r09): integrate C++26 std::views::concat in Scheduler`, `feat(r10): wire domain tools and SQLite into agent CLI`, `feat(r05,r06): harden CLI, web_search TLS, and regression tests`, `feat(r13): add hard benchmark fixtures and verifier`).
  - Không reset, không rebase sửa lùi lịch sử cũ, không force push.
- **Dependency:** `REM-101` (nên commit ngay sau hoặc song song trước khi bước sang Phase 2 để tạo baseline sạch).
- **Acceptance criteria:**
  1. `git status --short` báo `working tree clean` (trừ các file đang chủ động làm ở phase tiếp theo).
  2. Remote GitHub đã có đủ commit chứa `std::views::concat` (`src/scheduler/scheduler.cpp`), `CXX_STANDARD 26` (`CMakeLists.txt`), `R10` và `R13`.
  3. Không còn file `.ics` sinh tạm hay file build trong gốc repository.
- **Test case cần bổ sung:** Chạy smoke check `git diff --check` (kiểm trailing whitespace như dòng 596/598/604 `scheduler.cpp` mà `docs/R09.md` từng ghi nhận) và quét regex bí mật (`token|password|ngrok|ghp_`) trước khi push.
- **Ước lượng thời gian:** 1 – 1.5 giờ.
- **Người phụ trách đề xuất:** **Võ Hoàng Nam** *(phối hợp Trương Hoàng Huy xác nhận diff R09 và Đỗ Hồng Ân xác nhận diff `web_search`/`sqlite`)*.
- **Điểm rubric có thể cải thiện:** **Bảo vệ +3.0 điểm mục B1 (C++26)** và **+2.0 điểm mục C1 (R10 tools)** khỏi nguy cơ bị chấm 0 nếu giảng viên clone từ GitHub remote.
- **Rủi ro regression:** Trung bình nếu stage nhầm file rác hoặc vô tình bỏ sót fixture của test (`benchmark/fixtures/*`). Khắc phục bằng cách chạy full CTest trên một thư mục clone/copy sạch ngay sau khi commit.

---

#### REM-103: Sửa lỗi biên dịch Release GCC 16 (`tests/deadline_extractor`) và lỗi đường dẫn out-of-tree (`find_repo_path`)
- **Task ID:** `REM-103`
- **Mức độ ưu tiên:** `P1 — HIGH`
- **Yêu cầu chính thức liên quan:** Build portability trên máy mới & Clean out-of-tree CTest (Phase 2); Skill loading từ mọi `cwd` (Mục C3).
- **Hiện trạng:**
  1. `tests/deadline_extractor/CMakeLists.txt:24, 47, 54` đặt cứng `-Werror`, dẫn đến lỗi biên dịch `-Werror=array-bounds` bên trong `<bits/regex.h>:99` của GCC 16.1.0 khi build `-DCMAKE_BUILD_TYPE=Release` (`-O3`).
  2. `src/agent/agent_cli.cpp:260–291` (`find_repo_path`) và `src/agent/schedule_cli.cpp:202–222` (`skills_path`) chỉ tìm ngược lên từ thư mục chứa binary và `cwd`. Khi build out-of-tree (như `/tmp/build-audit`) và chạy test trong `tempfile.TemporaryDirectory()`, `ai_agent.exe` không tìm thấy `skills/` và `assets/mock_web_search.json`, làm trượt `r06_cli_skill_paths` và `available_task025_http`.
- **Root cause:** Hardcode `-Werror` không phân biệt compiler version/build mode; không có biến môi trường hoặc fallback đường dẫn nguồn biên dịch cho tài nguyên tĩnh của repo.
- **File cần chỉnh sửa:**
  - `tests/deadline_extractor/CMakeLists.txt:21–55`
  - `CMakeLists.txt` (chỉ thêm `target_compile_definitions(ai_agent PRIVATE EDUSCHEDULE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")`)
  - `src/agent/agent_cli.cpp:260–291`
  - `src/agent/schedule_cli.cpp:202–222`
- **Giải pháp kỹ thuật:**
  - Trong `tests/deadline_extractor/CMakeLists.txt`: giữ `-Wall -Wextra -Wpedantic`, chỉ bật `-Werror` qua option `option(EDUSCHEDULE_WERROR "Treat warnings as errors" OFF)` (hoặc thêm `-Wno-error=array-bounds` khi `CMAKE_CXX_COMPILER_ID STREQUAL "GNU"`).
  - Trong `find_repo_path()` và `skills_path()`: giữ nguyên thứ tự ưu tiên cũ (1. `exe_dir` leo ngược, 2. `cwd` leo ngược), chỉ bổ sung thêm 2 fallback phía sau: 3. Biến môi trường `EDUSCHEDULE_REPO_ROOT` (nếu có), 4. Macro `EDUSCHEDULE_SOURCE_DIR` (nếu tồn tại trên đĩa). Cách này không đổi hành vi khi đóng gói binary di động, đồng thời đảm bảo mọi out-of-tree CTest PASS 100%.
- **Dependency:** `REM-102` (sửa trên nền commit sạch).
- **Acceptance criteria:**
  1. `cmake -S tests/deadline_extractor -B /tmp/dl-rel -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build /tmp/dl-rel && ctest --test-dir /tmp/dl-rel --output-on-failure` đạt **4/4 PASS (`exit 0`)**.
  2. Build root tại một thư mục hoàn toàn ngoài cây repo (`cmake -S . -B /tmp/oot-build -DBUILD_TESTING=ON`) và chạy `ctest --test-dir /tmp/oot-build --output-on-failure`: cả `r06_cli_skill_paths` và `task025_http` đều **PASS 100%**.
- **Test case cần bổ sung:** `TST-OUTOFTREE-CLI` — chạy `cli_skill_test.py` và `agent_http_test.py` với binary đặt ở thư mục ngoài cây repo và `cwd` là thư mục tạm rỗng.
- **Ước lượng thời gian:** 1 giờ.
- **Người phụ trách đề xuất:** **Võ Hoàng Nam**.
- **Điểm rubric có thể cải thiện:** **+0.25 điểm** mục C3 (Skill loading ổn định) + loại bỏ rủi ro giảng viên chấm ở chế độ Release hoặc out-of-tree bị trượt test.
- **Rủi ro regression:** Thấp. Cần kiểm tra `tests/r06/cli_skill_test.py` ca `no-match` và `explicit-fixture-directory` vẫn ưu tiên `--skills-dir` tường minh trước fallback.

---

### Phase 2: Mandatory requirements compliance

#### REM-201: Nâng cấp `ExecTool` thực thi tiến trình con allowlisted thật kèm `stdout`/`stderr` và Timeout
- **Task ID:** `REM-201`
- **Mức độ ưu tiên:** `P1 — HIGH`
- **Yêu cầu chính thức liên quan:** 5 nhóm Tool cơ bản (`exec` chạy lệnh hợp lệ, trả `stdout`/`stderr`, xử lý lỗi và timeout — Mục C1, 10 điểm).
- **Hiện trạng:** `src/tools/exec_tool.cpp:63–91` chỉ xử lý 2 nhánh C++ nội bộ `workspace_info` và `list_files` bằng `std::filesystem`, chưa hề thực thi tiến trình hệ thống nào và không có timeout.
- **Root cause:** Bản đầu tiên trong TASK-18 chọn giải pháp mô phỏng siêu an toàn để tránh shell injection nhưng chưa đáp ứng đầy đủ tiêu chí tool `exec` thực thụ của đề bài.
- **File cần chỉnh sửa:**
  - `src/tools/exec_tool.h`
  - `src/tools/exec_tool.cpp`
  - `tests/task18_exec_dag_test.cpp`
- **Giải pháp kỹ thuật:**
  - Giữ nguyên 100% tương thích ngược với 2 lệnh cũ `{"command":"workspace_info"}` và `{"command":"list_files","path":"."}` (để không làm vỡ bất kỳ test/script cũ nào).
  - Bổ sung cơ chế chạy lệnh OS **không qua shell** (`CreateProcessA` trên Windows với `WaitForSingleObject(proc, timeoutMs)` + pipe đọc `stdout`/`stderr` + `TerminateProcess` khi quá hạn; trên POSIX dùng `fork`/`execvp`/`poll`/`kill(SIGKILL)`) với một **allowlist lệnh an toàn cố định** trong `workingDir = environment_->getWorkingDir()`, ví dụ: `python --version`, `cmake --version`, `git status --short`, `dir`/`ls` hoặc chạy script kiểm tra nằm trong sandbox (`args` dạng mảng chuỗi `["--version"]`, **tuyệt đối không nối chuỗi gửi `cmd.exe /c` hoặc `/bin/sh -c`** để miễn nhiễm 100% với shell injection `; | & $() >`).
  - Hỗ trợ trường tùy chọn `timeout_ms` (mặc định `5000`, tối đa `15000`) và giới hạn kích thước output (ví dụ `64 KiB`) tránh tràn RAM.
  - Bổ sung `schema()` JSON rõ ràng cho `ExecTool` để `AgentLoop` đưa vào System Prompt.
  - Trả JSON gọn gồm `exit_code`, `stdout`, `stderr`, `timed_out` (hoặc thông báo lỗi tường minh khi bị từ chối / quá hạn).
- **Dependency:** `REM-101` (cần `tests/task18_exec_dag_test.cpp` để kiểm thử ngay).
- **Acceptance criteria:**
  1. `ExecTool` từ chối chạy khi `!environment_->isSandbox()`.
  2. Chạy lệnh allowlisted hợp lệ thu được đúng `stdout`, `stderr` và `exit_code == 0`.
  3. Chặn mọi lệnh ngoài allowlist (vd: `rm`, `del`, `powershell`, `cmd`, `format`) và chặn tham số path traversal `..`.
  4. Lệnh chạy vượt quá `timeout_ms` bị ngắt tiến trình con đúng thời hạn và trả `ToolResult{false, "Command timed out..."}` mà không làm treo tiến trình cha.
- **Test case cần bổ sung:** `TST-EXEC-PROC` trong `tests/task18_exec_dag_test.cpp`: (a) lệnh allowlist thành công, (b) lệnh trả exit code != 0 + stderr, (c) lệnh bị cấm ngoài allowlist, (d) lệnh vượt timeout (vd: chạy python sleep quá 500 ms với `timeout_ms = 300`), (e) tương thích ngược `workspace_info` & `list_files`.
- **Ước lượng thời gian:** 3 – 4 giờ.
- **Người phụ trách đề xuất:** **Trần Hồng Anh**.
- **Điểm rubric có thể cải thiện:** **+1.5 điểm** mục C1 (`8.0 → 9.5/10`).
- **Rủi ro regression:** Trung bình (lập trình Win32 pipe + `CreateProcessA` dễ bị deadlock nếu buffer pipe đầy khi chưa đọc trong lúc chờ process). Khắc phục: đọc pipe không chặn (`PeekNamedPipe` vòng lặp 20 ms kiểm tra đồng thời thời gian trôi qua vs `timeout_ms`), đóng write-end pipe ở process cha ngay sau `CreateProcessA`, bọc mọi `HANDLE` bằng RAII deleter.

---

#### REM-202: Vá lỗ hổng Sibling Prefix Path Traversal (`FileToolBase`, `SkillLoader`) và sửa schema mẫu trong `skills/adaptive_recovery.md`
- **Task ID:** `REM-202`
- **Mức độ ưu tiên:** `P1 — HIGH`
- **Yêu cầu chính thức liên quan:** An toàn giới hạn workspace của `FileTool` (Mục C1, Phase 6.7); Tính chính xác của Skill System (Mục C3, Phase 3.3).
- **Hiện trạng:**
  1. `src/tools/file_tool.cpp:82` (`FileToolBase::isPathSafe`) và `src/agent/SkillLoader.cpp:153` (`SkillLoader::load`) dùng `targetStr.starts_with(rootStr)`. Nếu workspace là `C:\tmp\ws`, đường dẫn `C:\tmp\ws_secret\leak.txt` vượt qua `starts_with`!
  2. `skills/adaptive_recovery.md:27` hướng dẫn LLM gọi `schedule_solver` với `"action": "preview_recovery"`, trong khi `src/tools/ScheduleSolverTool.cpp:178–190` từ chối trường `action` và chỉ nhận `{"operation": "recovery_preview", "missed_session_id": "..."}`.
- **Root cause:** So sánh chuỗi thay vì path components; tài liệu skill viết trước khi chốt contract JSON cuối cùng của `ScheduleSolverTool`.
- **File cần chỉnh sửa:**
  - `src/tools/file_tool.cpp:68–87`
  - `src/agent/SkillLoader.cpp:142–160`
  - `skills/adaptive_recovery.md:24–30`
  - `tests/core02_skill_loader_registry_test.cpp` và `tests/task30_file_repo_scheduler_integration_test.cpp`
- **Giải pháp kỹ thuật:**
  - Thay phép so sánh `starts_with` ở cả `FileToolBase::isPathSafe()` và `SkillLoader::load()` bằng đúng logic đã kiểm chứng tốt ở `SandboxEnvironment::isPathAllowed()` (`src/harness/environment.h:98–105`):
    ```cpp
    const auto relative = canonicalTarget.lexically_relative(canonicalRoot);
    if (relative.empty() || relative == std::filesystem::path(".")) {
        return canonicalTarget == canonicalRoot;
    }
    return !relative.is_absolute() && *relative.begin() != std::filesystem::path("..");
    ```
  - Đồng thời trong `SkillLoader::load()`, kiểm tra thêm `canonicalTarget != canonicalBase` (file phải nằm *bên trong* thư mục skill).
  - Trong `skills/adaptive_recovery.md:26–29`, sửa JSON ví dụ thành:
    ```json
    {
      "operation": "recovery_preview",
      "missed_session_id": "session_oop_03"
    }
    ```
  - Rà soát nhanh 3 file `skills/*.md` còn lại (`deadline_extraction.md`, `task_decomposition.md`, `study_habits_optimization.md`) để bảo đảm tên tool và tên field JSON khớp 100% với `schema()` của tool thật.
- **Dependency:** `REM-101` (để chạy test ngay trong `core02` và `task30`).
- **Acceptance criteria:**
  1. `ReadFileTool`, `WriteFileTool` và `SkillLoader` từ chối tuyệt đối đường dẫn thư mục anh em cùng prefix (vd: `ws` vs `ws_secret/a.txt`).
  2. Mọi ví dụ JSON trong 4 file `skills/*.md` đều pass kiểm tra schema của tool tương ứng.
  3. Toàn bộ test `r06_deterministic` (31/31) và `core02_skill_loader_registry` PASS.
- **Test case cần bổ sung:** `TST-PATH-SIBLING` — tạo 2 thư mục song song `temp/ws` và `temp/ws_secret`, thử đọc/ghi/load skill trỏ tới `../ws_secret/secret.md` và đường dẫn tuyệt đối `temp/ws_secret/secret.md`, xác nhận bị chặn 100%.
- **Ước lượng thời gian:** 1 – 1.5 giờ.
- **Người phụ trách đề xuất:** **Trần Hồng Anh**.
- **Điểm rubric có thể cải thiện:** **+0.5 điểm** mục C1 (`9.5 → 10.0/10`) + **+0.25 điểm** mục C3 (Skill đúng schema, tăng tỷ lệ thành công benchmark recovery!).
- **Rủi ro regression:** Rất thấp. Cần cẩn thận xử lý trường hợp ổ đĩa khác nhau trên Windows (`lexically_relative` trả về path rỗng `""`, khi đó `canonicalTarget == canonicalRoot` sẽ là `false` → chặn đúng).

---

#### REM-203: Bổ sung RFC 5545 Line Folding (75 octets) cho `IcsExporter` và tùy chọn cấu hình endpoint `WebSearchTool`
- **Task ID:** `REM-203`
- **Mức độ ưu tiên:** `P2 — MEDIUM`
- **Yêu cầu chính thức liên quan:** Chuẩn RFC 5545 của ICS Export (Phase 6.6); Tính ổn định cấu hình của `WebSearchTool` (Phase 3.2).
- **Hiện trạng:**
  1. `src/harness/trajectory.cpp:169–201` đã đúng CRLF, UTC, escaping, nhưng chưa gập dòng dài quá 75 octets theo RFC 5545 mục 3.1 (đặc biệt dễ xảy ra khi `DESCRIPTION` đính kèm nhiều URL dài từ `WebSearchTool`).
  2. `WebSearchTool` (`src/tools/web_search_tool.h:27`) có mặc định `"https://api.duckduckgo.com/"` nhưng chưa đọc biến môi trường tùy chọn (vd: `EDUSCHEDULE_SEARCH_URL`) để đổi sang SearXNG/endpoint cục bộ hoặc tắt online khi cần test offline thuần mà không đổi code.
- **Root cause:** Tối giản ở lần cài đặt TASK-16 và TASK-20.
- **File cần chỉnh sửa:**
  - `src/harness/trajectory.cpp:169–201`
  - `src/agent/agent_cli.cpp:425` (đọc env `EDUSCHEDULE_SEARCH_URL` nếu có, giữ nguyên mặc định DuckDuckGo nếu không đặt)
  - `tests/trajectory_ics_test.cpp` và `tests/web_search_tool_test.cpp`
- **Giải pháp kỹ thuật:**
  - Thêm hàm helper `foldContentLine(std::string_view line)` trong anonymous namespace của `src/harness/trajectory.cpp`: gập mỗi content line dài > 75 bytes thành các đoạn <= 75 octets (74 octets cho dòng nối bắt đầu bằng 1 dấu cách `' '`), tránh cắt giữa chuỗi byte UTF-8 đa byte (`(ch & 0xC0) == 0x80`), nối bằng `"\r\n "`.
  - Áp dụng `foldContentLine` cho các trường văn bản có thể dài (`SUMMARY`, `DESCRIPTION`, `UID`).
- **Dependency:** `REM-102`.
- **Acceptance criteria:**
  1. Mọi dòng vật lý trong output `.ics` (tách bởi `\r\n`) đều có độ dài `<= 75` bytes, không có ký tự UTF-8 bị gãy giữa chừng, và không có `\r\r\n`.
  2. Các test `trajectory_ics`, `ics_exporter_tool`, `r11_sqlite_ics_trajectory`, `web_search_tool` đều PASS 100%.
- **Test case cần bổ sung:** `TST-ICS-FOLD` trong `tests/trajectory_ics_test.cpp`: tạo `IcsEvent` có `SUMMARY` và `DESCRIPTION` dài > 200 bytes chứa tiếng Việt có dấu UTF-8 + 2 URL dài; kiểm tra mọi dòng `<= 75` bytes và khi unfold (`\r\n ` → `""`) khôi phục nguyên văn nội dung.
- **Ước lượng thời gian:** 1.5 giờ.
- **Người phụ trách đề xuất:** **Đỗ Hồng Ân**.
- **Điểm rubric có thể cải thiện:** Củng cố vững chắc chất lượng kỹ thuật mục C1 & độ tin cậy demo import Google Calendar/Outlook (Phase 6.6).
- **Rủi ro regression:** Thấp. Cần kiểm tra lại `tests/r11_sqlite_ics_trajectory_test.cpp:210–215` (tìm chuỗi `SUMMARY:...` và URL) — vì tiêu đề ở R11 ngắn (< 50 bytes) nên không bị gập, còn nếu URL nằm trong `DESCRIPTION` bị gập có thể cần unfold trước khi `find`, nên kiểm tra ngay sau khi sửa!

---

### Phase 3: OOP và Design Patterns

#### REM-301: Hoàn thiện `FunctionalEvaluator` thực chất + Strategy Factory chọn `IEvaluator` theo `eval_type`
- **Task ID:** `REM-301`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** Strategy Pattern đúng context tại `IEvaluator` (Mục A3, 10 điểm); `FunctionalEvaluator` phân biệt đúng/sai bằng negative test (Mục D2, 5 điểm; Phase 3.6 & 4.2).
- **Hiện trạng:**
  1. `src/harness/evaluator.h:130–166`: `FunctionalEvaluator::evaluate()` bỏ qua `task.eval_script` và chấm `result.passed = hasSuccessfulToolCall || !trajectory.getFinalAnswer().empty();` → **False Positive nghiêm trọng** (Agent trả lời sai hoàn toàn vẫn PASS `1.0`).
  2. `src/harness/evaluator.h:171–191`: `VLMEvaluator` chỉ kiểm tra `!finalAnswer.empty() && isSuccess()`.
  3. `benchmark/run_eval.cpp:279`: Hardcode `std::make_shared<KeywordEvaluator>()` cho mọi task, phớt lờ trường `task.eval_type`.
- **Root cause:** `FunctionalEvaluator` và `VLMEvaluator` mới dừng ở mức placeholder kiểm tra tính không rỗng từ TASK-08; `HarnessRunner` nhận 1 `IEvaluator` cố định cho toàn bộ `runBatch()` thay vì chọn Strategy linh hoạt cho từng `BenchmarkTask`.
- **File cần chỉnh sửa:**
  - `src/harness/evaluator.h` (và nếu cần thêm `src/harness/evaluator.cpp` gọn nhẹ để tránh phình header, nhưng giữ nguyên tên class & interface `IEvaluator`)
  - `src/harness/harness_runner.h` (thêm overload hoặc `EvaluatorResolver = std::function<std::shared_ptr<IEvaluator>(const BenchmarkTask&)>`, **giữ nguyên constructor cũ** để tương thích 100% với `harness_contract_test.cpp` và `r11_sqlite_ics_trajectory_test.cpp`)
  - `tests/harness_contract_test.cpp`
- **Giải pháp kỹ thuật:**
  - **Không sửa chữ ký hàm ảo `IEvaluator::evaluate(const Trajectory&, const BenchmarkTask&) const`.**
  - Mở rộng `BenchmarkTask` thêm các trường kiểm chứng tường minh (tùy chọn, có giá trị mặc định để giữ tương thích 100% với JSON cũ):
    - `std::vector<std::string> required_tools;` (các tool bắt buộc phải được gọi thành công trong trajectory).
    - `std::vector<std::string> expected_files;` (file artifact phải tồn tại và khác rỗng trong workingDir của task, vd: `study.ics`, `note.txt`).
    - `std::string working_dir;` (thư mục sandbox của task vừa chạy để kiểm tra file/chạy `eval_script`).
    - Giữ `expected_keywords` và `eval_script`.
  - **Logic thực chất cho `FunctionalEvaluator::evaluate()`:**
    1. Bắt buộc `trajectory.isSuccess()` và `stepCount() <= task.max_steps`.
    2. Kiểm tra tất cả `required_tools` phải xuất hiện trong `trajectory.getSteps()` với `action_type == "tool_call" && tool_success == true` (nếu thiếu bất kỳ tool bắt buộc nào → `FAIL`).
    3. Kiểm tra tất cả `expected_files` tồn tại và khác rỗng trong `working_dir` (nếu thiếu → `FAIL`).
    4. Nếu `expected_keywords` không rỗng, kiểm tra `finalAnswer` chứa đủ từ khóa mong đợi (tránh trường hợp gọi tool đúng nhưng báo kết quả sai).
    5. Nếu `eval_script` không rỗng: ghi tạm `trajectory` vào file trong `working_dir` và chạy lệnh kiểm chứng (chỉ thực thi script nằm trong thư mục `benchmark/` tin cậy của hệ thống, kèm timeout 10s, **không** lấy từ input LLM); chỉ PASS khi exit code `== 0`, ngược lại FAIL và ghi thông báo lỗi từ script vào `failure_reason`.
    6. Nếu một task `functional` không khai báo bất kỳ điều kiện nào (`required_tools`, `expected_files`, `expected_keywords`, `eval_script` đều rỗng) → trả `FAIL` với lý do `"Missing functional verification criteria"` (tuyệt đối không auto-pass!).
  - **Logic rõ ràng cho `VLMEvaluator`:** Kiểm tra `trajectory.isSuccess()`, kiểm tra sự có mặt của các từ khóa/thực thể kỳ vọng (`expected_keywords`) hoặc `eval_script` kiểm chứng cấu trúc trích xuất hình ảnh (không auto-pass chuỗi rỗng/mơ hồ); ghi rõ trong Báo cáo PDF điểm giới hạn so với yêu cầu tối thiểu 2 Evaluator của đề.
  - **Strategy Factory (`createEvaluatorForType(std::string_view evalType)`):** Trả về `std::shared_ptr<IEvaluator>` tương ứng (`"keyword"` → `KeywordEvaluator`, `"functional"` → `FunctionalEvaluator`, `"vlm"` → `VLMEvaluator`) để `HarnessRunner` và `run_eval` dùng Strategy Pattern đúng nghĩa cho từng bài toán trong cùng một batch!
- **Dependency:** `REM-102`.
- **Acceptance criteria:**
  1. `FunctionalEvaluator` chấm **FAIL** khi: (a) Agent trả lời sai dù `isSuccess()==true` và `finalAnswer` khác rỗng, (b) thiếu tool trong `required_tools`, (c) thiếu file trong `expected_files`, (d) `eval_script` trả exit code != 0, hoặc (e) thiếu tiêu chí kiểm chứng.
  2. `FunctionalEvaluator` chấm **PASS** khi mọi tiêu chí (tool + file + keyword/script) đều thỏa mãn.
  3. `HarnessRunner` trong cùng 1 lượt `runBatch()` chấm đúng song song các task `keyword` và `functional` bằng đúng Strategy tương ứng.
- **Test case cần bổ sung:** `TST-EVAL-NEG` trong `tests/harness_contract_test.cpp` (ít nhất 6 ca: negative answer sai, negative thiếu tool, negative thiếu file artifact, negative `eval_script` exit 1, positive đầy đủ, batch hỗn hợp `keyword` + `functional`).
- **Ước lượng thời gian:** 3 – 4 giờ.
- **Người phụ trách đề xuất:** **Đỗ Hồng Ân**.
- **Điểm rubric có thể cải thiện:** **+1.0 điểm** mục A3 (Strategy Pattern trọn `10/10`) + **+2.5 điểm** mục D2 (`FunctionalEvaluator` thực chất, `2.5 → 5.0/5`).
- **Rủi ro regression:** Thấp nếu giữ nguyên constructor cũ của `HarnessRunner` và để các field mới của `BenchmarkTask` có giá trị mặc định. Không phá `harness_contract_test.cpp` và `r11_sqlite_ics_trajectory_test.cpp`.

---

#### REM-302: Làm sạch lớp/file mồ côi và đồng bộ Factory `create_llm_client()`
- **Task ID:** `REM-302`
- **Mức độ ưu tiên:** `P2 — MEDIUM`
- **Yêu cầu chính thức liên quan:** Chất lượng thiết kế OOP & vệ sinh cây mã nguồn (Phase 1.1, Phase 4.1, Phase 9).
- **Hiện trạng:**
  1. Tồn tại các file 0 byte không dùng: `src/agent/TaskStatus.cpp`, `config/deadline_extraction.json`, `config/schedule_tasks.json`, `config/task_lookup.json`, `skill/adaptive_recovery.md`, `skill/deadline_extraction.md`.
  2. Thư mục `skill/` song song với `skills/` gây nhầm lẫn cho giảng viên.
  3. `src/client/ollama_client.cpp:558` (`create_llm_client`) chỉ so sánh `backend == "ollama"`, chưa khớp giá trị `"local_ollama"` / `"kaggle_remote"` của `LLMConfig::backend`.
  4. `src/models/Course.cpp` và `src/tools/task_domain.cpp` không nằm trong `CMakeLists.txt` (dead code tiềm ẩn).
- **Root cause:** Tích lũy từ các đợt bàn giao giữa các thành viên (G1 → G5) chưa được chốt dọn dẹp.
- **File cần chỉnh sửa:**
  - `src/client/ollama_client.cpp:558–565` (chấp nhận `"ollama"`, `"local_ollama"`, `"kaggle_remote"`).
  - Sau khi Trần Hồng Anh xác nhận không còn consumer nào: xóa `skill/` legacy, `src/agent/TaskStatus.cpp`, và dọn hoặc điền config JSON mẫu hợp lệ cho `config/*.json` (nếu không dùng thì xóa thay vì giữ file 0 byte).
  - **Không** di chuyển header `src/agent/agent_loop.h` hay tách mạnh `trajectory.h` nếu không cần thiết để tránh tạo rủi ro regression không đáng có.
- **Giải pháp kỹ thuật:** Chỉnh tối thiểu, an toàn: đồng bộ 3 dòng trong `create_llm_client()`, kiểm tra grep toàn repo trước khi xóa bất kỳ file 0 byte / thư mục legacy nào.
- **Dependency:** `REM-101`, `REM-102` (đảm bảo 5 file test của Anh không include `skill/` hay `TaskDomain` trước khi xóa).
- **Acceptance criteria:**
  1. Không còn file `.cpp`, `.md`, `.json` 0 byte vô nghĩa (trừ `.gitkeep` nếu cần).
  2. Chỉ còn duy nhất thư mục `skills/` chứa 4 file skill hoạt động.
  3. `create_llm_client("local_ollama", cfg)` và `create_llm_client("kaggle_remote", cfg)` trả về `OllamaClient` hợp lệ (vẫn giữ `"ollama"`).
- **Test case cần bổ sung:** Thêm 2 dòng assertion cho `create_llm_client` trong `tests/ollama_client_smoke_test.cpp`.
- **Ước lượng thời gian:** 1 giờ.
- **Người phụ trách đề xuất:** **Trần Hồng Anh** (dọn `skill/`, `TaskStatus.cpp`, `config/`) & **Võ Hoàng Nam** (`create_llm_client`).
- **Điểm rubric có thể cải thiện:** Giữ vững **5.0/5.0 mục A2** & loại bỏ điểm trừ cảm quan khi giảng viên duyệt cấu trúc cây thư mục lúc chấm bài.
- **Rủi ro regression:** Rất thấp nếu grep kiểm tra trước khi xóa và chạy full CTest ngay sau đó.

---

### Phase 4: Modern C++ requirements

#### REM-401: Khóa kiểm chứng Modern C++17/20/23/26 trong CMake và chạy kiểm tra động ASan/UBSan trên Linux
- **Task ID:** `REM-401`
- **Mức độ ưu tiên:** `P1 — HIGH`
- **Yêu cầu chính thức liên quan:** Modern C++ Compliance (Mục B1 — 12 điểm, B2 — 4 điểm; Phase 5).
- **Hiện trạng:**
  - Về mặt kỹ thuật, mã nguồn **đã vượt đủ chuẩn** (`>=6` C++17 chuẩn, `6` C++20, `2` C++23 `std::expected`/`std::print`, `1` C++26 `std::views::concat` biên dịch thật với `-std=c++26` trên GCC 16.1.0).
  - Tuy nhiên: (a) `CMakeLists.txt` mới có `check_cxx_source_compiles` cho C++23 `std::expected` chứ chưa kiểm sớm C++26 `std::views::concat` (nếu máy chấm dùng GCC 13/14 sẽ vấp lỗi biên dịch khó hiểu ở dòng 607 `scheduler.cpp`); (b) `scheduler.cpp:596–614` còn lỗi format/trailing whitespace nhỏ; (c) chưa chạy kiểm chứng động ASan/UBSan do giới hạn MinGW Windows không có `libasan`/`libubsan`.
- **Root cause:** Mới kiểm chứng trên MSYS2 Windows; chưa có check cấu hình sớm cho C++26 và chưa có lượt chạy sanitizer trên Linux/WSL/Kaggle.
- **File cần chỉnh sửa:**
  - `CMakeLists.txt:20–28` (thêm thông báo cấu hình rõ ràng yêu cầu GCC >= 15 hoặc Clang >= 20 hỗ trợ C++26 `std::views::concat`).
  - `src/scheduler/scheduler.cpp:596–614` (chỉ dọn format/trailing spaces, giữ nguyên 100% logic C++26 `std::views::concat`).
  - Cập nhật bảng tổng hợp tính năng C++ trong `docs/R09.md` (dẫn số dòng mới nhất sau khi hoàn tất các task Phase 1–5).
- **Giải pháp kỹ thuật:**
  - Không thay đổi hay làm yếu bất kỳ kỹ thuật C++17/20/23/26 nào đang hoạt động.
  - Thêm bước kiểm tra `check_cxx_source_compiles` (hoặc message hướng dẫn rõ ràng) cho `<ranges>` + `std::views::concat` với `-std=c++26` để người chấm biết ngay yêu cầu phiên bản compiler.
  - Chạy một lượt kiểm tra động không sửa code trên môi trường Linux (WSL2 hoặc Kaggle Linux container có GCC 15/16 hoặc Clang) với `-fsanitize=address,undefined` trên bộ test `agent_core` + `scheduler_core` + `harness_contract` + `r11_e2e` để xác nhận **0 memory leak, 0 UB**, lưu kết quả làm bằng chứng cho Báo cáo PDF.
- **Dependency:** `REM-102` (đảm bảo code C++26 đã commit), chạy lượt sanitizer cuối cùng sau `REM-201`, `REM-301`, `REM-502`.
- **Acceptance criteria:**
  1. Bảng ánh xạ Modern C++ (17/20/23/26) khớp chính xác số dòng thực tế trên commit nộp bài.
  2. `scheduler_core` biên dịch sạch với `-std=c++26 -Wall -Wextra -Wpedantic` (0 warning code tự viết).
  3. Có log kiểm chứng ASan/UBSan trên Linux (hoặc ghi rõ môi trường kiểm chứng trong báo cáo nếu không có WSL/Linux GCC 15+).
- **Test case cần bổ sung:** Không cần viết test mới; chạy lại toàn bộ unit test hiện có (`scheduler_test`, `constraint_validator_test`, `recovery_test`, `r06_deterministic`, `harness_contract`, `r11_e2e`) dưới sanitizer trên Linux.
- **Ước lượng thời gian:** 1.5 – 2 giờ.
- **Người phụ trách đề xuất:** **Trương Hoàng Huy** *(chủ biên C++26 `views::concat`)* & **Võ Hoàng Nam** *(hỗ trợ CMake/Kaggle Linux check)*.
- **Điểm rubric có thể cải thiện:** Đảm bảo giữ trọn **20 / 20 điểm mục B (Kỹ thuật C++: 12 + 4 + 4)** và tăng độ tự tin khi bảo vệ câu hỏi số 3 (lifetime `std::views::concat`).
- **Rủi ro regression:** Rất thấp (không đổi logic nghiệp vụ).

---

### Phase 5: Agent integration và domain correctness

#### REM-501: Hỗ trợ trường `"thought"` tùy chọn từ JSON decision của LLM vào `StepEvent` và `Trajectory`
- **Task ID:** `REM-501`
- **Mức độ ưu tiên:** `P1 — HIGH`
- **Yêu cầu chính thức liên quan:** Trajectory phản ánh đầy đủ `thought` / tóm tắt quyết định công khai của Agent (Mục C4 — 5 điểm; Phase 3.6).
- **Hiện trạng:** `src/agent/agent_loop.cpp:88` gán cứng `event.thought = tool_call ? "Goi cong cu" : "Dua ra dap an";`. Do đó mọi file `trajectory_*.json` sinh ra đều lặp lại đúng 2 chuỗi cố định này, mất giá trị quan sát suy luận ReAct.
- **Root cause:** `AgentDecision` (`ToolCallAction`, `FinalAnswerAction`) và `parseDecision()` hiện chưa tách trường `"thought"` (tùy chọn) từ JSON phản hồi của LLM.
- **File cần chỉnh sửa:**
  - `include/agent/agent_loop.h:22–32` (thêm `std::string thought;` có giá trị mặc định rỗng vào `ToolCallAction` và `FinalAnswerAction` — không phá vỡ aggregate initialization cũ 2 trường/1 trường!).
  - `src/agent/agent_loop.cpp:86–90, 140–147, 268–310`
  - `tests/task025/agent_loop_test.cpp` và `tests/r06/r06_test.cpp` (mở rộng test, không sửa kỳ vọng test cũ).
- **Giải pháp kỹ thuật:**
  - Trong `AgentLoop::parseDecision()`:
    - Nếu JSON object của LLM có trường `"thought"` kiểu chuỗi (không rỗng), lưu vào `action.thought`.
    - Cho phép object `final_answer` có dạng `{"final_answer":"..."}` (1 key — giữ nguyên tương thích 100%) HOẶC `{"thought":"...", "final_answer":"..."}` (2 key, từ chối mọi key lạ khác để giữ chặt giao thức).
    - Tương tự, với `tool_call`, nếu object có thêm `"thought"` thì trích xuất vào `ToolCallAction.thought` mà **không** đưa `thought` vào `arguments` và **không** làm thay đổi chữ ký `LoopDetector` (`tool_name + ":" + arguments`)!
  - Tại `agent_loop.cpp:88`: dùng `thought` từ decision nếu khác rỗng, ngược lại fallback về `"Goi cong cu"` / `"Dua ra dap an"` (không tự bịa suy luận nếu model không cung cấp, đúng yêu cầu kiểm toán Phase 3.6!).
  - Cập nhật nhẹ System Prompt trong `onStart()` cho phép trường `"thought"` ngắn gọn tùy chọn: `{"thought":"brief reason","tool_name":"NAME","arguments":{...}}`.
- **Dependency:** `REM-102`.
- **Acceptance criteria:**
  1. Khi model trả JSON có `"thought"`, `StepEvent.thought` và `Trajectory` JSON ghi chính xác chuỗi đó.
  2. Khi model trả JSON không có `"thought"` (toàn bộ scripted/mock test hiện tại), `StepEvent.thought` fallback an toàn, **0 test cũ bị vỡ** (`task025_unit`, `task025_http`, `r05_cli`, `r06_deterministic`, `harness_contract` PASS 100%).
  3. `LoopDetector` vẫn phát hiện chính xác hành động lặp ngay cả khi LLM đổi câu `"thought"` nhưng gọi lại cùng `tool_name` + `arguments`.
- **Test case cần bổ sung:** 3 ca trong `tests/task025/agent_loop_test.cpp`: (a) tool call có `"thought"`, (b) `final_answer` có `"thought"`, (c) lặp cùng tool+args nhưng khác `"thought"` vẫn kích hoạt `LoopDetector` warning/critical.
- **Ước lượng thời gian:** 1.5 – 2 giờ.
- **Người phụ trách đề xuất:** **Võ Hoàng Nam**.
- **Điểm rubric có thể cải thiện:** **+0.5 điểm** mục C4 (`4.5 → 5.0/5`).
- **Rủi ro regression:** Trung bình thấp — cần đảm bảo `parseDecision` không nhận nhầm JSON rác có key thừa ngoài `{thought, final_answer}` hoặc `{thought, tool_name, arguments}`, và không làm hỏng `tool_parser_test`.

---

#### REM-502: Chia sẻ bộ đăng ký Tool thật vào `benchmark/run_eval.cpp` và mở khóa `--mode ollama`
- **Task ID:** `REM-502`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** Benchmark chạy thực tế qua `AgentLoop` + `HarnessRunner` + Tool thật + `OllamaClient` (Mục D1, D3; Phase 3.6 & Phase 7).
- **Hiện trạng:** `benchmark/run_eval.cpp:252–257` chặn cứng `--mode ollama` (`exit 1`) vì target `run_eval` trong `CMakeLists.txt:241–248` mới chỉ liên kết `agent_core`, chưa liên kết `scheduler_core`, `CURL::libcurl`, `SQLite3`, `ollama_client.cpp` và các tool thật.
- **Root cause:** Khi dựng khung `CORE-04A` (TASK-28), các tool miền (R10/R11) chưa tích hợp xong vào CLI nên `run_eval` tạm chạy `OfflineAgent` với `FakeLookupTool`.
- **File cần chỉnh sửa:**
  - `CMakeLists.txt:78–133, 241–252` (tạo 1 static library nhẹ `eduschedule_tools` gom các file tool + `Task.cpp`/`TaskRepository.cpp`/`sqlite_task_repository.cpp`/`ollama_client.cpp` để cả `ai_agent` và `run_eval` cùng link, tránh biên dịch lặp lại 2 lần và **không thay đổi bất kỳ header/API nào**).
  - `benchmark/run_eval.cpp`
- **Giải pháp kỹ thuật:**
  - Giữ nguyên hoàn toàn `--mode offline` (cho test nhanh không cần mạng/Ollama).
  - Mở khóa `--mode ollama` trong `benchmark/run_eval.cpp`:
    - Hỗ trợ đầy đủ cấu hình env Kaggle/Ollama thông qua `apply_env_config()` + `apply_env_model()` (tái sử dụng 100% từ `ollama_client.cpp`, thêm cờ `--timeout-ms`, `--skills-dir`, `--temperature`, `--max-tokens`).
    - Dùng `CurlGlobalGuard` và `create_llm_client("ollama", config)` (hoặc `std::make_shared<OllamaClient>(config)`).
    - Với mỗi `BenchmarkTask`, `AgentFactory` khởi tạo **1 không gian cách ly riêng** (`SandboxEnvironment` tại `outputDir / "workspaces" / task.id`):
      - Nếu task có khai báo `setup_files` / `seed_db_sql` / `schedule_file` / `now_utc_seconds` / `planning_end_utc_seconds` trong `tasks.json`, tự động chép/khởi tạo dữ liệu sạch vào sandbox của task đó (đảm bảo isolation đúng theo `benchmark/fixtures/expected.json:3`!).
      - Tạo `ToolRegistry` mới, đăng ký đầy đủ 11–13 tools thật (`calculator`, `read_file`, `write_file`, `exec`, `web_search`, `task_lookup`, `task_manager`, `task_decomposer`, `memory_save`, `memory_search`, `schedule_solver`, `conflict_checker`, `ics_exporter` + `ValidatedIcsExporter`), chỉ `allowTool` danh sách `allowed_tools` của task (nếu task không chỉ định thì bật tập tool an toàn cơ bản).
      - Gắn `SkillLoader` trỏ vào `skills/`, bật `setStrictJsonProtocol(true)` và `setMaxFormatRepairs(1)`.
    - Dùng `HarnessRunner` kèm Strategy resolver từ `REM-301` để chấm điểm đúng `eval_type` của từng task và xuất `trajectory_<id>.json` + `eval_summary.json`.
- **Dependency:** `REM-102`, `REM-201`, `REM-202`, `REM-301`.
- **Acceptance criteria:**
  1. `run_eval --mode offline --tasks benchmark/tasks.json` vẫn chạy PASS 100%.
  2. `run_eval --mode ollama --url http://127.0.0.1:<mock_port> --model mock-test --tasks benchmark/tasks.json --output <dir>` chạy trọn bộ qua `OllamaClient` thật + `AgentLoop` thật + `ToolRegistry` thật, xuất đủ `trajectory_<id>.json` và `eval_summary.json` hợp lệ.
  3. Lỗi kết nối Ollama (cổng chết) được ghi nhận sạch thành `status = "llm_error"` trong `eval_summary.json` (không crash).
- **Test case cần bổ sung:** Mở rộng `tests/run_eval_cli_test.py` chạy HTTP mock server kiểm chứng `run_eval --mode ollama` gọi tool thật (`calculator`, `write_file` + `read_file`) và xác minh cả ca PASS lẫn ca FAIL.
- **Ước lượng thời gian:** 4 – 5 giờ.
- **Người phụ trách đề xuất:** **Đỗ Hồng Ân** *(phối hợp Võ Hoàng Nam về wiring `OllamaClient` & `agent_cli` options)*.
- **Điểm rubric có thể cải thiện:** Tạo điều kiện trực tiếp để đạt trọn **+11.0 điểm mục D** (cùng `REM-601` và `REM-602`; ghi điểm chi tiết tại Phase 6 để không đếm trùng).
- **Rủi ro regression:** Trung bình (sửa `CMakeLists.txt` chia sẻ library và thay đổi hành vi `--mode ollama` của `run_eval`). Khắc phục: biên dịch `ai_agent` + toàn bộ CTest ngay sau khi tách library `eduschedule_tools`, và cập nhật đồng bộ `tests/run_eval_cli_test.py`.

---

#### REM-503: Bổ sung tùy chọn ràng buộc giới hạn giờ học/ngày (`maxDailyStudyMinutes`) và rà soát độ rõ ràng lý do lập lịch
- **Task ID:** `REM-503`
- **Mức độ ưu tiên:** `P2 — MEDIUM`
- **Yêu cầu chính thức liên quan:** Kịch bản biên #8 của Scheduling Algorithm (vượt giới hạn giờ học/ngày — Phase 6.3); khớp hướng dẫn `skills/study_habits_optimization.md`.
- **Hiện trạng:** `ConstraintValidator` kiểm tra rất chặt khung giờ thức/ngủ (`08:00–22:00`), va chạm, deadline, dependency, phiên khóa, và `ConflictCheckerTool` tính `Burnout score` (0..100 cho 2h..6h/ngày), nhưng `SchedulerConfig` / `ConstraintValidator` chưa có tùy chọn giới hạn tổng số phút tự học tối đa trong một ngày (`maxDailyStudyMinutes`).
- **Root cause:** Phiên bản CORE-03 ưu tiên chốt các hard constraint lõi trước và để quá tải ngày ở mức soft metric (`Burnout score`).
- **File cần chỉnh sửa:**
  - `src/scheduler/constraint_validator.h` (thêm `std::optional<std::chrono::minutes> maxDailyStudyMinutes;` vào `DailyStudyWindow` với mặc định `std::nullopt` và thêm `DailyWorkloadExceeded` vào `ConstraintViolationCode`).
  - `src/scheduler/constraint_validator.cpp`
  - `src/scheduler/scheduler.cpp` (khi `maxDailyStudyMinutes.has_value()`, trừ phần phút `Planned` đã xếp trong ngày địa phương trước khi cấp slot mới).
  - `tests/scheduler_test.cpp` và `tests/constraint_validator_test.cpp`
- **Giải pháp kỹ thuật:**
  - Để mặc định `maxDailyStudyMinutes = std::nullopt` để **0% nguy cơ phá vỡ** toàn bộ 7/7 test CORE-03, R05, R11 và R13 đang chạy!
  - Khi người dùng/test cấu hình (ví dụ `std::chrono::hours{6}` hoặc `hours{8}`), `Scheduler::findAvailableSlots()` / vòng cấp phát kiểm tra tổng phút `Planned` của `localDay` và chuyển phần dư sang ngày tiếp theo; `ConstraintValidator::validateStudySession()` báo `ConstraintViolationCode::DailyWorkloadExceeded` nếu một lịch đề xuất vượt trần.
- **Dependency:** `REM-102`.
- **Acceptance criteria:**
  1. Toàn bộ 7/7 test CORE-03 hiện có PASS không cần sửa một dòng nào.
  2. Test mới cấu hình `maxDailyStudyMinutes = 180min` với task 300 phút trải trên 2 ngày: ngày 1 xếp đúng 180 phút, ngày 2 xếp 120 phút; lịch tự tạo nhét 240 phút vào 1 ngày bị `ConstraintValidator` bắt lỗi `DailyWorkloadExceeded`.
- **Test case cần bổ sung:** 2 ca test trong `tests/scheduler_test.cpp` và `tests/constraint_validator_test.cpp` phủ trọn kịch bản biên #8 của Phase 6.3.
- **Ước lượng thời gian:** 2 giờ.
- **Người phụ trách đề xuất:** **Trương Hoàng Huy**.
- **Điểm rubric có thể cải thiện:** Khép kín 15/15 kịch bản biên của Scheduling Algorithm (Phase 6.3), tăng điểm thuyết phục trong Báo cáo PDF và phản biện.
- **Rủi ro regression:** Rất thấp nhờ `std::optional` mặc định `std::nullopt` (opt-in hoàn toàn).

---

### Phase 6: Testing và benchmark

#### REM-601: Xây dựng bộ 10 Benchmark Tasks chuẩn (4 Easy, 4 Medium, 2 Hard) vào `benchmark/tasks.json`
- **Task ID:** `REM-601`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** Benchmark tối thiểu 10 task (4 dễ, 4 trung bình, 2 khó) đa dạng, không hardcode đáp án (Mục D1 — 5 điểm; Phase 7).
- **Hiện trạng:** `benchmark/tasks.json` mới có 2 task mẫu dùng `FakeLookupTool`; 4 kịch bản Medium nằm rời trong `benchmark/fixtures/r15.json` và 2 kịch bản Hard nằm rời trong `benchmark/r13/`. Chưa có 4 task Easy dùng tool thật.
- **Root cause:** Mỗi thành viên tự tạo fixture kiểm thử cho phần mình (R12, R13, R15) nhưng chưa hợp nhất thành một chuẩn `benchmark/tasks.json` chạy trên cùng `run_eval`.
- **File cần chỉnh sửa:**
  - `benchmark/tasks.json` (chuẩn hóa đủ 10 task thật)
  - `benchmark/eval_scripts/` (tạo 1–2 script Python kiểm chứng oracle gọn nhẹ dùng chung cho các task `functional`, tái sử dụng logic `check_oracle()` đã có trong `benchmark/r13/verify_r13.py` và `benchmark/fixtures/expected.json`)
  - `benchmark/fixtures/` (bổ sung fixture seed DB/file nhỏ gọn cho 4 task Easy & 2 task Hard dạng `--agent` nếu cần)
  - `tests/run_eval_cli_test.py` (cập nhật tương thích schema mới và test cả `--mode offline` + `--mode ollama` mock)
- **Giải pháp kỹ thuật:**
  - Thiết kế đúng **10 task độc lập, đa dạng tool, bám sát miền EduSchedule** trong `benchmark/tasks.json`:
    - **4 Easy (1 tool cơ bản/miền):**
      1. `BM-01` (`calculator`, `functional`): Tính biểu thức thời lượng học phức hợp `(3 * 45 + 30) / 1.5` (kèm kiểm chứng số `110` và bắt buộc đã gọi `calculator`).
      2. `BM-02` (`write_file` + `read_file`, `functional`): Tạo file ghi chú kế hoạch học tập `study_note.txt` trong sandbox và đọc lại xác nhận nội dung (kiểm file tồn tại + đúng nội dung).
      3. `BM-03` (`task_lookup`, `keyword`/`functional`): Tra cứu danh sách bài tập môn `CSC10003` trong SQLite seed DB và nêu tên + thời lượng còn lại.
      4. `BM-04` (`memory_save` + `memory_search`, `functional`): Lưu ghi chú thói quen học tập vào SQLite rồi truy vấn lại kiểm chứng persistence.
    - **4 Medium (2–3 tool liên tiếp, có điều kiện — tái sử dụng tối đa `benchmark/fixtures/r15.json`):**
      5. `BM-05` (`read_file` → `schedule_solver` → `conflict_checker`, `functional`): Đọc dữ liệu yêu cầu, lập lịch có phụ thuộc `A -> B` và kiểm tra xung đột.
      6. `BM-06` (`schedule_solver` → `ics_exporter`, `functional`): Lập lịch khả thi rồi xuất `study.ics` từ `source=proposal` (oracle kiểm chuẩn RFC 5545 + khớp giờ phiên `Planned`).
      7. `BM-07` (`memory_search` → `calculator` ×2, `functional`): Tra lịch sử `CS202-UML` gần nhất trong `bm07_memory.sql`, tính `compensation_factor(120, 150) = 1.25` và `adjusted_minutes(90, 1.25) = 113`.
      8. `BM-08` (`task_decomposer` → `task_lookup` → `read_file`, `functional` — *hoặc giữ kịch bản multi-tool `web_search` → `ics_exporter` để chạy hoàn toàn tự chủ trong `run_eval` mà không cần tương tác người dùng giữa chừng, đồng thời vẫn giữ fixture vision `bm08_timetable.png` cho demo R05*): Phân rã đồ án môn OOP kèm `bootstrap_workspace: true`, xác nhận subtask đã vào repository và kiểm tra file `README.md` sinh ra trong workspace. *(Ghi chú: tách rõ vì `BM-08` kiểu multi-turn human confirmation cần `--schedule --resume`, còn trong batch tự động `run_eval` 1-lượt cần task Medium chạy tự chủ khép kín không treo chờ bàn phím!)*
    - **2 Hard (Multi-step, Agent tự quyết định thứ tự tool call và xử lý điều kiện phức tạp):**
      9. `BM-09` (`task_lookup` → `schedule_solver(recovery_preview)` → `conflict_checker` → `ics_exporter`, `functional`): Sinh viên bỏ lỡ phiên học `S_CODE_MISSED` của task có dependency `T_UML` đã khóa (dữ liệu chuẩn từ `bm_h01_recovery.json`); Agent tự đọc skill `adaptive_recovery.md`, tự quyết định tra task, chạy phục hồi, kiểm tra không xung đột và xuất lịch `.ics` mới.
      10. `BM-10` (`task_lookup` → `schedule_solver` → `conflict_checker` / không xuất ICS, `functional`): Kịch bản quá tải/bất khả thi (từ `bm_h02_infeasible.json` hoặc chu trình `cycle_request.json`); Agent tự phát hiện `Infeasible`, **không bịa phiên học mới**, **không gọi `ics_exporter`** (hoặc xử lý đúng lỗi từ chối), giải thích chính xác lý do và số phút còn thiếu cho từng task.
  - Kèm `fake_script` hợp lệ cho cả 10 task để chế độ `--mode offline` vẫn kiểm chứng được toàn bộ 10 oracle mà không cần GPU/Ollama!
- **Dependency:** `REM-301`, `REM-502`.
- **Acceptance criteria:**
  1. `benchmark/tasks.json` chứa đúng >= 10 task (4 `easy`, 4 `medium`, 2 `hard`), mỗi task có schema hợp lệ, không trùng ID.
  2. `run_eval --mode offline --tasks benchmark/tasks.json` chạy 10/10 task qua đúng `HarnessRunner` và các Evaluator tương ứng (`KeywordEvaluator` & `FunctionalEvaluator`), xuất đủ 10 `trajectory_BM-*.json` và `eval_summary.json`.
  3. Negative test: cố tình làm sai output của 1 task `functional` (vd: thiếu file `.ics` hoặc sai số `113`) → `run_eval` trả `exit 2` và ghi đúng `passed: false` + `failure_reason`.
- **Test case cần bổ sung:** Cập nhật `tests/run_eval_cli_test.py` kiểm chứng schema 10 task, exit codes `0/1/2/3`, chế độ `--mode offline` và `--mode ollama` (qua HTTP mock server).
- **Ước lượng thời gian:** 4 – 5 giờ.
- **Người phụ trách đề xuất:** **Đỗ Hồng Ân** *(chủ trì `tasks.json` + oracle scripts)*, phối hợp **Trương Hoàng Huy** *(dữ liệu `BM-05/06/09/10`)* và **Trần Hồng Anh** *(dữ liệu `BM-02/08`)*.
- **Điểm rubric có thể cải thiện:** **+3.5 điểm** mục D1 (`1.5 → 5.0/5`).
- **Rủi ro regression:** Trung bình — `tests/run_eval_cli_test.py` sẽ hỏng nếu không cập nhật song song với `benchmark/tasks.json` (đã nhận diện trước ở Mục 1.2).

---

#### REM-602: Thực nghiệm Live Benchmark 10 task trên Ollama thật và tổng hợp báo cáo phân tích
- **Task ID:** `REM-602`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** Chạy benchmark thực tế trên LLM thật, tính Success Rate, Average Latency, Token usage và phân tích nguyên nhân các task thất bại (Mục D3 — 5 điểm; Phase 7).
- **Hiện trạng:** Chưa có kết quả chạy live trên phiên bản mã nguồn hiện tại cho 10 task benchmark (`Live Benchmark Success Rate = UNVERIFIED`).
- **Root cause:** `run_eval --mode ollama` bị khóa và bộ 10 task chưa hợp nhất.
- **File cần chỉnh sửa:**
  - Lưu kết quả chạy thật gọn nhẹ (không đẩy file rác lớn): `benchmark/results/eval_summary_<model>.json` (hoặc đính bảng số liệu & đường dẫn artifact trong Báo cáo PDF + `docs/`).
  - Chạy thêm kiểm chứng live Vision cho luồng R05 (`tests/r05/live_demo.py` hoặc `ai_agent --schedule` trên `benchmark/fixtures/bm08_timetable.png`) để có bằng chứng Multimodal thật!
- **Giải pháp kỹ thuật:**
  - Chạy `run_eval --mode ollama --model <MODEL_THỰC_TẾ> --url <OLLAMA_HOẶC_KAGGLE_URL> --tasks benchmark/tasks.json --output output/live_benchmark` (khuyến nghị chạy với model nhóm dùng chính thức, ví dụ `qwen2.5:7b`/`qwen3:8b` local hoặc `qwen3.8:27b` trên Kaggle, và nếu kịp chạy so sánh thêm 1 model nhỏ hơn để làm giàu phần phân tích).
  - **Tuyệt đối không sửa đáp án hay tạo số liệu giả.** Nếu có 1–3 task thất bại (ví dụ model gọi sai thứ tự hoặc sai JSON), giữ nguyên kết quả thật và phân loại nguyên nhân gốc (Prompt ambiguity, Tool schema mismatch, Model reasoning limit, Context length, Timeout) vào bảng phân tích — đề bài đánh giá rất cao việc phân tích thất bại trung thực!
- **Dependency:** `REM-501`, `REM-502`, `REM-601`.
- **Acceptance criteria:**
  1. Đủ 10/10 task đã thực thi thực tế qua `run_eval --mode ollama` với log `trajectory_BM-01.json .. trajectory_BM-10.json` và `eval_summary.json` có `total_tokens` thật từ API Ollama (không phải `null` hay số giả).
  2. Có ít nhất 1 lượt chạy live Multimodal ảnh TKB (`ai_agent --schedule --image ...`) xác nhận gửi ảnh Base64 tới model Vision thật thành công.
  3. Có bảng phân tích chi tiết: Success Rate theo độ khó (Easy / Medium / Hard), Average Latency, Total Tokens và phân tích nguyên nhân cho mọi task trượt.
- **Test case cần bổ sung:** Không cần thêm code test; lưu lệnh tái lập chính xác (model tag, nhiệt độ, max_steps, phiên bản Ollama) vào Báo cáo PDF.
- **Ước lượng thời gian:** 2 – 3 giờ (bao gồm thời gian chạy inference trên Ollama/Kaggle và phân tích trajectory).
- **Người phụ trách đề xuất:** **Đỗ Hồng Ân** & **Võ Hoàng Nam** *(Nam hỗ trợ vận hành endpoint Kaggle/Ollama nếu dùng GPU Kaggle)*.
- **Điểm rubric có thể cải thiện:** **+4.5 đến +5.0 điểm** mục D3 (`0.0 → 4.5–5.0/5`) + đóng góp bằng chứng trực tiếp cho mục E2 (Báo cáo) và xác nhận live REQ-02 (Multimodal).
- **Rủi ro regression:** Không (chỉ chạy thực nghiệm, không sửa logic sản phẩm trừ khi phát hiện bug thật ở mô tả schema tool).

---

#### REM-603: Tổng kiểm thử Clean Out-of-tree Full CTest (Debug & Release) và xác minh phủ Negative Tests
- **Task ID:** `REM-603`
- **Mức độ ưu tiên:** `P1 — HIGH`
- **Yêu cầu chính thức liên quan:** Độ tin cậy toàn bộ Test Suite trước Release Candidate G7 (Phase 2 & Phase 7).
- **Hiện trạng:** Các bộ test hiện tại đang chạy phân tán qua 4 cây CMake khác nhau (`root`, `tests/r06/regression`, `tests/core03`, `tests/deadline_extractor`). Cần kiểm tra tích hợp toàn diện một lần cuối sau khi mọi bản sửa Phase 1–6 đã hoàn thành.
- **Root cause:** Quá trình phát triển chia module dẫn tới thiếu bước nghiệm thu tổng thể trên môi trường sạch.
- **File cần chỉnh sửa:** Không bắt buộc sửa production code; rà soát đảm bảo toàn bộ test mới từ `REM-101`, `REM-201`, `REM-202`, `REM-203`, `REM-301`, `REM-501`, `REM-503`, `REM-601` đều đã được đăng ký trong root `CMakeLists.txt` (không tạo file test mồ côi mới — tuân thủ quy tắc *Tối giản mã kiểm thử* trong `AGENTS.md`).
- **Giải pháp kỹ thuật:**
  - Chạy quy trình nghiệm thu giả lập máy chấm mới:
    1. Copy sạch cây repo (không kèm `build/`, `output/`) sang thư mục tạm ngoài workspace.
    2. Chạy `cmake -S <clean_copy> -B <tmp_debug> -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON` → `cmake --build` → `ctest --output-on-failure --no-tests=error`.
    3. Chạy lại ở chế độ `Release` cho cả root lẫn `tests/deadline_extractor`.
    4. Xác nhận 0 lỗi, 0 warning từ mã tự viết với `-Wall -Wextra -Wpedantic`.
- **Dependency:** Toàn bộ Phase 1 – 5 và `REM-601`.
- **Acceptance criteria:**
  1. Root CTest đạt **100% PASS** ở cả `Debug` và `Release` trên thư mục out-of-tree.
  2. `tests/deadline_extractor` đạt **4/4 PASS** ở cả `Debug` và `Release`.
  3. Toàn bộ 6 nhóm test còn thiếu ở Mục 9.3 Audit Report (`TST-M01..M05`, `TST-EVAL-NEG`, `TST-PATH-SIBLING`, `TST-OUTOFTREE-CLI`, `TST-EXEC-PROC`, `TST-ICS-FOLD`) đều đã chạy PASS.
- **Test case cần bổ sung:** Kiểm tra chéo không còn test nào bị bỏ quên ngoài CTest.
- **Ước lượng thời gian:** 1.5 giờ.
- **Người phụ trách đề xuất:** **Trần Hồng Anh**, **Đỗ Hồng Ân**, **Trương Hoàng Huy** *(mỗi người xác nhận bộ test module mình phụ trách, Nam tổng duyệt)*.
- **Điểm rubric có thể cải thiện:** Khóa chặt toàn bộ điểm các mục B, C, D đã cải thiện; loại bỏ 100% nguy cơ gãy build/test khi chấm.
- **Rủi ro regression:** Thấp (đây là cổng phát hiện regression trước khi đóng băng code sang Phase 7).

---

### Phase 7: Documentation, UML và demo

#### REM-701: Thiết kế hoàn chỉnh 4 sơ đồ UML Mermaid chuẩn (bản tổng quan + bản chi tiết zoom được)
- **Task ID:** `REM-701`
- **Mức độ ưu tiên:** `P1 — HIGH`
- **Yêu cầu chính thức liên quan:** Đủ 4 sơ đồ UML đúng notation, khớp implementation, có bản tổng quan trong báo cáo và bản chi tiết bên ngoài (Mục A1 — 5 điểm; Phase 4.4).
- **Hiện trạng:** Chỉ có 1 Class Diagram cục bộ (9 lớp Scheduler/Model) và 1 flowchart khái niệm cũ từ tháng 10 trong `docs/HEADER_ARCHITECTURE.md`. Thiếu Class Diagram toàn hệ thống, Sequence Diagram của `AgentLoop::run()`, Sequence Diagram của `HarnessRunner::runBatch()` và Component Diagram cập nhật.
- **Root cause:** Chưa cập nhật tài liệu thiết kế kiến trúc sau các đợt tích hợp tháng 11–12.
- **File cần chỉnh sửa:**
  - Tạo thư mục gọn `docs/uml/` gồm 4 file `.mmd` (hoặc 1 file `docs/UML_DIAGRAMS.md` + 4 file `.svg`/`.png` xuất độ phân giải cao để zoom rõ trong báo cáo và khi bảo vệ):
    1. `01_class_diagram.mmd` (Class Diagram toàn hệ thống: `LLMClient`/`OllamaClient`, `AgentLoop`, `LoopDetector`, `ToolRegistry`, `ITool` + các nhóm Tool, `SkillLoader`, `Scheduler`, `ConstraintValidator`, `PriorityStrategy`, `ITaskRepository`/`SqliteTaskRepository`, `HarnessRunner`, `IEvaluator` + 3 subclass, `IEnvironment`, `Trajectory`/`Step` — thể hiện rõ kế thừa `<|--`, hiện thực `<|..`, composition `*--`, aggregation `o--`, dependency `..>`, multiplicity và chú thích 4 Design Patterns).
    2. `02_sequence_agent_run.mmd` (Sequence Diagram một lượt `AgentLoop::run()`: `CLI/User -> AgentLoop -> SkillLoader -> LLMClient -> tool_parser -> LoopDetector -> ToolRegistry -> ITool -> StepHook`).
    3. `03_sequence_harness_batch.mmd` (Sequence Diagram `HarnessRunner::runBatch()`: `run_eval -> HarnessRunner -> IEnvironment(setup/teardown) -> AgentFactory -> AgentLoop(setStepHook/run/HookReset) -> Trajectory -> IEvaluator(Strategy) -> saveToFile/saveSummary`).
    4. `04_component_diagram.mmd` (Component Diagram thực tế — phát triển trực tiếp từ sơ đồ đã dựng tại Mục 5.1 của `PROJECT_AUDIT_REPORT.md` và cập nhật thêm `eduschedule_tools`).
- **Giải pháp kỹ thuật:**
  - Kiểm chứng cú pháp render của cả 4 file Mermaid (không dùng HTML tag lỗi, bọc dấu ngoặc kép cho nhãn chứa ký tự đặc biệt).
  - Xuất kèm phiên bản rút gọn/tổng quan cho trang A4 trong Báo cáo PDF và giữ file gốc `.mmd`/`.svg` trong `docs/uml/` để giảng viên zoom xem chi tiết.
- **Dependency:** `REM-301`, `REM-501`, `REM-502` (để sơ đồ khớp 100% với tên class/quan hệ sau cùng).
- **Acceptance criteria:**
  1. Đủ 4/4 sơ đồ UML đúng chuẩn ký hiệu, render sạch 0 lỗi cú pháp.
  2. Mọi tên lớp, tên hàm chính và mũi tên quan hệ khớp 100% với `include/` và `src/` (đặc biệt thể hiện rõ `AgentLoop` **không** trỏ vào `HarnessRunner`).
  3. Có cả bản tổng quan dễ đọc trong PDF và bản chi tiết zoom được trong `docs/uml/`.
- **Test case cần bổ sung:** Kiểm tra đối chiếu chéo từng mũi tên quan hệ với `#include` thực tế và render thử bằng Mermaid Preview / CLI.
- **Ước lượng thời gian:** 3 – 4 giờ.
- **Người phụ trách đề xuất:** **Trần Hồng Anh** *(Class Diagram & Component Diagram)* & **Trương Hoàng Huy** *(2 Sequence Diagrams)* — toàn nhóm đối chiếu chéo.
- **Điểm rubric có thể cải thiện:** **+3.0 điểm** mục A1 (`2.0 → 5.0/5`).
- **Rủi ro regression:** Không (chỉ là tài liệu UML).

---

#### REM-702: Viết lại `README.md` chuẩn xác 100% (Build, Run, Ollama, Model, Tools, Benchmark)
- **Task ID:** `REM-702`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** README đầy đủ hướng dẫn cài dependency, build, run, cấu hình Ollama, chọn model, chạy benchmark (Mục E1 — 4 điểm; Phase 9).
- **Hiện trạng:** `README.md:1–151` sai lệch nghiêm trọng: ghi `CMake >= 3.20` (code yêu cầu `3.30`), báo `SkillLoader.cpp` và `skills/*.md` rỗng 0 byte, báo `benchmark/` chỉ có `.gitkeep`, lệnh build mặc định bị lỗi, thiếu hướng dẫn cài Ollama & chọn model text/vision, thiếu bảng nguồn tham khảo OpenClaw/Hermes cho 3+ tool bổ sung.
- **Root cause:** Nội dung chính của `README.md` chưa được viết lại kể từ đợt rà soát cấu trúc ngày 27/11/2026.
- **File cần chỉnh sửa:**
  - `README.md`
- **Giải pháp kỹ thuật:**
  - Cấu trúc lại `README.md` súc tích, chuyên nghiệp, gồm 9 phần rõ ràng:
    1. Giới thiệu EduSchedule-Agent & Kiến trúc tổng quan (link tới `docs/uml/`).
    2. Yêu cầu môi trường & cài đặt Dependencies (Windows MSYS2 UCRT64 GCC >= 15 / Linux GCC >= 15, CMake >= 3.30, Ninja, libcurl, SQLite3, Python 3).
    3. Cài đặt & Cấu hình Ollama (local `http://localhost:11434` + `ollama pull` khuyến nghị cho model text/tool và model vision, kèm tùy chọn kết nối Kaggle remote qua `EDUSCHEDULE_*` không lưu token).
    4. Hướng dẫn Build & Kiểm thử (đúng 3 lệnh chuẩn `cmake -S . -B build -DBUILD_TESTING=ON`, `cmake --build build --parallel`, `ctest --test-dir build --output-on-failure`).
    5. Hướng dẫn Chạy ứng dụng (`--agent`, `--schedule` text/ảnh + `--resume`/`--answers`, `--text`/`--image`).
    6. Danh mục Tools (5 nhóm cơ bản + 4 nhóm tool bổ sung nêu rõ nguồn cảm hứng OpenClaw/Hermes) & 4 Skills trong `skills/`.
    7. Hướng dẫn chạy Benchmark (`run_eval --mode offline` và `--mode ollama` trên 10 task, đọc `trajectory_*.json` & `eval_summary.json`).
    8. Bảng tóm tắt Kỹ thuật Modern C++ (17/20/23/26) & Cấu trúc thư mục dự án.
    9. Link Video Demo YouTube (Unlisted) & Thông tin nhóm thực hiện.
- **Dependency:** `REM-603`, `REM-701` (và điền link video từ `REM-704`).
- **Acceptance criteria:**
  1. Copy-paste nguyên văn các lệnh build, test, run và benchmark trong `README.md` chạy thành công ngay lần đầu.
  2. Không còn bất kỳ câu nào mâu thuẫn với mã nguồn thực tế (`SkillLoader`, `benchmark/`, phiên bản CMake, tên file notebook).
  3. Có đầy đủ hướng dẫn cài đặt Ollama, chọn model và xử lý lỗi thường gặp.
- **Test case cần bổ sung:** Một thành viên khác (không phải người viết README) làm theo đúng từng lệnh trong `README.md` trên thư mục mới để nghiệm thu.
- **Ước lượng thời gian:** 2 giờ.
- **Người phụ trách đề xuất:** **Võ Hoàng Nam** *(3 thành viên còn lại đối chiếu phần module của mình)*.
- **Điểm rubric có thể cải thiện:** **+2.5 điểm** mục E1 (`1.5 → 4.0/4`).
- **Rủi ro regression:** Không.

---

#### REM-703: Biên soạn Báo cáo tổng kết PDF hoàn chỉnh theo Rubric
- **Task ID:** `REM-703`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** Báo cáo PDF trình bày kiến trúc, OOP & Design Patterns, khó khăn triển khai, kết quả benchmark, phân tích nguyên nhân thất bại và tự đánh giá theo rubric (Mục E2 — 6 điểm; Phase 9).
- **Hiện trạng:** Chưa có Báo cáo PDF tổng hợp (chỉ có các file tài liệu bàn giao kỹ thuật rời rạc theo mã task trong `docs/`).
- **Root cause:** Nhóm tập trung hoàn thiện code tích hợp trước, chưa bước vào giai đoạn tổng hợp tài liệu cuối kỳ G8.
- **File cần chỉnh sửa:**
  - Tạo bản nguồn Markdown/LaTeX/Word (vd: `docs/REPORT.md`) và xuất bản nộp chính thức `docs/EduSchedule-Agent_Report.pdf` (hoặc đặt đúng tên/vị trí theo quy định Moodle).
- **Giải pháp kỹ thuật:**
  - Tận dụng và biên tập lại có hệ thống dữ liệu đã kiểm chứng từ `docs/HEADER_ARCHITECTURE.md`, `docs/R01-R05-R06.md`, `docs/R09.md`, `docs/R10_Tool_Registry.md`, `docs/PERSISTENCE_...md`, kết quả thực nghiệm từ `REM-602` và 4 sơ đồ UML từ `REM-701`:
    1. **Chương 1 — Tổng quan bài toán & Kiến trúc hệ thống:** Đặt vấn đề EduSchedule-Agent, Component Diagram tổng quan, luồng dữ liệu & 4 Abstraction Layers.
    2. **Chương 2 — Thiết kế Hướng đối tượng & 4 Design Patterns:** Class Diagram tổng quan, phân tích Encapsulation/Polymorphism/RAII/SOLID, trình bày chi tiết kèm trích đoạn code thật cho Strategy (`IEvaluator` + `PriorityStrategy`), Template Method (`AgentLoop::run`), Registry (`ToolRegistry`), Observer/Hook (`StepHook` + `HookReset`), cùng các pattern phụ (Proxy/Adapter/Repository) và bảng ánh xạ 3+ tool bổ sung tham khảo OpenClaw/Hermes.
    3. **Chương 3 — Ứng dụng Modern C++ (17/20/23/26) & Thuật toán Lập lịch:** Bảng kiểm kê kỹ thuật C++ kèm file:line, phân tích thuật toán TopoSort Kahn + DFS Cycle + Greedy Scheduling + Complexity + giới hạn heuristic, cơ chế chống hallucination của `DeadlineExtractor` và bảo mật sandbox.
    4. **Chương 4 — Kiểm thử & Kết quả Benchmark (10 Tasks):** Trình bày kiến trúc Harness/Evaluator (kèm 2 Sequence Diagrams), bảng 10 task (4-4-2), kết quả chạy thực tế trên Ollama (Success Rate, Latency, Token Usage), **phân tích chuyên sâu nguyên nhân các task thất bại** và hướng cải tiến.
    5. **Chương 5 — Khó khăn triển khai, Quản lý nhóm & Tự đánh giá theo Rubric:** Các khó khăn kỹ thuật thực tế (GCC 16 `-O3` `<regex>`, CRLF Windows cho RFC 5545, JSON strict vs model nhỏ, đồng bộ multi-module), bảng phân công & đóng góp Git 4 thành viên (ghi rõ xác nhận quy mô nhóm 4 người & giải trình minh bạch đợt gián đoạn giữa kỳ 19.9 ngày), bảng tự chấm điểm từng tiêu chí trên thang 100.
- **Dependency:** `REM-602`, `REM-603`, `REM-701`.
- **Acceptance criteria:**
  1. File PDF trình bày sạch, không vỡ trang/vỡ bảng, hình ảnh 4 sơ đồ UML sắc nét, đọc rõ chữ.
  2. Số liệu trong PDF (số lượng test, số dòng/file tính năng C++, kết quả benchmark, bảng Git) **khớp 100%** với commit cuối cùng trong repository.
  3. Có đầy đủ 6 nội dung bắt buộc của Mục E2 (Thiết kế, OOP/Patterns, Khó khăn, Kết quả benchmark, Phân tích thất bại, Tự đánh giá Rubric) + link YouTube Unlisted.
- **Test case cần bổ sung:** Đọc rà soát chéo toàn bộ nhóm (mỗi thành viên đọc kỹ phần viết về module mình để đồng bộ kiến thức bảo vệ).
- **Ước lượng thời gian:** 5 – 6 giờ (chia đều 4 người viết từng chương song song, 1 người biên tập định dạng PDF).
- **Người phụ trách đề xuất:** **Toàn nhóm** — **Nam** (Chương 1, 5 & biên tập PDF), **Anh** (Chương 2 — Tools/Skills/Patterns), **Huy** (Chương 3 — Scheduler & Modern C++), **Ân** (Chương 4 — SQLite/ICS/Harness/Benchmark).
- **Điểm rubric có thể cải thiện:** **+5.5 đến +6.0 điểm** mục E2 (`0.0 → 5.5–6.0/6`).
- **Rủi ro regression:** Không.

---

#### REM-704: Quay Video Demo YouTube Unlisted, Xác minh Quyền GitHub/Nhóm 4 người và Đóng gói ZIP nộp bài
- **Task ID:** `REM-704`
- **Mức độ ưu tiên:** `P0 — BLOCKER`
- **Yêu cầu chính thức liên quan:** Video YouTube Unlisted (Mục E3 — 5 điểm); Quy cách nộp bài ZIP, quyền truy cập private repo cho giảng viên, xác nhận quy mô nhóm 4 thành viên (Phase 8 & 9).
- **Hiện trạng:** Chưa có video YouTube Unlisted; chưa có gói ZIP nghiệm thu; quyền truy cập repo private và xác nhận ngoại lệ nhóm 4 người đang ở trạng thái `UNVERIFIED`.
- **Root cause:** Chưa đến bước đóng gói cuối kỳ G8.
- **File cần chỉnh sửa:**
  - Cập nhật link YouTube Unlisted vào `README.md` và Báo cáo PDF (`docs/EduSchedule-Agent_Report.pdf`).
  - Tạo file ZIP nộp bài bên ngoài thư mục Git (không commit file `.zip` vào repo).
- **Giải pháp kỹ thuật:**
  - **Kịch bản Video Demo (6–10 phút, quay màn hình trực tiếp Full HD 1080p, không cắt ghép giả):**
    1. *(0:00 – 1:00)* Giới thiệu nhóm & kiến trúc EduSchedule-Agent (lướt nhanh Component Diagram).
    2. *(1:00 – 2:30)* Clean build từ đầu (`cmake -S . -B build -DBUILD_TESTING=ON && cmake --build build`) & chạy `ctest` PASS 100% (chứng minh build sạch, không lỗi).
    3. *(2:30 – 4:30)* Demo chế độ `--agent` với Ollama thật: bài toán đa bước tự chủ gọi tool (vd: `memory_search` → `calculator` / `task_decomposer` → `read_file`) + demo 1 tình huống `LoopDetector` phát hiện lặp và dừng an toàn + demo `ToolRegistry` chặn tool chưa được allow.
    4. *(4:30 – 6:30)* Demo chế độ `--schedule` với đầu vào văn bản mơ hồ & ảnh TKB (`--image`), cho thấy hệ thống hỏi xác nhận (`needs_confirmation`), sau đó `--resume` + `--answers` → lập lịch + Adaptive Recovery → xuất `.ics` và mở thử file `.ics` trên Google Calendar / Windows Calendar.
    5. *(6:30 – 8:30)* Demo chạy `run_eval --mode ollama` trên bộ 10 task, mở xem nhanh 1 file `trajectory_*.json` và `eval_summary.json` kèm tổng kết Success Rate.
  - **Nghiệm thu gói nộp & hành chính:**
    - Đăng video chế độ **Unlisted**, kiểm tra mở xem trong cửa sổ ẩn danh (Incognito).
    - Xác minh đã cấp quyền Collaborator (Read/Write theo yêu cầu môn học) cho tài khoản GitHub của giảng viên trên repo private.
    - Lưu lại bằng chứng xác nhận cho phép nhóm 4 thành viên (email/tin nhắn Moodle).
    - Nén file ZIP sạch đúng tên quy định (loại trừ `.git/` nếu không yêu cầu hoặc giữ theo yêu cầu môn học, **bắt buộc loại trừ** `build/`, `output/`, `.venv/`, `.kagglex/`), giải nén thử ở thư mục mới và build lại lần cuối.
- **Dependency:** `REM-602`, `REM-603`, `REM-702`, `REM-703`.
- **Acceptance criteria:**
  1. Video YouTube Unlisted phát mượt, rõ chữ terminal, rõ giọng thuyết minh, mở được bằng trình duyệt ẩn danh.
  2. File ZIP giải nén ra trên máy/thư mục mới build & `ctest` PASS 100%, không chứa API key/PAT/build cache.
  3. Toàn bộ 15 mục trong *Final Submission Checklist* của `PROJECT_AUDIT_REPORT.md` đạt `[x]`.
- **Test case cần bổ sung:** Dry-run chạy toàn bộ lệnh demo 1 lần trước khi bấm quay (chú ý kiểm tra mốc `--planning-end-utc-seconds` luôn lớn hơn thời điểm thực khi quay!).
- **Ước lượng thời gian:** 3 – 4 giờ.
- **Người phụ trách đề xuất:** **Võ Hoàng Nam** *(điều phối quay & đóng gói)* cùng **Anh, Huy, Ân** *(mỗi thành viên thuyết minh hoặc kiểm duyệt phần demo thuộc module của mình)*.
- **Điểm rubric có thể cải thiện:** **+5.0 điểm** mục E3 (`0.0 → 5.0/5`).
- **Rủi ro regression:** Không.

---

### Phase 8: Bonus nếu đủ điều kiện *(CỔNG ĐIỀU KIỆN NGHIÊM NGẶT)*

> **Nguyên tắc cổng Phase 8 (Go/No-Go Gate):**
> **TUYỆT ĐỐI KHÔNG bắt đầu bất kỳ task nào trong Phase 8 cho đến khi 100% các task từ Phase 1 đến Phase 7 (`REM-101` → `REM-704`) đã hoàn thành, đã commit sạch trên nhánh nộp bài, đã có Báo cáo PDF & Video cơ bản, VÀ nhóm vẫn còn dư ít nhất 2 – 3 ngày làm việc trước hạn nộp.** Nếu bắt đầu làm Bonus, bắt buộc phát triển trên **nhánh phụ riêng** (ví dụ `feature/bonus-vector-search`) và chỉ merge sau khi toàn bộ test cơ bản vẫn PASS 100%.

#### REM-801: Bonus 2 — Persistent Memory Vector Search qua Ollama `/api/embed` và Cosine Similarity trong C++ *(Tùy chọn ưu tiên duy nhất)*
- **Task ID:** `REM-801`
- **Mức độ ưu tiên:** `P3 — OPTIONAL (CONDITIONAL)`
- **Yêu cầu chính thức liên quan:** Bonus 2 — Persistent Memory Vector Search (+2 điểm; Phase 10).
- **Hiện trạng:** Bảng SQL `memory_embeddings(id, memory_id, model_name, dimensions, embedding BLOB, embedded_at_utc)` đã được tạo sẵn trong `src/tools/memory_tool.cpp:126–134` và thiết kế kỹ thuật chi tiết đã có trong `docs/PERSISTENCE_SQLITE_VECTOR_ICS_TRAJECTORY.md`. Chưa có code C++ gọi `/api/embed` và tính Cosine Similarity.
- **Root cause:** Chưa triển khai vì ưu tiên lõi bắt buộc.
- **File cần chỉnh sửa:**
  - `src/tools/memory_tool.h`, `src/tools/memory_tool.cpp` (mở rộng tùy chọn cấu hình `embedEndpointUrl` & `embedModel = "nomic-embed-text"` với fallback sang SQL `LIKE` hiện có).
  - `tests/memory_tool_test.cpp` (thêm unit test Cosine Similarity + serialization `float32` BLOB + HTTP mock `/api/embed` + fallback khi server tắt).
  - `CMakeLists.txt` (link `CURL::libcurl` cho `memory_tool_test` nếu gọi HTTP trực tiếp).
- **Giải pháp kỹ thuật:**
  - Khi `MemorySaveTool` lưu ký ức và có cấu hình embedding endpoint: gửi HTTP POST tới `/api/embed` (`{"model":"nomic-embed-text","input":content}`), kiểm tra `embeddings[0].size() > 0`, serialize `std::vector<float>` thành binary BLOB và ghi vào `memory_embeddings` trong cùng transaction SQLite. Nếu Ollama không chạy → vẫn lưu bảng `memories` thành công và ghi chú `embedding_saved: false` (graceful fallback).
  - Khi `MemorySearchTool` truy vấn: tạo embedding cho `query`, đọc các vector cùng `(model_name, dimensions)` từ `memory_embeddings`, tính Cosine Similarity trong C++, xếp hạng top-K theo điểm tương đồng ngữ nghĩa; nếu không gọi được `/api/embed` hoặc chưa có vector → tự động fallback về SQL `LIKE` hiện tại.
- **Dependency:** **Hoàn tất 100% Phase 1 – Phase 7** + còn dư >= 2 ngày.
- **Acceptance criteria:**
  1. Lưu câu `"Hạn nộp đồ án lập trình hướng đối tượng là ngày 30/12"` và truy vấn `"Khi nào phải giao bài tập lớn OOP?"` (khác từ khóa) trả đúng bản ghi với `cosine_score` cao.
  2. Khi tắt Ollama, `memory_save` và `memory_search` vẫn hoạt động bình thường qua fallback `LIKE` (0 regression ở `memory_tool_test` và `r11_e2e`).
  3. Cập nhật mục demo nhỏ vào video / phụ lục PDF.
- **Test case cần bổ sung:** Unit test `cosineSimilarity` (vector cùng hướng = 1.0, trực giao = 0.0, vector 0 an toàn không chia 0), round-trip `float32` BLOB SQLite, mock HTTP `/api/embed` và fallback offline.
- **Ước lượng thời gian:** 5 – 6 giờ.
- **Người phụ trách đề xuất:** **Đỗ Hồng Ân** *(vốn đã viết tài liệu thiết kế `TASK-04` cho đúng phần này)*.
- **Điểm rubric có thể cải thiện:** **+2.0 điểm thưởng (Bonus 2)**.
- **Rủi ro regression:** Trung bình (liên kết thêm `libcurl` vào `memory_tool` và thay đổi thời gian chạy test nếu không truyền `embedEndpointUrl = ""` trong test offline). Khắc phục: mặc định chỉ bật embedding khi truyền tường minh endpoint/flag.

---

#### REM-802: Bonus 3 — Multi-agent Coordination (`std::jthread` + Thread-safe Message Queue) *(Chỉ xem xét nếu cực kỳ dư thời gian)*
- **Task ID:** `REM-802`
- **Mức độ ưu tiên:** `P3 — DEFERRED (KHÔNG KHUYẾN NGHỊ TRONG ĐỢT NÀY)`
- **Yêu cầu chính thức liên quan:** Bonus 3 — Multi-agent Coordination (+2 điểm; Phase 10).
- **Hiện trạng:** Hệ thống hiện chạy đơn luồng tuần tự, 0 dòng `std::jthread`/`std::mutex`. *(Lưu ý: Bonus 1 — GUI Agent không đưa vào kế hoạch vì rủi ro phụ thuộc hệ điều hành & chi phí cài đặt cao nhất).*
- **Root cause:** Không thuộc phạm vi bắt buộc 100 điểm.
- **File cần chỉnh sửa:** `src/harness/harness_runner.h` (bổ sung `runParallelSubtasks`), tạo `src/harness/message_queue.h` (template thread-safe queue dùng `std::mutex` + `std::condition_variable`), test mới trong `tests/harness_contract_test.cpp`.
- **Giải pháp kỹ thuật:** Triển khai `ThreadSafeQueue<T>` và hàm điều phối chạy 2 `AgentLoop` độc lập (mỗi agent có `OllamaClient` riêng vì `CURL*` easy handle không thread-safe, và `ToolRegistry` / `SandboxEnvironment` riêng!) trên 2 `std::jthread` song song, trao đổi kết quả subtask về coordinator qua queue.
- **Dependency:** Hoàn tất 100% Phase 1 – 7 + `REM-801` + còn dư >= 4 ngày + có Linux TSan để kiểm tra race condition.
- **Acceptance criteria:** 2 sub-agent chạy đồng thời không race condition, không deadlock, không dùng chung `CURL*` handle, và có demo chứng minh thời gian chạy song song ngắn hơn tuần tự.
- **Test case cần bổ sung:** Concurrency test chạy 2 `AgentLoop` (ScriptedLLM có độ trễ nhỏ) song song qua `ThreadSafeQueue`, kiểm chứng không mất message và không data race.
- **Ước lượng thời gian:** 8 – 10 giờ.
- **Người phụ trách đề xuất:** **Võ Hoàng Nam** & **Đỗ Hồng Ân**.
- **Điểm rubric có thể cải thiện:** **+2.0 điểm thưởng (Bonus 3)**.
- **Rủi ro regression:** **Cao** (`libcurl` handle, SQLite lock contention, race condition khi demo). Do đó chỉ triển khai khi đã chốt xong bản nộp 95+ điểm an toàn.

---

## 3. Biểu đồ Phụ thuộc & Đường găng (Mermaid Dependency Graph & Critical Path)

```mermaid
flowchart LR
    subgraph P1["Phase 1: Build & Blockers"]
        REM101["REM-101: 5 Missing Tests (P0 - Anh)"]
        REM102["REM-102: Clean Tree & Commit (P0 - Nam)"]
        REM103["REM-103: GCC16 Release & OutOfTree (P1 - Nam)"]
    end

    subgraph P2["Phase 2: Mandatory Tools & Security"]
        REM201["REM-201: Real ExecTool + Timeout (P1 - Anh)"]
        REM202["REM-202: Fix Path Prefix & Skill JSON (P1 - Anh)"]
        REM203["REM-203: ICS Folding & Search Env (P2 - An)"]
    end

    subgraph P3["Phase 3: OOP & Strategy"]
        REM301["REM-301: Real FunctionalEvaluator + Strategy (P0 - An)"]
        REM302["REM-302: Cleanup Dead Files & Client Factory (P2 - Anh/Nam)"]
    end

    subgraph P4["Phase 4: Modern C++"]
        REM401["REM-401: Lock C++26 Check & Linux Sanitizer (P1 - Huy/Nam)"]
    end

    subgraph P5["Phase 5: Integration & Domain"]
        REM501["REM-501: Optional Thought in StepEvent (P1 - Nam)"]
        REM502["REM-502: Shared Tool Lib & run_eval Ollama (P0 - An/Nam)"]
        REM503["REM-503: Opt-in maxDailyStudyMinutes (P2 - Huy)"]
    end

    subgraph P6["Phase 6: Testing & Benchmark"]
        REM601["REM-601: 10 Benchmark Tasks 4-4-2 (P0 - An/Huy/Anh)"]
        REM602["REM-602: Live Ollama 10-Task Run & Analysis (P0 - An/Nam)"]
        REM603["REM-603: Full Clean OutOfTree CTest Gate (P1 - Team)"]
    end

    subgraph P7["Phase 7: Docs, UML & Demo"]
        REM701["REM-701: 4 Complete UML Diagrams (P1 - Anh/Huy)"]
        REM702["REM-702: Rewrite README.md (P0 - Nam)"]
        REM703["REM-703: Final Report PDF (P0 - Team)"]
        REM704["REM-704: YouTube Unlisted Demo & ZIP (P0 - Nam/Team)"]
    end

    subgraph P8["Phase 8: Bonus Gate (Optional)"]
        REM801["REM-801: Bonus 2 Vector Search (P3 - An)"]
        REM802["REM-802: Bonus 3 Multi-Agent (P3 - Deferred)"]
    end

    REM101 --> REM102
    REM101 --> REM201
    REM101 --> REM202
    REM101 --> REM302

    REM102 --> REM103
    REM102 --> REM203
    REM102 --> REM301
    REM102 --> REM302
    REM102 --> REM401
    REM102 --> REM501
    REM102 --> REM503

    REM201 --> REM502
    REM202 --> REM502
    REM301 --> REM502

    REM301 --> REM601
    REM502 --> REM601
    REM501 --> REM602
    REM601 --> REM602

    REM103 --> REM603
    REM203 --> REM603
    REM302 --> REM603
    REM401 --> REM603
    REM503 --> REM603
    REM601 --> REM603

    REM301 --> REM701
    REM501 --> REM701
    REM502 --> REM701

    REM603 --> REM702
    REM701 --> REM702
    REM602 --> REM703
    REM603 --> REM703
    REM701 --> REM703

    REM602 --> REM704
    REM702 --> REM704
    REM703 --> REM704

    REM704 -.->|Only if >=2 days left| REM801
    REM801 -.->|Only if >=4 days left| REM802

    style REM101 fill:#ffcccc,stroke:#cc0000,stroke-width:2px
    style REM102 fill:#ffcccc,stroke:#cc0000,stroke-width:2px
    style REM301 fill:#ffcccc,stroke:#cc0000,stroke-width:2px
    style REM502 fill:#ffcccc,stroke:#cc0000,stroke-width:2px
    style REM601 fill:#ffcccc,stroke:#cc0000,stroke-width:2px
    style REM602 fill:#ffcccc,stroke:#cc0000,stroke-width:2px
    style REM703 fill:#ffcccc,stroke:#cc0000,stroke-width:2px
    style REM704 fill:#ffcccc,stroke:#cc0000,stroke-width:2px
```

### 3.1. Đường găng (Critical Path) — Chuỗi bắt buộc quyết định tổng thời gian hoàn thành
Chuỗi công việc dài nhất không thể rút ngắn nếu không làm xong bước trước (tô viền đỏ trên sơ đồ):

$$\text{REM-101 (3.5h)} \rightarrow \text{REM-102 (1.5h)} \rightarrow \text{REM-301 (3.5h)} \rightarrow \text{REM-502 (4.5h)} \rightarrow \text{REM-601 (4.5h)} \rightarrow \text{REM-602 (2.5h)} \rightarrow \text{REM-703 (5.5h)} \rightarrow \text{REM-704 (3.5h)}$$

- **Tổng thời lượng thuần trên Critical Path:** **~29 giờ làm việc nối tiếp** (~4 ngày lịch nếu mỗi thành viên làm đều 4–5 giờ/ngày và không bị tắc ở khâu chạy model Ollama/Kaggle).
- **Nhận xét quản trị:** Mọi chậm trễ ở `REM-101` (Anh), `REM-301`/`REM-502`/`REM-601` (Ân) hoặc `REM-602` (chạy live Ollama) đều sẽ trực tiếp đẩy lùi ngày hoàn thiện Báo cáo PDF (`REM-703`) và quay Video (`REM-704`).

### 3.2. Chiến lược triển khai Song song (Parallel Tracks) & Task phải hoàn thành trước

- **Cổng bắt buộc phải xong TRƯỚC (Ngày 1 — Sáng/Chiều):**
  - `REM-101` (Anh) và rà soát diff `REM-102` (Nam) phải chốt trước tiên để cả nhóm làm việc trên một nhánh sạch, build CTest xanh 100%.
- **4 Làn chạy song song ngay sau Cổng Ngày 1 (Ngày 1 Tối – Ngày 3):**
  - **Làn A (Đỗ Hồng Ân — Critical Path):** `REM-301` (`FunctionalEvaluator` + Strategy) → `REM-502` (`run_eval --mode ollama`) → `REM-601` (10 tasks) → `REM-602` (Live run); chen `REM-203` (ICS folding) trong lúc chờ review.
  - **Làn B (Trần Hồng Anh — Parallel Track):** `REM-201` (`ExecTool` thật + timeout) song song với `REM-202` (vá `starts_with` & `adaptive_recovery.md`) → `REM-302` (dọn file 0-byte) → `REM-701` (vẽ Class Diagram & Component Diagram ngay sau khi `REM-301` chốt chữ ký `Evaluator`).
  - **Làn C (Võ Hoàng Nam — Parallel Track):** `REM-103` (GCC 16 `-Werror` & out-of-tree `find_repo_path`) → `REM-501` (`thought` tùy chọn trong `AgentLoop`) → chuẩn bị khung `REM-702` (`README.md`) & môi trường Ollama/Kaggle cho `REM-602`.
  - **Làn D (Trương Hoàng Huy — Parallel Track):** `REM-401` (C++26 CMake check + chạy thử Linux ASan/UBSan) → `REM-503` (opt-in `maxDailyStudyMinutes`) → hỗ trợ fixture `BM-05/06/09/10` cho Ân (`REM-601`) → `REM-701` (vẽ 2 Sequence Diagrams Agent Run & Harness Batch).
- **Hợp lưu nghiệm thu (Ngày 4 – Ngày 5):**
  - `REM-603` (Freeze code & Clean Out-of-tree Full CTest Gate) → song song chốt `REM-702` (`README.md`) & `REM-703` (Báo cáo PDF) → `REM-704` (Quay Video YouTube Unlisted & đóng gói ZIP).

---

## 4. Phân công công việc cho 4 thành viên & Tác động cân bằng Git

Phân công dưới đây bám sát **đúng sở hữu module trong Project Plan và lịch sử Git thực tế** (không giao chéo module để mọi thành viên nắm chắc và tự tin bảo vệ 100% mã nguồn của mình):

| Thành viên | Sở hữu thực tế (Project Plan & Git) | Các Task được giao (Phase 1 – 7) | Tổng thời lượng dự kiến | Tác động đến cân bằng đóng góp Git (Phase 8) |
| :--- | :--- | :--- | :---: | :--- |
| **Võ Hoàng Nam** *(Trưởng nhóm)* | `OllamaClient`, `AgentLoop`, `LoopDetector`, `DeadlineExtractor`, CLI, CMake | `REM-102`, `REM-103`, `REM-302` *(phần client)*, `REM-401` *(phối hợp)*, `REM-501`, `REM-502` *(hỗ trợ CLI/Ollama)*, `REM-602` *(hỗ trợ live)*, `REM-702`, `REM-703` *(chủ biên)*, `REM-704` | **14 – 16 giờ** | Hạn chế viết thêm nhiều dòng production code mới (~150 dòng sửa gọn); tập trung review, tích hợp, docs và demo → tỷ lệ Gross Source LOC của Nam tự nhiên hạ từ `40.5%` xuống **~35–36%**. |
| **Trần Hồng Anh** | `ITool`, `ToolRegistry`, `SkillLoader`, `skills/*.md`, `FileTool`, `ExecTool`, `TaskDecomposer`, `TaskRepository` | `REM-101` *(5 file test)*, `REM-201` *(`ExecTool` thật)*, `REM-202` *(path prefix & skill JSON)*, `REM-302` *(dọn file cũ)*, `REM-601` *(fixture `BM-02/08`)*, `REM-603` *(test)*, `REM-701` *(Class & Component UML)*, `REM-703` *(Chương 2)* | **14 – 16 giờ** | Giải quyết triệt để điểm yếu `test_add = 0` (tăng lên ~700–1,000 dòng test thật), thêm ~200–300 dòng C++ `ExecTool` → nâng tỷ lệ Source lên **~22–23%**. |
| **Đỗ Hồng Ân** | `SQLite`, `MemoryTool`, `WebSearchTool`, `Trajectory`, `IcsExporter`, `IEnvironment`, `IEvaluator`, `HarnessRunner`, `run_eval` | `REM-203` *(ICS folding)*, `REM-301` *(`FunctionalEvaluator` + Strategy)*, `REM-502` *(`run_eval --mode ollama`)*, `REM-601` *(10 benchmark tasks)*, `REM-602` *(chạy live benchmark)*, `REM-603` *(negative test)*, `REM-703` *(Chương 4)* *(+ `REM-801` nếu đủ điều kiện)* | **16 – 19 giờ** | Đóng góp thêm ~600–800 dòng C++/test chất lượng cao tại Harness & Benchmark → nâng tỷ lệ Gross Source của Ân từ `18.8%` lên **~22–23%**, đưa độ lệch `max% - min%` xuống **dưới 15%** (đạt chuẩn <= 20% theo cả hai công thức Gross & Net!). |
| **Trương Hoàng Huy** | `Scheduler`, `ConstraintValidator`, `PriorityStrategy`, `CalculatorTool`, `ScheduleSolverTool`, `ConflictCheckerTool`, C++26 `views::concat` | `REM-401` *(C++26 check & Linux sanitizer)*, `REM-503` *(opt-in `maxDailyStudyMinutes`)*, `REM-601` *(fixture/oracle `BM-05/06/09/10`)*, `REM-603` *(test)*, `REM-701` *(2 Sequence UML)*, `REM-703` *(Chương 3)* | **10 – 13 giờ** | Commit thêm `REM-503` và fixture/test (~200–300 dòng C++) → nâng tỷ lệ Source lên **~19–20%**, đồng thời đảm bảo Huy nắm chắc 100% để bảo vệ câu hỏi về C++26 & thuật toán lập lịch. |

### 4.1. Ghi chú riêng về quy mô nhóm (4 thành viên) và Quy chế Git cần xác nhận với Giảng viên

> **[!IMPORTANT] Rủi ro hành chính bắt buộc phải xác minh trước khi nộp bài:**
> 1. **Quy mô nhóm 4 thành viên vs Đề bài quy định 1–3 thành viên:** Repository và Project Plan ghi nhận 4 thành viên (**Võ Hoàng Nam, Trần Hồng Anh, Trương Hoàng Huy, Đỗ Hồng Ân**). Trưởng nhóm (**Võ Hoàng Nam**) cần kiểm tra lại và lưu bằng chứng xác nhận của giảng viên (email, danh sách đăng ký nhóm trên Moodle hoặc thông báo lớp) cho phép nhóm hoạt động với 4 thành viên, đồng thời trình bày minh bạch trong phần mở đầu và bảng phân công của Báo cáo PDF.
> 2. **Khoảng trống lịch sử Git 19.91 ngày (`07/11/2026` → `27/11/2026`):** Đây là dữ kiện lịch sử thực tế đã xảy ra (> ngưỡng 7 ngày quy định). **Tuyệt đối không dùng `git rebase` hay sửa timestamp commit để gian lận lịch sử.** Từ ngày 14/12 đến hạn nộp, cả 4 thành viên đều phải commit đều đặn hàng ngày/cách ngày (khoảng cách <= 2 ngày) cho các task trong kế hoạch này và chuẩn bị lời giải thích trung thực về đợt gián đoạn giữa kỳ khi bảo vệ.
> 3. **Kỹ năng bảo vệ cá nhân:** Trước buổi bảo vệ 1 ngày, nhóm tổ chức 1 buổi phản biện nội bộ 45 phút dựa trên **20 câu hỏi trong Mục 15.2 của `PROJECT_AUDIT_REPORT.md`**, trong đó mỗi thành viên bắt buộc tự giải thích trực tiếp mã nguồn của mình và điểm nối với 3 thành viên còn lại.

---

## 5. Dự báo cải thiện điểm số theo Rubric chính thức (Thang 100)

| Nhóm / Tiêu chí Rubric | Điểm tối đa | Hiện tại (Xác nhận) | Sau Phase 1 – 7 (Mục tiêu) | Tăng thêm | Các Task đóng góp chính |
| :--- | :---: | :---: | :---: | :---: | :--- |
| **A1.** Class Diagram & 4 sơ đồ UML | 5.0 | 2.0 | **5.0** | +3.0 | `REM-701` |
| **A2.** Inheritance & LSP | 5.0 | 5.0 | **5.0** | 0.0 | Giữ vững (`REM-302`) |
| **A3.** Đủ 4 Design Patterns, đúng context | 10.0 | 9.0 | **10.0** | +1.0 | `REM-301` |
| **A4.** Separation of concerns (Agent độc lập Harness) | 5.0 | 5.0 | **5.0** | 0.0 | Giữ vững |
| **B1.** Đủ kỹ thuật Modern C++ (17/20/23/26) | 12.0 | 12.0* | **12.0** | *(Bảo vệ +3.0)* | `REM-102`, `REM-401` |
| **B2.** Memory management & Smart pointers | 4.0 | 4.0 | **4.0** | 0.0 | Giữ vững + Linux ASan (`REM-401`) |
| **B3.** Exception handling có ý nghĩa | 4.0 | 4.0 | **4.0** | 0.0 | Giữ vững |
| **C1.** 5 tool cơ bản (+3 tool bổ sung) | 10.0 | 8.0 | **9.5 – 10.0** | +1.5 đến +2.0 | `REM-201`, `REM-202`, `REM-203` |
| **C2.** Agent loop & Loop detection | 5.0 | 5.0 | **5.0** | 0.0 | Giữ vững |
| **C3.** Skill system load & inject đúng | 5.0 | 4.5 | **5.0** | +0.5 | `REM-103`, `REM-202` |
| **C4.** Harness runner & Trajectory output | 5.0 | 4.5 | **5.0** | +0.5 | `REM-501`, `REM-502` |
| **D1.** 10 task benchmark hợp lệ, đa dạng (4-4-2) | 5.0 | 1.5 | **5.0** | +3.5 | `REM-502`, `REM-601` |
| **D2.** Evaluator hoạt động đúng & JSON hợp lệ | 5.0 | 2.5 | **5.0** | +2.5 | `REM-301`, `REM-603` |
| **D3.** Báo cáo Success Rate có phân tích | 5.0 | 0.0 | **4.5 – 5.0** | +4.5 đến +5.0 | `REM-602`, `REM-703` |
| **E1.** README đầy đủ build/run/Ollama | 4.0 | 1.5 | **4.0** | +2.5 | `REM-101`, `REM-702` |
| **E2.** Báo cáo PDF thiết kế, khó khăn, kết quả, tự chấm | 6.0 | 0.0 | **5.5 – 6.0** | +5.5 đến +6.0 | `REM-703` |
| **E3.** YouTube Demo Unlisted | 5.0 | 0.0 | **5.0** | +5.0 | `REM-704` |
| **TỔNG ĐIỂM CƠ BẢN** | **100.0** | **68.5** *(64–70)* | **93.0 – 97.0** *(tối đa 98.5)* | **+27.5 đến +29.0** | Toàn bộ Phase 1 – 7 |
| **Bonus (Tùy chọn sau cổng G8)** | *+6.0* | *0.0* | *0.0 hoặc +2.0* | *(+2.0 nếu xong `REM-801`)* | `REM-801` (chỉ khi dư >= 2 ngày) |

*\*Ghi chú: Điểm B1 hiện tại (12.0) giả định đã commit `src/scheduler/scheduler.cpp` và `CMakeLists.txt` (`REM-102`). Dự báo điểm mang tính định hướng ôn tập và kiểm soát chất lượng, không thay thế quyết định chấm thi chính thức của giảng viên.*

---

## 6. Nguyên tắc chống Regression trong suốt quá trình thực thi

Để đảm bảo không phá vỡ 11,152 dòng code production và hơn 200 ca kiểm thử đang chạy tốt:
1. **Đóng băng chữ ký giao diện cốt lõi:** Không đổi chữ ký hàm ảo của `LLMClient::chat()`, `ITool`, `AgentLoop::run()`/`StepHook`, `ITaskRepository`, `ConstraintValidator`, `Scheduler::createProposal()`/`createRecoveryProposal()`, `IEvaluator::evaluate()` và `HarnessRunner` constructor cũ.
2. **Opt-in cho mọi mở rộng mới:** Trường `thought` trong `AgentLoop` (`REM-501`), `maxDailyStudyMinutes` trong `DailyStudyWindow` (`REM-503`), các trường kiểm chứng mới của `BenchmarkTask` (`REM-301`) và `EDUSCHEDULE_SEARCH_URL` (`REM-203`) đều có giá trị mặc định giữ nguyên 100% hành vi cũ.
3. **Chạy kiểm thử hồi quy sau mỗi Task:** Sau mỗi task có sửa code, bắt buộc chạy `ctest --test-dir build --output-on-failure` trước khi commit. Không gom sửa nhiều phase vào một commit khổng lồ.
4. **Duy trì tối giản mã kiểm thử:** Mở rộng các file test sẵn có (`tests/harness_contract_test.cpp`, `tests/trajectory_ics_test.cpp`, `tests/task025/agent_loop_test.cpp`, `tests/scheduler_test.cpp`, `tests/run_eval_cli_test.py`) thay vì tạo thêm file test lẻ tẻ ngoài 5 file cần khôi phục ở `REM-101`.
