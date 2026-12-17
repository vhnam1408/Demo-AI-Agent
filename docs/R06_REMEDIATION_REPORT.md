# BÁO CÁO TRIỂN KHAI KHẮC PHỤC PHẠM VI R06 — EDUSCHEDULE-AGENT

- **Phạm vi thực hiện:** Chỉ chỉnh sửa mã nguồn và kiểm thử thuộc phạm vi **R06 của Võ Hoàng Nam** theo [AGENTS.md](file:///e:/AntiGravity/AI%20Agent/AGENTS.md). Không chỉnh sửa module của Trần Hồng Anh, Trương Hoàng Huy hoặc Đỗ Hồng Ân; không commit, push, reset, clean, stash hoặc sửa lịch sử Git.
- **Nhánh & Commit gốc:** `feature/r06-latest-integration` (`fa65006` — `feat(r01,r05,r06): integrate scheduling CLI and ReAct policy skills`).
- **Môi trường kiểm chứng:** Windows (MSYS2 UCRT64), `g++ 16.1.0`, `CMake 4.4.4`, `Ninja 1.13.2`, `libcurl 8.20.0`, `SQLite3`, `Python 3.12.10` / `3.14.5`.
- **Ngày hoàn tất:** 2026-12-14.

---

## 1. Executive Summary

Đợt thực thi khắc phục trong phạm vi **R06** đã hoàn thành toàn bộ các hạng mục hợp lệ của Võ Hoàng Nam (`REM-102` phân tích & kế hoạch chia commit, `REM-302` LLM Backend Factory & Agent OOP, `AgentLoop` & `LoopDetector` hardening, `REM-501` tích hợp luồng đầu cuối phía R06, `REM-202` tương thích out-of-tree & cấu hình WebSearch phía CLI R06, và `REM-402` rà soát an toàn bộ nhớ/ngoại lệ) mà **không vi phạm quyền sở hữu module của thành viên khác** và **không gây regression**.

### Kết quả nổi bật trước và sau

| Hạng mục kiểm chứng | Baseline (trước sửa) | Sau khắc phục R06 | Trạng thái |
|---|---|---|---|
| `tests/r06/regression` (out-of-tree CTest) | **9 / 11 PASS** (fail `available_task025_http`, `r06_cli_skill_paths`) | **13 / 13 PASS (100%)** (đã thêm `available_ollama_client`, `available_ollama_http`) | **DONE** |
| `tests/r06/r06_test.cpp` (deterministic cases) | 31 PASS, 0 FAIL, 1 NOT RUN (`R06-T18`) | **35 PASS, 0 FAIL**, 1 NOT RUN (`R06-T18` live Kaggle) | **DONE** |
| `tests/task013` (parser + tool client transport) | 2 / 2 PASS | **2 / 2 PASS (100%)** | **DONE** |
| `tests/core03` (Huy Scheduler + Agent integration) | 7 / 7 PASS | **7 / 7 PASS (100%)** | **DONE** |
| `benchmark/r13/verify_r13.py --mode mock --runs 2` | 2 / 2 PASS (4/4 runs; `BM-H01` = 90 phút, `BM-H02` Infeasible) | **2 / 2 PASS (4/4 runs)** | **DONE** |
| Compiler warnings (`-std=c++23 -Wall -Wextra -Wpedantic`) trên 9 file R06 | Chưa kiểm chuẩn toàn bộ | **0 warnings / 0 errors** trên cả 9/9 file | **DONE** |
| `git diff --check` trên toàn bộ 14 file đã chạm | Có 1 dòng trống cuối file `schedule_cli.cpp` | **Exit 0 (sạch whitespace/EOF)** | **DONE** |
| ASan / UBSan / LSan (MinGW GCC 16 Windows) | Chưa kiểm chứng | **UNVERIFIED — ENVIRONMENT LIMITATION** (`-lasan` / `-lubsan` không có trong MSYS2 MinGW GCC 16) | **UNVERIFIED** |
| Root `CMakeLists.txt` (`-DBUILD_TESTING=ON`) | FAIL Generate (thiếu 5 file test của Anh) | **BLOCKED — EXTERNAL DEPENDENCY** (ngoài phạm vi R06) | **BLOCKED** |

---

## 2. Baseline trước khi chỉnh sửa & Kiểm kê 26 file modified (Phase 0 & REM-102)

### 2.1. Hiện trạng Git và chuỗi công cụ tại Baseline

- **Branch:** `feature/r06-latest-integration` tại `fa65006`.
- **Staged diff (`git diff --cached --stat`):** Trống (0 file staged).
- **Unstaged diff (`git diff --stat`):** 26 file modified (`+2185 / -193`), 0 file bị xóa.
- **Untracked files/dirs tồn tại sẵn:** `CSC10003_study_schedule.ics`, `software_design_pattern_study.ics` (artifact thử nghiệm cũ), `benchmark/fixtures/`, `benchmark/r13/`, `docs/PROJECT_AUDIT_REPORT.md`, `docs/REMEDIATION_PLAN.md`, `docs/R09.md`, `docs/R10_Tool_Registry.md`, `kaggle/`.
- **Nguyên nhân lỗi CMake gốc (`CMakeLists.txt:330-399`):** Tra cứu `git log --all` trên 5 đường dẫn `tests/task18_exec_dag_test.cpp`, `tests/task22_decomposer_bootstrapper_test.cpp`, `tests/task26_tool_registry_repository_test.cpp`, `tests/task30_file_repo_scheduler_integration_test.cpp`, `tests/core02_skill_loader_registry_test.cpp` trả về **rỗng hoàn toàn**. Các file này **chưa từng được commit lên bất kỳ nhánh nào** khi merge PR #25 (`3888334` — `Tran-Hong-Anh`), nên target trong `CMakeLists.txt` trỏ đến file không tồn tại. Theo quy tắc, không tạo stub rỗng và không sửa `CMakeLists.txt` ngoài phạm vi R06; sử dụng dự án kiểm thử cô lập `tests/r06/regression`, `tests/task013` và `tests/core03` để build & test độc lập.
- **Ollama cục bộ:** Đã cài `C:\Users\Admin\AppData\Local\Programs\Ollama\ollama.exe` với 2 model nhẹ (`qwen2.5:0.5b`, `moondream:latest`), dịch vụ nền chưa chạy sẵn tại thời điểm kiểm chứng; khi chạy `ai_agent.exe --url http://127.0.0.1:11434 --model qwen2.5:0.5b`, client báo lỗi `ConnectionRefused` gọn gàng (`exit 1`) không crash và không fallback sang mock.

### 2.2. Bảng phân loại toàn bộ 26 file modified hiện có tại Baseline (REM-102)

| File | Owner | Existing changes | Purpose | Risk | Allowed to modify | Action |
|---|---|---|---|---|---|---|
| `.gitignore` | Shared (Nam commit gần nhất) | +21 dòng | Bỏ qua log/evidence, `.env*`, `*.sqlite`, `*.bak` | Thấp | Không cần sửa | Giữ nguyên, tách commit `chore(git)` |
| `CMakeLists.txt` | Shared (Nam/Huy/Anh) | +20/-? dòng (`CXX_STANDARD 26`, link tools/SQLite/`stdc++exp`) | Build `ai_agent` + C++26 `scheduler_core` | Cao (conflict + 5 test thiếu) | Không sửa (chờ Anh/Huy) | Giữ nguyên; ghi nhận blocker |
| `docs/agent_contract.md` | Võ Hoàng Nam | +47 dòng | Ghi nhận contract R01/R06/StepEvent/strict JSON | Thấp | Có (R06) | Giữ nguyên (đã khớp contract) |
| `include/agent/agent_loop.h` | Võ Hoàng Nam | +5 dòng (`setMaxFormatRepairs`) | Giao diện `AgentLoop` | Trung bình | **Có (R06)** | Đã cập nhật (`buildSystemPrompt`, non-copyable, clear helpers) |
| `include/client/llm_client.h` | Võ Hoàng Nam | +25 dòng (`backend`, Basic Auth, `ca_bundle_path`) | Giao diện `LLMClient`, `LLMConfig` | Trung bình | **Có (R06)** | Đã cập nhật (`validate_llm_config`, `create_llm_client(cfg)`) |
| `include/client/ollama_client.h` | Võ Hoàng Nam | +9 dòng (`resolve_ca_bundle`, `default_libcurl_cainfo`) | Giao diện `OllamaClient` | Thấp | **Có (R06)** | Giữ nguyên API đã đủ rõ |
| `src/agent/agent_cli.cpp` | Võ Hoàng Nam | +381 dòng (R10 domain wiring, `ValidatedIcsExporter`, `PolicyCheckedWebSearch`) | CLI `--agent` | Cao | **Có (R06)** | Đã sửa `find_repo_path`, factory, `--web-search-endpoint`, lifetime `events` |
| `src/agent/agent_loop.cpp` | Võ Hoàng Nam | +56 dòng (schema injection, format repair) | Cài đặt `AgentLoop` | Cao | **Có (R06)** | Đã sửa Template Method invariant, canonical loop sig, `catch(...)` |
| `src/agent/deadline_extractor.cpp` | Võ Hoàng Nam | +73 dòng (image split-pass fallback) | Trích xuất deadline text+ảnh (R05) | Trung bình | Có (R05/Nam) | Giữ nguyên (đã qua `r05_cli` + `verify_r13`) |
| `src/agent/schedule_cli.cpp` | Võ Hoàng Nam | +172 dòng (recovery preview, `--db`, `--export-ics`) | CLI `--schedule` (R05/R13) | Cao | **Có (R06/R05)** | Đã sửa `skills_path`, factory, lifetime `events`, EOF newline |
| `src/client/ollama_client.cpp` | Võ Hoàng Nam | +192 dòng (Basic Auth, CA bundle, ngrok headers) | Cài đặt `OllamaClient` | Cao | **Có (R06)** | Đã hoàn thiện factory, validation, 64-bit post size, moved-from, JSON null/error |
| `src/client/ollama_tool_chat.cpp` | Võ Hoàng Nam | +8 dòng (Basic Auth/kaggle checks) | `chat_with_tools` (TASK-013) | Trung bình | **Có (R06)** | Đã dùng chung `validate_llm_config`, check `!m_curl`, `catch(std::exception)` |
| `src/main.cpp` | Võ Hoàng Nam | +25 dòng (env config, `--insecure`) | Entry point `ai_agent` | Thấp | **Có (R06)** | Đã chuyển sang dùng factory `create_llm_client(config)` |
| `src/models/sqlite_task_repository.cpp` | Đỗ Hồng Ân | +22 dòng (`reportErrors` cho `findAll`) | Báo lỗi đọc SQLite trong R10 | Trung bình | **Không (Ân)** | Bảo toàn nguyên trạng |
| `src/scheduler/scheduler.cpp` | Trương Hoàng Huy | +33 dòng (`std::views::concat` C++26) | C++26 ranges (R09) | Cao (chưa commit) | **Không (Huy)** | Bảo toàn nguyên trạng |
| `src/tools/ConflictCheckerTool.cpp` | Trương Hoàng Huy | +3 dòng (description rõ hơn) | Tool 7 mô tả rõ cho LLM | Thấp | **Không (Huy)** | Bảo toàn nguyên trạng |
| `src/tools/ScheduleSolverTool.cpp` | Trương Hoàng Huy | +4 dòng (description rõ hơn) | Tool 6 mô tả rõ cho LLM | Thấp | **Không (Huy)** | Bảo toàn nguyên trạng |
| `src/tools/TaskLookupTool.cpp` | Trần Hồng Anh | +6 dòng (description rõ hơn) | Tool lookup mô tả rõ cho LLM | Thấp | **Không (Anh)** | Bảo toàn nguyên trạng |
| `src/tools/web_search_tool.cpp` | Đỗ Hồng Ân | +346 dòng (DuckDuckGo parser, CA bundle, `fallback_reason`) | WebSearch thật + mock fallback | Cao | **Không (Ân)** | Bảo toàn nguyên trạng |
| `src/tools/web_search_tool.h` | Đỗ Hồng Ân | +1 dòng (`schema()`) | Khai báo `schema()` cho WebSearchTool | Thấp | **Không (Ân)** | Bảo toàn nguyên trạng |
| `tests/core03/CMakeLists.txt` | Shared (Nam/Huy) | +3 dòng (`CXX_STANDARD 26`) | Build độc lập CORE-03 với C++26 | Thấp | Không cần sửa | Bảo toàn nguyên trạng (7/7 PASS) |
| `tests/ollama_client_smoke_test.cpp` | Võ Hoàng Nam | +107 dòng (Basic Auth, CA bundle) | Test `OllamaClient` | Thấp | **Có (R06)** | Đã mở rộng test factory, config, moved-from, HTTP edge cases |
| `tests/r05/cli_test.py` | Võ Hoàng Nam | +71 dòng (image split-pass, recovery, ICS/SQLite) | Test HTTP CLI `--schedule` | Trung bình | Có (R05/Nam) | Giữ nguyên (PASS 100%) |
| `tests/r06/regression/CMakeLists.txt` | Võ Hoàng Nam | +21 dòng | Partial regression CMake R06 | Thấp | **Có (R06)** | Đã thêm target `available_ollama_client` & `available_ollama_http` |
| `tests/task025/agent_http_test.py` | Võ Hoàng Nam | +450 dòng (R10, ICS guard, two-session, auth) | Test HTTP CLI `--agent` | Cao | **Có (R06)** | Đã thêm regression test unknown backend & `--web-search-endpoint offline` |
| `tests/web_search_tool_test.cpp` | Đỗ Hồng Ân | +277 dòng (loopback HTTP/TLS test) | Unit test `WebSearchTool` | Trung bình | **Không (Ân)** | Bảo toàn nguyên trạng (PASS) |

---

## 3. Danh sách file đã thay đổi trong đợt khắc phục R06 này

Toàn bộ **14 file** chỉnh sửa dưới đây đều thuộc **100% quyền sở hữu R06 của Võ Hoàng Nam** (đã xác minh bằng `git log -n 1`):

| File | Nội dung thay đổi | Lý do | Risk |
|---|---|---|---|
| [llm_client.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/client/llm_client.h) | Khai báo `validate_llm_config(const LLMConfig&)` và overload `create_llm_client(const LLMConfig&)` trả `std::expected<std::unique_ptr<LLMClient>, LLMError>`, giữ nguyên overload 2 tham số cũ. | Hoàn thiện Factory + C++23 `std::expected` error reporting, không phá vỡ caller cũ (`task01_ollama_smoke_test.cpp`). | Thấp |
| [ollama_client.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/client/ollama_client.cpp) | Chuẩn hóa backend (`local_ollama`, `kaggle_remote`, `ollama`), kiểm tra host URL hợp lệ, từ chối backend rỗng/lạ không fallback mock; dùng `CURLOPT_POSTFIELDSIZE_LARGE`, giới hạn 32 MiB response & ảnh, chặn null/moved-from `m_curl`, xử lý `done_reason: null` và JSON `{"error":...}` trên HTTP 200. | Khắc phục `REM-302` & `REM-402` (memory/exception/protocol safety). | Trung bình |
| [ollama_tool_chat.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/client/ollama_tool_chat.cpp) | Thay khối kiểm tra config lặp lại bằng `validate_llm_config(m_config)`, thêm kiểm tra moved-from `!m_curl` và `catch (const std::exception&)`. | Xóa code trùng lặp (DRY), thống nhất hợp đồng cấu hình giữa `chat()` và `chat_with_tools()`. | Thấp |
| [agent_loop.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/agent/agent_loop.h) | Xóa copy constructor/copy assignment (`= delete`); thêm `clearToolRegistry()`, `clearSkillLoader()`; tách `protected: virtual std::string buildSystemPrompt(...) const`. | Ngăn object slicing/dangling copy, làm sạch Template Method và vòng đời con trỏ mượn (`REM-302`, `REM-402`). | Thấp |
| [agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp) | Reset `history_` và `loop_detector_` trực tiếp trong `run()` trước `onStart()`; chuẩn hóa chữ ký JSON (`canonicalActionSignature`) trước `LoopDetector`; tách thân `buildSystemPrompt()`; bổ sung `catch (...)` trong `act()`. | Bảo vệ invariant của Template Method kể cả khi subclass override `onStart()`/`parseDecision()`; đảm bảo canonical loop detection. | Trung bình |
| [loop_detector.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/agent/loop_detector.h) | Thêm getter chỉ đọc `config()` và `historySize()`. | Hỗ trợ kiểm thử hộp trắng và quan sát trạng thái mà không phá encapsulation. | Rất thấp |
| [agent_cli.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_cli.cpp) | Nâng cấp `find_repo_path()` (thêm `EDUSCHEDULE_REPO_ROOT` + fallback `__FILE__` cho out-of-tree build); thêm `--web-search-endpoint` / `EDUSCHEDULE_WEB_SEARCH_URL`; dùng `create_llm_client(config)`; khai báo `events` trước `agent` và gọi `agent.setStepHook({})` sau `run()`. | Sửa 2 test fail out-of-tree (`available_task025_http`, `r06_cli_skill_paths`); áp dụng DIP/Factory; loại bỏ dangling lambda capture. | Trung bình |
| [schedule_cli.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/schedule_cli.cpp) | Nâng cấp `skills_path()` (hỗ trợ out-of-tree build + `EDUSCHEDULE_REPO_ROOT`); chuyển cả 2 vị trí tạo client sang `create_llm_client(...)`; khai báo `events` trước `agent` + gỡ hook sau `run()`; xóa dòng trống dư ở EOF. | Đồng nhất Factory/DIP và lifetime safety giữa `--agent` và `--schedule`. | Trung bình |
| [main.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/main.cpp) | Tạo client qua `create_llm_client(config)` thay vì khởi tạo trực tiếp `OllamaClient`. | Đảm bảo toàn bộ entry point đi qua abstraction `LLMClient` + Factory. | Thấp |
| [ollama_client_smoke_test.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/ollama_client_smoke_test.cpp) | Thêm kiểm thử cho 16 case cấu hình sai, cả 2 overload `create_llm_client` (`local_ollama`, `kaggle_remote`, `ollama`, empty, unknown, mock), moved-from safety, `done_reason: null`, empty content, HTTP 200 error JSON. | Đáp ứng đầy đủ test matrix Phase 2.1, 2.2 và REM-402. | Thấp |
| [ollama_http_test.py](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/ollama_http_test.py) | Thêm nhánh mock server cho `done-reason-null`, `empty-content`, `ok-with-error`. | Kiểm chứng HTTP transport thực tế cho các trường hợp biên JSON response. | Thấp |
| [r06_test.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/r06/r06_test.cpp) | Thêm `static_assert` (virtual dtor, non-copyable) và 4 nhóm test mới: `R06-template-method-override-and-invariants`, `R06-loop-sequences-and-subclass-canonicalization`, `R06-repeated-tool-failure-triggers-loop-stop`, `R06-multistep-three-tool-chain`. | Kiểm chứng Template Method, toàn bộ chuỗi LoopDetector (`AAAAA`, `ABABAB`, `ABCABC`, `A(x)A(y)A(z)`, key-order), tool failure loop và chuỗi 3 tool. | Thấp |
| [agent_http_test.py](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/task025/agent_http_test.py) | Thêm regression test cho `EDUSCHEDULE_BACKEND=unknown_provider` (fail-fast `exit 1`) và `--web-search-endpoint offline` (`source=mock_fallback fallback_reason=offline_mode`). | Đảm bảo không regression ở CLI HTTP contract. | Thấp |
| [tests/r06/regression/CMakeLists.txt](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/r06/regression/CMakeLists.txt) | Đăng ký thêm `available_ollama_client` và `available_ollama_http` vào suite regression R06. | Tự động hóa kiểm thử Factory + OllamaClient + HTTP trong 1 lệnh CTest. | Thấp |

---

## 4. Trạng thái từng Task (theo Definition of Done)

| Task ID | Before | After | Evidence | Test result | Remaining work |
|---|---|---|---|---|---|
| **REM-102** (phần R06) | Working tree lẫn 26 file của 4 thành viên, chưa phân loại | **DONE (phân tích & kế hoạch commit)** | Mục 2.2 & Mục 12 báo cáo này; `git diff --check` = 0 | Sạch diff trên 14 file R06 | Người dùng/nhóm tự thực hiện commit theo từng tác giả (không tự động commit) |
| **REM-302** | `create_llm_client` chỉ nhận `"ollama"`; CLI gọi thẳng `OllamaClient`; `AgentLoop` copyable; chưa có test override `observe`/`act` | **DONE** | [llm_client.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/client/llm_client.h), [ollama_client.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/client/ollama_client.cpp), [agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp), [main.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/main.cpp) | `available_ollama_client` PASS, `available_ollama_http` PASS, `task13_*` 2/2 PASS, `r06_deterministic` 35/35 PASS | Không còn trong R06 |
| **Phase 3 (AgentLoop & LoopDetector)** | Thiếu test `ABCABC`, tool-failure loop, subclass raw JSON key order, `onStart()` override invariant | **DONE** | `canonicalActionSignature()` + `run()` reset invariant tại [agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp) | `r06_deterministic` 35/35 PASS, `available_task025` PASS, `available_agent_contract` PASS | Không còn trong R06 |
| **REM-501** (phần điều phối R06) | Out-of-tree fail `r06_cli_skill_paths` & `available_task025_http`; chưa xác minh tổng hợp 7 kịch bản qua `AgentLoop` | **IMPLEMENTED — PARTIAL LIVE VERIFICATION** (mock/scripted + real SQLite/Scheduler/ICS **PASS**; live Kaggle `qwen3.8:27b` chưa chạy trong phiên này) | `available_task025_http` PASS, `r05_cli` PASS, `available_core03_agent` PASS, `verify_r13.py --mode mock` 2/2 PASS (`BM-H01`=90 phút, `BM-H02`=Infeasible) | 13/13 R06 + 7/7 CORE-03 + 2/2 R13 mock PASS | Chạy lại live E2E với Ollama/Kaggle model thực (`R06-T18`) và chờ Ân nối `benchmark/run_eval.cpp --mode ollama` (`REM-502`) |
| **REM-202** (phần CLI R06) | Out-of-tree build không tìm được `assets/mock_web_search.json`; chưa có cờ chọn endpoint WebSearch ở CLI | **DONE (R06 scope)** (`WebSearchTool` core thuộc Ân giữ nguyên) | `find_repo_path()` + `--web-search-endpoint` tại [agent_cli.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_cli.cpp) | `available_web_search_tool` PASS, `available_task025_http` PASS (cả mặc định lẫn `--web-search-endpoint offline`) | Cài đặt/tài liệu hóa `CURL_CA_BUNDLE=C:/msys64/ucrt64/etc/ssl/certs/ca-bundle.crt` khi demo online trên Windows MSYS2; kiểm tra tool mở rộng thuộc Anh/Ân/Huy |
| **REM-402** | Có nguy cơ dangling capture `&events`, moved-from `m_curl` UB, `CURLOPT_POSTFIELDSIZE` 32-bit trên Windows, `AgentLoop` copyable | **DONE (static + unit verified; sanitizers UNVERIFIED on MinGW)** | `g++ -Wall -Wextra -Wpedantic` 0 warnings trên 9/9 file; moved-from test PASS | 13/13 R06 + 2/2 task013 PASS | Chạy ASan/UBSan trên Linux/WSL hoặc Kaggle (MinGW GCC 16 không kèm `libasan`/`libubsan`) |

---

## 5. Các lỗi đã sửa

| Bug | Root cause | Solution | Regression test |
|---|---|---|---|
| `create_llm_client()` trả `nullptr` với `"local_ollama"` và `"kaggle_remote"`, trong khi `LLMConfig::backend` dùng 2 tên này | [ollama_client.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/client/ollama_client.cpp) cũ chỉ so sánh `backend == "ollama"` | Bổ sung `is_supported_ollama_backend()`, `validate_llm_config()`, overload `create_llm_client(const LLMConfig&)` và cập nhật 2-arg `create_llm_client()` + 3 CLI caller | `tests/ollama_client_smoke_test.cpp` (16 invalid cases + 5 valid factory cases + 3 unknown/empty/mock rejections) & `tests/task025/agent_http_test.py` (`unknown_backend_rejected`) |
| `validate_client_config()` bỏ lọt backend rỗng/lạ và URL thiếu host (`"http://"`) | Chỉ kiểm tra `starts_with("http://")`, không kiểm tra `cfg.backend` và phần authority host | Bổ sung `has_valid_http_endpoint()` + kiểm tra `cfg.backend` trong `validate_llm_config()`, dùng chung cho cả `chat()` và `chat_with_tools()` | `tests/ollama_client_smoke_test.cpp` (tests 11–15) |
| `available_task025_http` và `r06_cli_skill_paths` FAIL khi build out-of-tree | `find_repo_path()` ([agent_cli.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_cli.cpp)) và `skills_path()` ([schedule_cli.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/schedule_cli.cpp)) chỉ duyệt từ `exe_dir` và `cwd`, không tìm thấy `skills/` và `assets/mock_web_search.json` khi cả 2 nằm ngoài repo | Bổ sung tầng tìm kiếm `EDUSCHEDULE_REPO_ROOT` (ưu tiên 1) và fallback duyệt ngược từ thư mục nguồn `__FILE__` (ưu tiên 4 sau `exe_dir` và `cwd`) | `r06_cli_skill_paths` (PASS) & `available_task025_http` (PASS) trong out-of-tree build |
| `OllamaClient::chat()` có thể crash (null deref `curl_easy_reset(nullptr)`) trên đối tượng moved-from | `OllamaClient(OllamaClient&&) = default` để `m_curl == nullptr`, nhưng `chat()`/`http_post()` chưa kiểm tra `m_curl` | Kiểm tra `if (!m_curl)` ở đầu `chat()`, `chat_with_tools()` và `http_post()`, trả `LLMErrorType::NetworkError` sạch | `tests/ollama_client_smoke_test.cpp` (cả gọi ngay sau move lẫn sau `set_config()`) |
| `parse_ollama_response()` ném `json::type_error` khi Ollama trả `"done_reason": null` hoặc chấp nhận HTTP 200 chứa `{"error": ...}` | `j.value("done_reason", "stop")` ném lỗi nếu key tồn tại với giá trị `null`; không kiểm tra field `"error"` | Kiểm tra tường minh `j.is_object()`, `j.contains("error")`, kiểm tra `null` cho `model`/`done_reason` | `tests/ollama_http_test.py` + `tests/ollama_client_smoke_test.cpp` (`done-reason-null`, `empty-content`, `ok-with-error`) |
| `CURLOPT_POSTFIELDSIZE` nhận `long` (32-bit trên Windows x64); `write_callback` thiếu kiểm tra null/overflow/cap | Dùng option 32-bit và không giới hạn dung lượng response | Đổi sang `CURLOPT_POSTFIELDSIZE_LARGE` (`curl_off_t`); kiểm tra null, overflow và trần 32 MiB cho response & ảnh | `available_ollama_http` + `task13_client_transport` PASS |
| Dangling lambda capture `[&events]` khi unwind trong `agent_cli.cpp` và `schedule_cli.cpp` | `Json events` được khai báo **sau** `AgentLoop agent`, nên bị hủy trước `agent` | Khai báo `Json events` **trước** `AgentLoop agent` và gỡ `agent.setStepHook({})` ngay sau `agent.run(goal)` | Kiểm tra tĩnh + `r05_cli` & `available_task025_http` PASS |
| Subclass `AgentLoop` ghi đè `onStart()` hoặc `parseDecision()` có thể làm mất reset detector/history hoặc lách chuẩn hóa key JSON | `history_.clear()`/`loop_detector_.reset()` chỉ nằm trong `onStart()`; chữ ký loop ghép thẳng `tool_call->arguments` | Thực hiện `history_.clear(); loop_detector_.reset();` trong `AgentLoop::run()` trước `onStart()` và chuẩn hóa bằng `canonicalActionSignature()` | `R06-template-method-override-and-invariants` & `R06-loop-sequences-and-subclass-canonicalization` trong [r06_test.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/r06/r06_test.cpp) |

---

## 6. Kết quả Build, Kiểm thử & Phân loại bằng chứng thực tế

### 6.1. Các lệnh kiểm chứng đã chạy (100% chạy thực tế trong thư mục tạm out-of-tree)

1. **R06 Regression Suite (`tests/r06/regression`) — 13/13 PASS (25.63s):**
   - `available_agent_contract` (Unit / Mock) — **PASS**
   - `available_agent_foundation` (Unit / Mock + Real Registry & InMemoryRepo) — **PASS**
   - `available_task025` (Unit + Real Parser + Real HarnessRunner) — **PASS**
   - `available_harness` (Contract Integration) — **PASS**
   - `available_core03_agent` (Integration: Real AgentLoop + Scheduler + Validator + Recovery) — **PASS**
   - `available_web_search_tool` (Unit + Loopback HTTP/TLS) — **PASS**
   - `available_ics_exporter_tool` (Unit + Real ICS export) — **PASS**
   - `available_ollama_client` (Unit: Factory + Config + Base64 + CA bundle + Moved-from) — **PASS**
   - `available_ollama_http` (Integration: Real `ai_agent` + `OllamaClient` + Local HTTP server) — **PASS**
   - `r05_cli` (Integration: Real `ai_agent --schedule` + DeadlineExtractor + Confirmation + Recovery + SQLite + ICS) — **PASS**
   - `available_task025_http` (Integration: Real `ai_agent --agent` + Auth + Redirect + Default-Deny + Multi-tool + WebSearch + ICS Guard + Two-session SQLite persistence + Format repair) — **PASS**
   - `r06_cli_skill_paths` (Integration: Real `ai_agent --agent` auto-discover `skills/` từ foreign cwd) — **PASS**
   - `r06_deterministic` (Unit: 35/35 deterministic cases PASS; `R06-T18` NOT RUN do cần live Kaggle) — **PASS**
2. **TASK-013 Suite (`tests/task013`) — 2/2 PASS (1.42s):** `task13_parser` PASS, `task13_client_transport` PASS.
3. **CORE-03 Suite (`tests/core03`) — 7/7 PASS (2.03s):** `scheduler_test`, `constraint_validator_test`, `recovery_test`, `schedule_solver_tool_test`, `conflict_checker_tool_test`, `core03_demo`, `core03_agent_integration_test` tất cả PASS.
4. **R13 Hard Benchmark Verifier (`benchmark/r13/verify_r13.py --mode mock --runs 2`) — 2/2 PASS (4/4 runs):**
   - `BM-H01` (Adaptive Recovery): PASS × 2 lần (khôi phục chính xác **90 phút** cho `T_CODE`, giữ nguyên `S_CODE_MISSED`, `S_UML_LOCKED`, `F_CLASS`, `F_LAB`, không vượt deadline, không trùng giờ, `committed=false`).
   - `BM-H02` (Infeasible Schedule): PASS × 2 lần (`status=Infeasible`, `schedule_valid=false`, 0 phiên mới, `unscheduled_tasks`: `T_PREP=90`, `T_SUBMIT=120`, nêu rõ nguyên nhân và không sửa deadline).
5. **Kiểm tra cảnh báo trình biên dịch:** `g++ -std=c++23 -Wall -Wextra -Wpedantic` cho **0 warning / 0 error** trên tất cả 9 file R06 (`agent_loop.cpp`, `ollama_client.cpp`, `ollama_tool_chat.cpp`, `tool_parser.cpp`, `agent_cli.cpp`, `schedule_cli.cpp`, `main.cpp`, `r06_test.cpp`, `ollama_client_smoke_test.cpp`).
6. **Kiểm tra phân biệt loại test:**
   - **Unit test / Mock-based test:** PASS toàn bộ.
   - **Integration test (Real C++ modules + Loopback HTTP mock):** PASS toàn bộ (24/24 test targets trên 4 bộ kiểm thử).
   - **Real Ollama test (local `127.0.0.1:11434`):** **UNVERIFIED — ENVIRONMENT LIMITATION** (Ollama daemon không chạy sẵn; đã xác minh hành vi graceful `ConnectionRefused` khi server tắt).
   - **End-to-end Live Kaggle LLM (`R06-T18`):** **UNVERIFIED — ENVIRONMENT LIMITATION** (cần phiên Kaggle GPU + ngrok đang chạy).
   - **Sanitizers (ASan/UBSan/LSan):** **UNVERIFIED — ENVIRONMENT LIMITATION** (MSYS2 MinGW GCC 16 không phân phối `libasan`/`libubsan`).

### 6.2. Kiểm kê các kịch bản tích hợp REM-501 (7 kịch bản) & Tool bổ sung (REM-202)

| Kịch bản REM-501 | Luồng xác minh thực tế | Trạng thái |
|---|---|---|
| 1. Deadline Extraction | `ai_agent --schedule` → `DeadlineExtractor` → `DeadlineConfirmation` (`r05_cli` PASS: missing/ambiguous/image split-pass, không tự bịa deadline) | **PASS (mocked HTTP LLM, real C++ extractor/confirmation)** |
| 2. Study Scheduling | `AgentLoop` → `task_lookup` → `schedule_solver` → `conflict_checker` (`available_core03_agent`, `available_task025_http` `r10-domain` PASS) | **PASS (mocked LLM, real C++ Scheduler/Validator/SQLite)** |
| 3. Adaptive Recovery (`BM-H01`) | `ai_agent --schedule` & `core03_agent_integration` (`BM-H01` khôi phục đúng **90 phút**, giữ locked/missed session, không đổi deadline) | **PASS (mocked LLM, real C++ Recovery/Validator)** |
| 4. Infeasible Schedule (`BM-H02`) | `ai_agent --schedule` & `ics-infeasible` (0 phiên vi phạm, báo rõ thiếu `90` & `120` phút, chặn xuất ICS) | **PASS (mocked LLM, real C++ Solver/Guard)** |
| 5. ICS Export | `AgentLoop` → `ValidatedIcsExporter` → `.ics` (`r10-ics-valid` PASS; chặn khi chưa có proposal / chưa qua checker / infeasible) | **PASS (mocked LLM, real C++ ICSExporterTool)** |
| 6. Persistent Memory | `AgentLoop` → `memory_save` → `memory_search` → SQLite (`sqlite-memory` PASS trong `available_task025_http`) | **PASS (mocked LLM, real SQLite)** |
| 7. Multi-step Agent (≥3 tools) | `R06-multistep-three-tool-chain` (3 tool) & `r10-ics-valid` (4 tool thật nối tiếp: `task_lookup` → `schedule_solver` → `conflict_checker` → `ics_exporter`) | **PASS (mocked LLM, real AgentLoop/Registry/Tools)** |

**Bảng kiểm kê Tool bổ sung đăng ký trong `agent_cli.cpp` (tham khảo OpenClaw / Hermes):**

| Tool | Category | Reference | Registration (`agent_cli.cpp`) | Agent callable | Implementation owner | Test status |
|---|---|---|---|---|---|---|
| `task_lookup` / `task_manager` | Domain Data / CRUD | OpenClaw structured data tool | Đã đăng ký (`agent_cli.cpp:426-427`) | Có (Default-Deny, bật bằng `--allow-tool` hoặc R10) | Trần Hồng Anh | PASS trong `available_task025_http` (thiếu unit test riêng do Anh chưa commit `task26_*`) |
| `task_decomposer` | Planning / Workspace Bootstrap | Hermes task planner / workspace tool | Đã đăng ký (`agent_cli.cpp:428`) | Có (`--allow-tool task_decomposer`) | Trần Hồng Anh | PASS trong `available_task025_http` (`session-a-decompose`) |
| `schedule_solver` | Constraint Solver / Recovery | Domain optimization tool | Đã đăng ký trong chế độ R10 (`agent_cli.cpp:249`) & `--schedule` | Có | Trương Hoàng Huy | PASS trong `core03` & `r10-domain` & `r13` |
| `conflict_checker` | Verification / Burnout Critic | Critic/Verifier tool | Đã đăng ký trong chế độ R10 (`agent_cli.cpp:251`) & `--schedule` | Có | Trương Hoàng Huy | PASS trong `core03` & `r10-domain` & `r13` |
| `ics_exporter` | External Calendar Export | Integration exporter tool | Đã đăng ký qua `ValidatedIcsExporter` (`agent_cli.cpp:430`) | Có (`--allow-tool ics_exporter`) | Đỗ Hồng Ân (wrapper bảo vệ: Nam) | PASS trong `available_ics_exporter_tool` & `r10-ics-valid` |

*(Ghi chú REM-202: Khi chạy `web_search` trên Windows MSYS2 UCRT64 mà không đặt `CURL_CA_BUNDLE`, libcurl gặp `ssl_error` với `https://api.duckduckgo.com/` và rơi về `mock_fallback` có gắn nhãn rõ `[web_search source=mock_fallback fallback_reason=ssl_error ...]`. Để chạy HTTPS thật có xác minh TLS đầy đủ trên Windows MSYS2, đặt `CURL_CA_BUNDLE=C:/msys64/ucrt64/etc/ssl/certs/ca-bundle.crt`. Tuyệt đối không tắt `CURLOPT_SSL_VERIFYPEER`.)*

---

## 7. Đánh giá OOP trước và sau (Phạm vi R06)

| Nguyên lý / Pattern | Trước khi sửa | Sau khi sửa |
|---|---|---|
| **DIP & Factory (`LLMClient`)** | `main.cpp`, `agent_cli.cpp`, `schedule_cli.cpp` khởi tạo trực tiếp `OllamaClient`; `create_llm_client()` không hỗ trợ `"local_ollama"` / `"kaggle_remote"`. | Cả 3 CLI đi qua `create_llm_client(config)` trả `std::expected<std::unique_ptr<LLMClient>, LLMError>`, hỗ trợ đầy đủ `"local_ollama"`, `"kaggle_remote"`, `"ollama"`, từ chối backend lạ/rỗng rõ ràng. |
| **Template Method (`AgentLoop`)** | `run()` chưa tự reset `history_`/`loop_detector_` nếu subclass override `onStart()`; `onStart()` ôm dài 65 dòng prompt; chưa có test kiểm chứng override `observe()`/`act()`. | `run()` bảo vệ invariant reset + canonical loop signature; tách `buildSystemPrompt()` làm extension point sạch; có unit test kiểm chứng override `buildSystemPrompt`, `observe`, `act`, `onStart`, `onFinished`. |
| **Encapsulation & Ownership** | `AgentLoop` còn copy constructor mặc định; `events` hủy trước `agent`; `OllamaClient` moved-from chưa kiểm `m_curl`. | `AgentLoop` non-copyable + `virtual ~AgentLoop()`; thêm `clearToolRegistry()`/`clearSkillLoader()`; `events` khai báo trước `agent` + gỡ hook sau `run()`; `OllamaClient` kiểm `!m_curl` an toàn. |
| **Separation of Concerns** | Đã tách tốt `AgentLoop` khỏi `HarnessRunner`. | Giữ nguyên tuyệt đối: `agent_loop.h`/`.cpp` **không** include `harness/`, `ollama_client.h`, `scheduler/`, `sqlite` hay `ics`. |

---

## 8. Đánh giá yêu cầu chính thức thuộc phạm vi R06

- **LLMClient & OllamaClient:** **PASS (unit + HTTP mock)**; **UNVERIFIED (live Ollama/Kaggle trong phiên này)** — hỗ trợ text-only và multimodal Base64 qua cùng `chat()`, cấu hình đầy đủ URL/model/temperature/max_tokens/timeout/BasicAuth/CA bundle, phân loại đủ 7 `LLMErrorType` bằng C++23 `std::expected`.
- **AgentLoop & LoopDetector:** **PASS** — hỗ trợ multi-step ReAct, strict JSON + legacy compatibility, Default-Deny tool policy qua `ToolRegistry`, Generic Repeat & Ping-Pong với ngưỡng cấu hình được, chuẩn hóa JSON key order, dừng graceful khi đạt `max_steps` hoặc lặp nghiêm trọng, reset sạch giữa các lần chạy.
- **Observer / Hook (StepHook) & Template Method:** **PASS** — `AgentLoop` không biết `HarnessRunner`, phát đủ 11 trường `StepEvent`, được kiểm chứng cả trong `r06_test` và `harness_contract_test`.
- **Skill Injection phía AgentLoop:** **PASS** — gọi `SkillLoader::selectSkills(user_goal)` ở đầu mỗi `run()`, chèn vào system prompt có hàng rào bảo vệ protocol/policy, tự động tìm thư mục `skills/` cả khi chạy out-of-tree.

---

## 9. Những điểm còn thiếu (trong và ngoài R06)

1. **Trong phạm vi R06 nhưng bị giới hạn môi trường hiện tại:**
   - Chưa chạy live LLM (`R06-T18` trên Kaggle `qwen3.8:27b` hoặc Ollama local daemon) trong phiên kiểm chứng này.
   - Chưa chạy ASan/UBSan/LSan do MSYS2 MinGW GCC 16 trên Windows không có `libasan`/`libubsan` (cần chạy trên Linux/WSL/Kaggle).
2. **Ngoài phạm vi R06 (thuộc thành viên khác — giữ nguyên theo `AGENTS.md`):**
   - Root `CMakeLists.txt` lỗi Generate do thiếu 5 file test của Anh.
   - `benchmark/run_eval.cpp` chặn `--mode ollama` và `FunctionalEvaluator` chưa chấm thật (của Ân).
   - `ExecTool` mới mô phỏng 2 lệnh nội bộ, chưa chạy subprocess thật (của Anh).
   - Lỗi `starts_with` prefix traversal ở `FileTool`/`SkillLoader` và sai key `"action"` trong `skills/adaptive_recovery.md` (của Anh).
   - `tests/deadline_extractor/CMakeLists.txt` dùng `-Werror` gây lỗi build Release GCC 16 (của Nam/shared — chưa nằm trong nhóm R06 được giao sửa hôm nay; cần gỡ `-Werror` hoặc nâng phạm vi).
   - Tài liệu nộp bài (`README.md`, 4 UML Mermaid đầy đủ, Báo cáo PDF, Video YouTube Unlisted) và xác nhận ngoại lệ nhóm 4 người với giảng viên.

---

## 10. Cross-Module Blockers

| Blocker | Owner | File | Required change | Impact | Suggested solution |
|---|---|---|---|---|---|
| **B1:** Thiếu 5 file test khiến root CMake Generate thất bại | Trần Hồng Anh | `CMakeLists.txt:330-399` | Commit đầy đủ 5 file `tests/task18_exec_dag_test.cpp`, `task22_*`, `task26_*`, `task30_*`, `core02_*` (hoặc đồng bộ lại danh sách target thật) | Không thể chạy `cmake -S . -B build` mặc định khi chấm bài | Anh commit 5 file test thật từ máy cá nhân và chạy `ctest` ở root |
| **B2:** `run_eval.cpp` khóa `--mode ollama` & `FunctionalEvaluator` false positive | Đỗ Hồng Ân | `benchmark/run_eval.cpp:252-279`, `src/harness/evaluator.h:161`, `benchmark/tasks.json`, `tests/run_eval_cli_test.py` | Bật `--mode ollama` nối `create_llm_client(config)` + `ToolRegistry` + `SkillLoader`; cài đặt `FunctionalEvaluator` chấm assertion thật; mở rộng `tasks.json` lên ≥10 task (4 dễ, 4 TB, 2 khó); cập nhật đồng bộ `tests/run_eval_cli_test.py` | Mất điểm nặng ở mục D (Benchmark 15đ) và Strategy Pattern | Ân dùng trực tiếp `create_llm_client(config)` mới của R06 để nối `run_eval` với `OllamaClient` |
| **B3:** `ExecTool` chưa thực thi lệnh thật | Trần Hồng Anh | `src/tools/exec_tool.cpp` | Thực thi subprocess an toàn với allowlist lệnh, bắt stdout/stderr và timeout | Rủi ro mất điểm mục C (5 tool cơ bản — 10đ) | Anh triển khai `CreateProcess`/`popen` có allowlist + timeout |
| **B4:** Lỗi prefix traversal & key skill sai | Trần Hồng Anh | `src/tools/file_tool.cpp:82`, `src/agent/SkillLoader.cpp:153`, `skills/adaptive_recovery.md:27` | Thay `starts_with` bằng `lexically_relative` (như `SandboxEnvironment`); đổi `"action": "preview_recovery"` thành `"operation": "recovery_preview"` | Lỗi bảo mật path traversal và LLM gọi sai JSON schema khi phục hồi lịch | Anh sửa theo `REM-203` |
| **B5:** `tests/deadline_extractor` bật `-Werror` lỗi trên GCC 16 `-O3` | Shared / Nam (R05) | `tests/deadline_extractor/CMakeLists.txt:24` | Bỏ `-Werror` (giữ `-Wall -Wextra -Wpedantic`) để tránh false positive `-Werror=array-bounds` trong `<bits/regex.h>` của GCC 16 | Build Release suite `deadline_extractor` lỗi | Gỡ `-Werror` khi chuyển sang đợt sửa R05/build |
| **B6:** Thay đổi C++26 của Huy chưa commit & chưa đủ 15 edge-case test | Trương Hoàng Huy | `src/scheduler/scheduler.cpp`, `CMakeLists.txt:86`, `tests/scheduler_test.cpp` | Commit phần `std::views::concat` (R09) dưới tên Huy và bổ sung test biên Scheduler | Rủi ro mất điểm C++26 (Mục B) và cân bằng đóng góp Git | Huy tự commit thay đổi R09 + bổ sung 15 ca biên |

*(Lưu ý về tác động lên test ngoài R06: đã rà soát `tests/harness_contract_test.cpp` — đã chạy và **PASS** trong `available_harness`; `benchmark/run_eval.cpp` và `tests/run_eval_cli_test.py` không bị phá vỡ vì toàn bộ public API cũ của `AgentLoop` và `LLMClient` đều được giữ tương thích 100%.)*

---

## 11. Những việc Anh, Ân và Huy cần phối hợp ngay

- **Trần Hồng Anh:** (1) Commit 5 file test thiếu để mở khóa root CMake (`REM-101`), (2) nâng cấp `ExecTool` (`REM-201`), (3) sửa `FileTool`/`SkillLoader` `lexically_relative` và `skills/adaptive_recovery.md` (`REM-203`).
- **Đỗ Hồng Ân:** (1) Cài đặt thật `FunctionalEvaluator` (`REM-301`), (2) mở khóa `--mode ollama` trong `benchmark/run_eval.cpp` bằng `create_llm_client(config)` vừa hoàn thiện + đồng bộ `tests/run_eval_cli_test.py` (`REM-502`), (3) hoàn thiện bộ ≥10 task `benchmark/tasks.json` và chạy benchmark thật (`REM-601`, `REM-602`), (4) review và commit các thay đổi ở `web_search_tool.cpp` và `sqlite_task_repository.cpp`.
- **Trương Hoàng Huy:** (1) Commit phần C++26 `std::views::concat` trong `scheduler.cpp` + `CMakeLists.txt` (`REM-401`), (2) bổ sung đủ 15 test biên Scheduler (`REM-603`).
- **Cả nhóm (Nam điều phối):** Xác nhận bằng văn bản với giảng viên về **quy mô nhóm 4 thành viên** và **khoảng trống Git 19.91 ngày**, sau đó hoàn thiện `README.md`, 4 sơ đồ UML, Báo cáo PDF và Video YouTube Unlisted (`REM-701` → `REM-703`).

---

## 12. Danh sách Commit đề xuất theo Conventional Commits (KHÔNG tự động commit)

Để bảo toàn quyền tác giả trung thực (không gộp code của Anh/Huy/Ân vào commit của Nam):

1. **Nam (R06 — Client & Factory):**
   - `feat(client): add validated LLMConfig and multi-backend create_llm_client factory`
   - Files: `include/client/llm_client.h`, `include/client/ollama_client.h`, `src/client/ollama_client.cpp`, `src/client/ollama_tool_chat.cpp`, `tests/ollama_client_smoke_test.cpp`, `tests/ollama_http_test.py`
2. **Nam (R06 — AgentLoop OOP & LoopDetector):**
   - `refactor(agent): harden AgentLoop Template Method invariants and canonical loop detection`
   - Files: `include/agent/agent_loop.h`, `include/agent/loop_detector.h`, `src/agent/agent_loop.cpp`, `tests/r06/r06_test.cpp`, `docs/agent_contract.md`
3. **Nam (R05/R06 — CLI Integration & Out-of-tree Portability):**
   - `feat(cli): route CLI backends through LLMClient factory and fix out-of-tree asset discovery`
   - Files: `src/main.cpp`, `src/agent/agent_cli.cpp`, `src/agent/schedule_cli.cpp`, `src/agent/deadline_extractor.cpp`, `tests/task025/agent_http_test.py`, `tests/r05/cli_test.py`, `tests/r06/regression/CMakeLists.txt`
4. **Nam (Chore — Git ignore & R06 docs):**
   - `chore(repo): ignore local runtime logs, sqlite temp files, and env secrets`
   - Files: `.gitignore` *(dọn 2 file `.ics` tạm ở root sau khi xác nhận với nhóm)*
5. **Huy (R09/R10 — tách riêng tác giả Huy):**
   - `feat(scheduler): adopt C++26 std::views::concat in findAvailableSlots and clarify tool descriptions`
   - Files: `src/scheduler/scheduler.cpp`, `src/tools/ScheduleSolverTool.cpp`, `src/tools/ConflictCheckerTool.cpp`, `tests/core03/CMakeLists.txt`, `CMakeLists.txt` (phần `CXX_STANDARD 26`)
6. **Ân (R10/R11 — tách riêng tác giả Ân):**
   - `feat(tools,sqlite): harden WebSearchTool DuckDuckGo/TLS handling and SQLite findAll error reporting`
   - Files: `src/tools/web_search_tool.h`, `src/tools/web_search_tool.cpp`, `tests/web_search_tool_test.cpp`, `src/models/sqlite_task_repository.cpp`
7. **Anh (R10 — tách riêng tác giả Anh):**
   - `docs(tools): clarify TaskLookupTool JSON schema description` + commit bổ sung 5 file test thiếu (`CMakeLists.txt:330-399`).

---

## 13. Kiến thức Võ Hoàng Nam cần nắm để bảo vệ phần R06

1. **Factory & DIP (`include/client/llm_client.h`, `src/client/ollama_client.cpp`):**
   - Giải thích tại sao có 2 overload `create_llm_client`: overload mới trả `std::expected<std::unique_ptr<LLMClient>, LLMError>` (C++23) để truyền lý do lỗi chi tiết mà không dùng exception cho control flow, còn overload 2 tham số giữ tương thích ngược cho `task01_ollama_smoke_test.cpp`.
   - Giải thích cách phân biệt `local_ollama`, `kaggle_remote` (bắt buộc HTTPS + `verify_ssl=true` + Basic Auth + chặn chuyển Authorization qua cross-origin redirect bằng `CURLOPT_UNRESTRICTED_AUTH=0L`), và alias `ollama`; không bao giờ tự fallback sang mock hay in `api_password`.
2. **Template Method & Invariants (`include/agent/agent_loop.h`, `src/agent/agent_loop.cpp`):**
   - `run()` là hàm **non-virtual** đóng vai trò khung thuật toán (`reset -> onStart -> [observe -> think -> loop_check -> isTerminal -> act -> reportStep] -> finish`).
   - Các điểm mở rộng `protected virtual`: `buildSystemPrompt()`, `onStart()`, `observe()`, `think()`, `act()`, `isTerminal()`, `onFinished()`, `parseDecision()`.
   - Giải thích tại sao `history_.clear()` và `loop_detector_.reset()` phải chạy trong `run()` trước `onStart()`: để đảm bảo subclass quên gọi `AgentLoop::onStart()` cũng không làm rò trạng thái sang lượt sau.
   - Giải thích tại sao xóa copy constructor/copy assignment của `AgentLoop` (`= delete`): tránh object slicing khi đa hình và tránh sao chép con trỏ mượn (`ToolRegistry*`, `SkillLoader*`) / `StepHook` closure.
3. **LoopDetector & Canonicalization (`include/agent/loop_detector.h`, `src/agent/agent_loop.cpp`):**
   - Giải thích cơ chế Generic Repeat (`warning=2`, `critical=4`) và Ping-Pong (`warning=2 cặp`, `critical=3 cặp`), lý do `A B C A B C` không bị gắn nhầm là Ping-Pong, và `canonicalActionSignature()` dùng `nlohmann::json::dump()` sắp xếp key theo thứ tự từ điển để `{"a":1,"b":2}` và `{"b":2,"a":1}` luôn ra cùng chữ ký.
   - Giải thích thứ tự kiểm tra lặp **trước** `act()`: hành động chạm ngưỡng Critical sẽ dừng ngay với `AgentStatus::LoopDetected` và **không** thực thi tool gây tác dụng phụ lần thứ 4 (hay lần thứ 6 với Ping-Pong).
4. **RAII, Memory & Exception Safety (`REM-402`):**
   - `CurlGlobalGuard`, `CurlHandle` (`unique_ptr<CURL, CurlEasyDeleter>`), `CurlSlist` (`unique_ptr<curl_slist, CurlSlistDeleter>`).
   - Xử lý moved-from `OllamaClient` (`if (!m_curl)`), `CURLOPT_POSTFIELDSIZE_LARGE` tránh tràn 32-bit `long` trên Windows x64, giới hạn 32 MiB response trong `write_callback` (không để C++ exception đi qua C callback `noexcept`).
   - Thứ tự khai báo `Json events` trước `AgentLoop agent` và `agent.setStepHook({})` sau `run()` để tránh dangling reference khi stack unwind.
5. **Separation of Concerns (Observer Pattern):**
   - Chứng minh `AgentLoop` hoàn toàn không biết `HarnessRunner` hay `Evaluator`: chỉ phát `StepEvent` qua `StepHook` (`std::function<void(const StepEvent&)>`), truyền đủ 11 trường và `terminal_status` ở bước cuối.

---

## 14. Đánh giá mức độ sẵn sàng tích hợp của R06

- **Trạng thái tích hợp R06:** **SẴN SÀNG TÍCH HỢP (INTEGRATION READY)** cho các module của Anh, Huy và Ân.
- Mọi hợp đồng công khai (`LLMClient`, `create_llm_client`, `AgentLoop`, `StepEvent`, `StepHook`, `LoopDetector`, `ToolRegistry` call path, `SkillLoader` injection) đều đã được kiểm chứng bằng **24/24 test target PASS** trên 4 bộ kiểm thử độc lập với **0 compiler warnings**.
- Điểm duy nhất còn chờ phía R06 khi nhóm tích hợp đầy đủ: chạy 1 lượt live LLM (`R06-T18`) trên Kaggle/Ollama thật và chạy sanitizer trên Linux/Kaggle sau khi Anh mở khóa root CMake và Ân nối `run_eval --mode ollama`.

---

## 15. Ước lượng ảnh hưởng lên Rubric toàn dự án

Chỉ tính trên những tiêu chí có **bằng chứng mới trực tiếp** từ đợt khắc phục R06 này (không cộng điểm trước cho phần của Anh/Ân/Huy hay tài liệu/video chưa hoàn tất):

| Hạng mục Rubric | Điểm Audit trước | Ước tính sau R06 | Mức tăng có bằng chứng | Giải thích trung thực |
|---|---|---|---|---|
| **A. Thiết kế OOP (25đ)** | 19.5 | **21.0** | **+1.5đ** | Hoàn thiện Factory/DIP trên cả 3 CLI, củng cố Template Method invariants + test override `observe`/`act`/`buildSystemPrompt` + non-copyable `AgentLoop`. Vẫn chờ Ân sửa `FunctionalEvaluator` (Strategy) và đủ 4 UML chuẩn. |
| **B. Kỹ thuật C++ (20đ)** | 15.5 | **16.5** | **+1.0đ** | Chuẩn hóa `std::expected` ở Factory/validation, xử lý moved-from, 64-bit curl size, lifetime `events`, 0 warnings `-Wall -Wextra -Wpedantic` trên toàn R06. Sanitizer trên Windows MinGW vẫn `UNVERIFIED`. |
| **C. Chức năng (25đ)** | 18.5 | **19.5** | **+1.0đ** | Sửa 2 lỗi out-of-tree CLI (`r06_cli_skill_paths`, `available_task025_http`), phủ đủ 25 nhóm kiểm thử R06, xác minh 7 kịch bản tích hợp ở mức mock/real C++. Vẫn bị chặn ở `ExecTool` (Anh) và live Ollama/Kaggle chưa chạy lại. |
| **D. Benchmark (15đ)** | 6.5 | **6.5** | **0.0đ** | Thuộc phạm vi của Ân (`REM-502`, `REM-601`, `REM-602` chưa sửa). |
| **E. Tài liệu (15đ)** | 8.5 | **8.5** | **0.0đ** | Chưa cập nhật `README.md`, Báo cáo PDF, 4 UML và Video YouTube (`REM-701..703`). |
| **Tổng cơ bản (100đ)** | **68.5** | **~72.0** | **+3.5đ** | **Chưa đạt 90+ điểm toàn dự án** cho đến khi hoàn tất các blocker ngoài R06 (Anh: `REM-101/201/203`, Ân: `REM-301/502/601/602`, Huy: `REM-401/603`, Cả nhóm: `REM-701..703`). |
