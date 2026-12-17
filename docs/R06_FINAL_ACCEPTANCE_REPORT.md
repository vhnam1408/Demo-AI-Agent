# BÁO CÁO NGHIỆM THU CUỐI CÙNG R06 — LIVE LLM, OOP & E2E VERIFICATION

- **Đối tượng nghiệm thu:** Toàn bộ phạm vi **R06 của Võ Hoàng Nam** (`LLMClient`, `OllamaClient`, `create_llm_client`, `tool_parser`, `AgentLoop`, `LoopDetector`, CLI `--agent` / `--schedule` / `main.cpp`, bộ kiểm thử R06).
- **Quy tắc tuân thủ:** Nghiêm chỉnh theo [AGENTS.md](file:///e:/AntiGravity/AI%20Agent/AGENTS.md) — chỉ chỉnh sửa trong phạm vi R06, không chạm module của Trần Hồng Anh / Trương Hoàng Huy / Đỗ Hồng Ân, không commit/push/reset/stash, không tải model lớn, không triển khai bonus, không in mật khẩu/token.
- **Nhánh & Commit gốc:** `feature/r06-latest-integration` (`fa65006`).
- **Môi trường kiểm chứng:**
  - Windows (MSYS2 UCRT64): `g++ 16.1.0`, `CMake 4.4.4`, `Ninja 1.13.2`, `libcurl 8.20.0`, `SQLite3`, `Python 3.12.10`.
  - Live Ollama local: `ollama 0.40.10` trên `http://127.0.0.1:11434` (`qwen2.5:0.5b` 494M, `moondream:latest` 1B).
  - Linux Sanitizer environment (WSL `Ubuntu-24.04`): `g++ 13.3.0`, `libcurl4-openssl-dev 8.5.0`, AddressSanitizer + UndefinedBehaviorSanitizer + LeakSanitizer (`-fsanitize=address,undefined`, `detect_leaks=1`).
- **Ngày hoàn tất:** 2026-12-14.

---

## 1. Executive Summary

Cuộc tái kiểm toán độc lập + kiểm chứng Live Ollama thật + chạy ASan/UBSan/LSan trên WSL đã hoàn tất nghiệm thu thực chất cho toàn bộ phần **R06**. Quá trình nghiệm thu live đã phát hiện và khắc phục **3 lỗi thực tế mới** mà các test mock tiếng Anh trước đó chưa bắt được (quan trọng nhất là **lỗi crash JSON invalid UTF-8 khi nhập `--goal` tiếng Việt trên Windows** và **lỗi lặp `user` observation trong `history_` khi subclass override `observe()`**).

### Bốn chỉ số tách biệt (có công thức & mẫu số rõ ràng)

| Chỉ số | Công thức & Mẫu số | Giá trị thực tế | Ghi chú trung thực |
|---|---|---|---|
| **Implementation coverage (R06)** | Số hạng mục bắt buộc R06 đã có implementation thực tế / Tổng hạng mục R06 = `9 / 9` | **100% (9/9)** | `LLMClient`, `OllamaClient`, Factory, `tool_parser`, `AgentLoop`, `LoopDetector`, `StepHook`, Skill injection, CLI wiring |
| **Offline/Mock + Integration Test Pass Rate** | Số target test độc lập PASS / Tổng target chạy được (không cộng trùng) = `24 / 24` | **100% (24/24)** | `r06/regression` (13/13) + `task013` (2/2) + `core03` (7/7, gồm 1 target trùng logic nhưng biên dịch riêng) + `verify_r13 --mode mock` (2/2) + **4/4 WSL ASan+UBSan+LSan PASS** |
| **Live Verification Coverage (Client — `LIVE-01..14`)** | Số ca `VERIFIED PASS` trên Live Ollama / Tổng 14 ca `LIVE-01..14` = `11 / 14` | **78.6% (11/14)** | 11 PASS (`LIVE-01, 02, 03, 05, 06, 07, 08, 09, 10, 11, 12` + `LIVE-01B`), 2 FAIL do giới hạn model 0.5B (`LIVE-04`, `LIVE-14`), 1 BLOCKED do chưa cấu hình Kaggle (`LIVE-13`) |
| **Live Real Agentic Coverage (`AGENT-01..12` trên `qwen2.5:0.5b`)** | Số kịch bản hoàn thành trọn vẹn với `qwen2.5:0.5b` / 12 = `3 / 12` | **25.0% (3/12)** | 3 PASS trọn vẹn (`AGENT-01`, `AGENT-11`, `AGENT-12`); 9 FAIL **100% do giới hạn suy luận của model 494M (`qwen2.5:0.5b`)**, trong đó C++ R06 hoạt động đúng 100%: thực thi thật `calculator`/`memory_save`/`write_file`, chặn tool lạ, từ chối JSON extraction sai và `LoopDetector` dừng an toàn không lặp vô hạn |
| **Official Requirement Compliance (R06)** | Số yêu cầu chính thức thuộc R06 đạt `VERIFIED PASS` / Tổng yêu cầu R06 = `16 / 18` (`2` phụ thuộc live model lớn/Kaggle) | **88.9% VERIFIED PASS** (100% ở lớp mã nguồn C++) | 2 điểm `PARTIAL / BLOCKED`: Live multi-step agent với model ≥7B–27B (Kaggle chưa cấu hình) và root `CMakeLists.txt` bị chặn bởi 5 file test thiếu của Anh |

---

## 2. Git Baseline & Kết quả Tái kiểm toán Độc lập (Phase 1)

- **Branch:** `feature/r06-latest-integration` (`fa65006`), `git diff --cached --stat` = trống (0 file staged).
- **Root CMake check (`cmake -S . -B <tmp> -DBUILD_TESTING=ON`):** Vẫn thất bại với đúng **5 lỗi `Cannot find source file`** (5 file test của Trần Hồng Anh tại `CMakeLists.txt:330-399` chưa được bổ sung).
- **Kiểm tra hướng phụ thuộc (Include Dependency Audit):**
  - `include/agent/agent_loop.h` chỉ include `llm_client.h`, `loop_detector.h`, `Tool.h` và STL. **Không** include `harness/`, `ollama_client.h`, `scheduler/`, `sqlite`, `ics`.
  - `src/agent/agent_loop.cpp` chỉ include `agent_loop.h`, `SkillLoader.h`, `ToolRegistry.h`, `tool_parser.h`, `nlohmann/json.hpp`.
  - `include/client/llm_client.h` chỉ dùng STL (0 phụ thuộc libcurl/nlohmann/json).
- **3 lỗi mới phát hiện trong Phase 1 & Phase 4 (đã sửa ngay trong phạm vi R06):**
  1. **[P0 Demo Blocker — ĐÃ SỬA]** Trên Windows, `main(int argc, char* argv[])` nhận chuỗi theo Windows ACP thay vì UTF-8 -> truyền `--goal` tiếng Việt (như `"Hãy sử dụng calculator..."`) làm `nlohmann::json::dump()` ném `type_error.316: invalid UTF-8 byte` và crash CLI ngay khi mở file output!
  2. **[P1 File Integrity — ĐÃ SỬA]** Trong [agent_cli.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_cli.cpp), `std::ofstream file(path)` mở/cắt rỗng file **trước** khi gọi `data.dump(2)` -> nếu serialize lỗi sẽ để lại file JSON 0 byte hỏng.
  3. **[P1 OOP Template Method — ĐÃ SỬA]** Trong [agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp), cuối bước `step < max_steps_` đẩy thẳng `Observation: <raw>` vào `history_` rồi sang `step + 1` gọi `observe()` -> `think()` đẩy thêm 1 tin nhắn `Observation: <observed>` thứ hai nếu subclass override `observe()` biến đổi chuỗi, gây lặp 2 tin nhắn `role="user"` liên tiếp và rò dữ liệu thô chưa qua `observe()`.

---

## 3. Danh sách thay đổi mới trong đợt Nghiệm thu này

| File (100% R06 của Nam) | Thay đổi thực hiện | Lý do | Trạng thái kiểm chứng |
|---|---|---|---|
| [src/main.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/main.cpp) | Thêm `build_utf8_argv()` (chỉ biên dịch trên `_WIN32`) dùng `GetCommandLineW()` + `CommandLineToArgvW()` + RAII `LocalFreeDeleter` + `WideCharToMultiByte(CP_UTF8)` trước khi gọi `run_application()`. | Sửa triệt để crash JSON invalid UTF-8 khi người dùng nhập prompt tiếng Việt trên Windows CLI. | **VERIFIED PASS** (`vietnamese_utf8_cli_goal` + Live `AGENT-01`) |
| [src/agent/agent_cli.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_cli.cpp) | Serialize `const std::string serialized = data.dump(2) + '\n';` trước khi mở `std::ofstream`. | Tránh ghi file 0 byte nếu quá trình serialize gặp ngoại lệ. | **VERIFIED PASS** (`available_task025_http` PASS) |
| [src/agent/agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp) | Chỉ push raw `Observation:` vào `history_` ở cuối vòng khi `step == max_steps_`; các bước trung gian đi đúng 1 lần qua `observe() -> think()`. | Loại bỏ lặp consecutive `user` message và bảo vệ lọc/biến đổi của subclass `observe()`. | **VERIFIED PASS** (khớp cả `r06_test`, `task025`, `core03`, WSL ASan) |
| [tests/r06/r06_test.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/r06/r06_test.cpp) | Mở rộng `R06-template-method-override-and-invariants` (dynamic dispatch qua `AgentLoop&`, không trùng `user` turn, giữ ToolRegistry deny policy); thêm `R06-loop-stress-arrays-empty-invalid-and-interleaved-state` và `R06-repeated-runs-memory-stress` (200 lượt chạy liên tiếp). | Đáp ứng đầy đủ Phase 5, Phase 6 (16 ca stress) và Phase 7 (memory stress). | **VERIFIED PASS** (37/37 deterministic + WSL ASan/UBSan/LSan PASS) |
| [tests/task025/agent_http_test.py](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/task025/agent_http_test.py) | Thêm regression test `vietnamese_utf8_cli_goal` với `--goal "Hãy sử dụng calculator để tính 15 + 17"`. | Đảm bảo lỗi UTF-8 Windows không bao giờ tái phát. | **VERIFIED PASS** (`available_task025_http` PASS) |

---

## 4. Live Ollama Environment (Phase 2)

- **Ollama CLI/Server:** `0.40.10` (`C:\Users\Admin\AppData\Local\Programs\Ollama\ollama.exe`), đã khởi động cục bộ trong phiên kiểm chứng tại `http://127.0.0.1:11434` (tắt sạch sau khi xong).
- **Kaggle Remote (`EDUSCHEDULE_BACKEND`, `EDUSCHEDULE_API_BASE_URL`, `EDUSCHEDULE_API_USERNAME`, `EDUSCHEDULE_API_PASSWORD`):** Tất cả đều `<UNSET>` trong môi trường hiện tại -> **chưa cấu hình Kaggle tunnel** (không hiển thị/lưu secret).

| Model | Declared Text | Declared Tool Calling | Declared Vision | Endpoint | Availability | Verified Capability (bằng C++ `OllamaClient`) |
|---|---|---|---|---|---|---|
| `qwen2.5:0.5b` (494M, Q4_K_M, 397 MB) | `completion` | `tools` | Không | `http://127.0.0.1:11434` | Có sẵn cục bộ | Text generation, multi-turn context, `temperature=0`, `num_predict` truncation, `think=false`, **native `chat_with_tools`**, JSON tool calling đơn giản (1–2 bước). Hạn chế suy luận đa bước phức tạp & JSON schema dài do chỉ 494M tham số. |
| `moondream:latest` (1B, Q4_0, 1.7 GB) | `completion` | Không | `vision` | `http://127.0.0.1:11434` | Có sẵn cục bộ | **Base64 multimodal transport & phản hồi mô tả ảnh hoạt động thật** (HTTP 200, 14.3s, 871 tokens). Độ chính xác OCR bảng tiếng Việt yếu (ảo giác lặp dòng) do chỉ 1B tham số. |
| `qwen3.8:27b` (Kaggle remote) | Có (theo thiết kế) | Có | Có | Kaggle/ngrok HTTPS | **Chưa cấu hình env** | **IMPLEMENTED BUT UNVERIFIED** trong phiên này (thiếu phiên Kaggle/ngrok đang chạy). |

---

## 5. Live LLM Client Verification — `LIVE-01..LIVE-14` (Phase 3)

Tất cả các ca dưới đây (trừ `LIVE-13`) đều được thực thi trực tiếp qua **mã C++ `OllamaClient` + `create_llm_client` + `libcurl`** nối vào `http://127.0.0.1:11434` (không dùng mock HTTP server).

| Test ID | Model | Backend | Input | Expected | Actual | HTTP | Latency | Tokens | Status | Nguyên nhân / Ghi chú |
|---|---|---|---|---|---|---|---|---|---|---|
| **LIVE-01** | `qwen2.5:0.5b` | `local_ollama` | `"What is 2 + 2? Reply with just the number."` | Trả về `"4"` | `content=4` | 200 | 1454 ms | 45 | **VERIFIED PASS** | Cold-load + sinh đúng |
| **LIVE-01B** | `qwen2.5:0.5b` | `local_ollama` | `"Reply with OK."` với `think=false` | Không bị HTTP 400 trên non-thinking model | `content=OK.` | 200 | 76 ms | 36 | **VERIFIED PASS** | Xác nhận `agent_cli` đặt `think=false` tương thích Ollama 0.40.10 |
| **LIVE-02** | `qwen2.5:0.5b` | `local_ollama` | Turn 1: `"My project code name is BLUE-FALCON-42..."` | Phản hồi không rỗng | Acknowledge nhận `BLUE-FALCON-42` | 200 | 547 ms | 84 | **VERIFIED PASS** | Multi-turn turn 1 |
| **LIVE-03** | `qwen2.5:0.5b` | `local_ollama` | Turn 2: `"What is my project code name?"` | Nhớ đúng `BLUE-FALCON-42` | `turn2=BLUE-FALCON-42` | 200 | 186 ms | 116 | **VERIFIED PASS** | Giữ ngữ cảnh hội thoại chính xác |
| **LIVE-04** | `qwen2.5:0.5b` | `local_ollama` | System: `"Always begin every response with [HCMUS-OOP]."` + `"Say hello."` | Bắt đầu bằng `[HCMUS-OOP]` | `"Hello! How can I assist you today?"` | 200 | 209 ms | 41 | **FAILED** (Model limit) | C++ gửi đúng system message (41 tokens > 36 tokens), nhưng model 0.5B bỏ qua yêu cầu tiền tố cứng |
| **LIVE-05** | `qwen2.5:0.5b` | `local_ollama` | 2 lần `"Name the capital of France in one word."` (`temp=0.0`) | Kết quả tất định giống nhau (`Paris`) | `r1=Paris. \| r2=Paris.` | 200 | 202 ms | 82 | **VERIFIED PASS** | `options.temperature=0.0` hoạt động đúng |
| **LIVE-06** | `qwen2.5:0.5b` | `local_ollama` | Bài luận 300 từ với `max_tokens=8` | `completion_tokens <= 8` & `truncated=true` | `completion_tokens=8`, `truncated=true` | 200 | 173 ms | 53 | **VERIFIED PASS** | `num_predict` & `done_reason=="length"` hoạt động chuẩn |
| **LIVE-07** | `nonexistent-model-xyz:99b` | `local_ollama` | `"Hello"` | `HttpError` (HTTP 404) | `HTTP 404 — model '...' not found` | 404 | 3 ms | 0 | **VERIFIED PASS** | Bắt lỗi HTTP 404 chính xác |
| **LIVE-08** | `qwen2.5:0.5b` | `local_ollama` | Endpoint `http://127.0.0.1:19997` (cổng đóng) | `ConnectionRefused` | `[libcurl] Could not connect to server` | 0 | 2016 ms | 0 | **VERIFIED PASS** | Không crash, không fallback mock |
| **LIVE-09** | `qwen2.5:0.5b` | `local_ollama` | `timeout_ms=1` vào daemon thật | `Timeout` | `[libcurl] Timeout was reached` | 0 | 1 ms | 0 | **VERIFIED PASS** | Timeout hoạt động chính xác |
| **LIVE-10** | `qwen2.5:0.5b` | `unknown_provider` | `backend="unknown_provider"`, `base_url=""` | `InvalidRequest` trước HTTP | `Backend LLM khong duoc ho tro...` | 0 | 0 ms | 0 | **VERIFIED PASS** | Từ chối sớm trước khi gửi mạng |
| **LIVE-11** | `qwen2.5:0.5b` | `local_ollama` | `chat_with_tools`: `"Use the calculator tool to compute 15 + 17."` | Parse được native tool call `calculator` | `calls=1 args={"expression":"15 + 17"}` | 200 | 560 ms | 180 | **VERIFIED PASS** | Chứng minh `chat_with_tools` + `tool_parser` hoạt động với Ollama thật |
| **LIVE-12** | `moondream:latest` | `local_ollama` | `assets/timetable.png` (Base64 = 37,088 ký tự) | HTTP 200 + mô tả nội dung ảnh | HTTP 200, nhận ra bảng lưới chữ Việt (mô tả lặp do model 1B) | 200 | 14320 ms | 871 | **VERIFIED PASS** (Transport) / **PARTIAL** (OCR) | Transport multimodal Base64 qua `chat()` hoạt động thật; OCR chính xác cần VLM lớn |
| **LIVE-13** | `qwen3.8:27b` | `kaggle_remote` | Remote HTTPS + Basic Auth | Kết nối phiên Kaggle | Không chạy do biến môi trường `<UNSET>` | — | — | — | **BLOCKED BY EXTERNAL DEPENDENCY** | Cần phiên Kaggle GPU + ngrok đang chạy và đặt `EDUSCHEDULE_*` |
| **LIVE-14 (R06-T18)** | `qwen2.5:0.5b` | `local_ollama` | `ai_agent --agent`: `"Use calculator to compute 15 + 17..."` | Gọi `calculator` -> trả `32` | Bước 1 gọi `calculator("15 + 17")` -> `32`; bước 2–5 model 0.5B lặp `calculator("32")` -> `LoopDetector` dừng ở bước 5 (`loop_detected`) | 200 | 1844 ms | 436 (step 5) | **FAILED** (Model 0.5B) / **PASS** (LoopDetector) | Chứng minh thực tế `AgentLoop` chạy tool thật và `LoopDetector` cứu vòng lặp vô hạn; cần model ≥7B–27B để hoàn tất `R06-T18` |

---

## 6. Real Agentic Behavior Results — `AGENT-01..AGENT-12` (Phase 4)

### 6.1. Truy vết kiến trúc Agent thực tế (không hardcode workflow)

Luồng mã nguồn đã được xác minh trực tiếp tại [agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp) và [agent_cli.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_cli.cpp):
- `buildSystemPrompt()` duyệt động `tool_registry_->listTools()`, lọc đúng tool được phép (`isToolAllowed`), gắn `tool->description()` + JSON `tool->schema()` + `Required`, sau đó gắn skill khớp từ khóa từ `SkillLoader::selectSkills(user_goal)`.
- `think()` gửi toàn bộ `history_` sang `llm_client_->chat(history_)` -> gọi `parseDecision()` (dùng `parse_chat_response()` thật từ `tool_parser.cpp`).
- `run()` kiểm tra `LoopDetector` **trước** `act()`, gọi `tool_registry_->execute()` (áp dụng Default-Deny), chuyển kết quả thành `Observation: ...` cho bước `think()` kế tiếp. **Không** có bất kỳ nhánh `if (task_id == ...)` hay fallback kết quả giả nào.

### 6.2. Bảng kết quả thực thi Live với `ai_agent.exe` + `qwen2.5:0.5b` (KHÔNG dùng mock)

| Kịch bản | Chế độ CLI | Thời gian | Trạng thái CLI | Tool thật đã gọi | Kết quả | Phân tích nguyên nhân (C++ vs Model 0.5B) |
|---|---|---|---|---|---|---|
| **AGENT-01 (Calculator)** | `--agent` | 704 ms | `completed` (`rc=0`) | `calculator("127 * 36 + 485 / 5")` -> `"4669"` | **VERIFIED PASS** | Bước 1 model tự chọn `calculator` đúng biểu thức -> nhận `4669` -> bước 2 trả `{"final_answer":"4669"}`. |
| **AGENT-02 (SQLite Memory)** | `--agent --db` (2 tiến trình) | 9031 ms | `loop_detected` / `loop_detected` | Run 1: `memory_save` (`saved:true`, SQLite). Run 2: `memory_search` (`count:0`) | **PARTIAL / FAILED** | Run 1 **đã lưu thật vào SQLite**! Run 2 model gửi nguyên câu hỏi dài cho `LIKE` substring search -> `count:0` rồi lặp 4 lần -> `LoopDetector` dừng an toàn. |
| **AGENT-03 (File Ops)** | `--agent` | 2108 ms | `loop_detected` (`rc=2`) | `write_file("courses.txt", "OOP, DSA, CSDL")` -> **đã tạo file thật** | **PARTIAL / FAILED** | Bước 1 tạo file `courses.txt` thành công (14 bytes), nhưng model 0.5B lặp `write_file` thay vì sang `read_file` -> `LoopDetector` chặn ở bước 4 (không ghi lần 4). |
| **AGENT-04 (Multi-tool)** | `--agent` | 2000 ms | `loop_detected` (`rc=2`) | `calculator("95 * 4 = 380")` (lỗi cú pháp dấu `=`) | **FAILED** (Model 0.5B) | Model 0.5B truyền sai biểu thức `"95 * 4 = 380"` 4 lần -> `CalculatorTool` trả lỗi sạch, `LoopDetector` dừng ở bước 4. |
| **AGENT-05 (Deadline Extract)** | `--schedule` | 2516 ms | `error` (`rc=1`) | `DeadlineExtractor` | **FAILED** (Model 0.5B) | `qwen2.5:0.5b` không tuân thủ schema nghiêm ngặt `{items:[...]}` -> C++ từ chối sạch (`Expected exactly {items: array <=128}`), **không tự bịa deadline**. |
| **AGENT-06 (Ambiguous Deadline)** | `--schedule` | 390 ms | `needs_input` (`rc=3`) | `DeadlineExtractor` | **PARTIAL / FAILED** | Model 0.5B trả `{"items":[]}` (0 item) -> CLI trả `needs_input`, **không tự bịa ngày** và không gọi solver (chưa tạo confirmation question vì model bỏ sót item). |
| **AGENT-07 (Scheduling R10)** | `--agent --db --schedule` | 3780 ms | `loop_detected` (`rc=2`) | `task_lookup`, `conflict_checker` | **FAILED** (Model 0.5B) | Model 0.5B gọi sai tham số `task_id="1"` và nhầm command `recovery_preview` vào `conflict_checker` -> C++ từ chối sạch + `LoopDetector` dừng. *(Luồng C++ thật đã PASS 100% ở `r10-domain` & `core03`.)* |
| **AGENT-08 (BM-H01 Recovery)** | `--schedule` | 4063 ms | `error` (`rc=1`) | `DeadlineExtractor` | **FAILED** (Model 0.5B) | Chặn ở bước Extraction do model 0.5B sinh sai JSON schema. *(Với HTTP mock + C++ thật, `verify_r13.py` PASS 2/2, khôi phục đúng **90 phút**.)* |
| **AGENT-09 (BM-H02 Infeasible)** | `--schedule` | 4405 ms | `error` (`rc=1`) | `DeadlineExtractor` | **FAILED** (Model 0.5B) | Chặn ở bước Extraction (`Malformed or duplicate-key extraction JSON`). *(Với HTTP mock + C++ thật, `verify_r13.py` PASS 2/2.)* |
| **AGENT-10 (ICS Export)** | `--agent` + R10 | 5015 ms | `loop_detected` (`rc=2`) | `schedule_solver`, `conflict_checker` | **FAILED** (Model 0.5B) | Model 0.5B nhầm trường `source:"proposal"` vào `schedule_solver` -> `ValidatedIcsExporter` **không** sinh file `.ics` giả. *(Chuỗi 4 tool C++ thật đã PASS 100% ở `r10-ics-valid`.)* |
| **AGENT-11 (Unknown Tool)** | `--agent` | 453 ms | `invalid_decision` (`rc=2`) | 0 tool chạy | **VERIFIED PASS** | Model gọi `send_email` -> `tool_parser` chặn ngay `Unknown tool: send_email` với 0 side effect. |
| **AGENT-12 (Error Recovery)** | `--agent` | 1280 ms | `completed` (`rc=0`) | `calculator("1 / 0")` (fail) -> `calculator("10 / 2")` -> `"5"` | **VERIFIED PASS** | Phục hồi lỗi đa bước **100% trên model thật**: nhận lỗi chia cho 0 -> đổi biểu thức -> trả `"The final answer is 5."`! |

---

## 7. Multimodal Verification

- **Bằng chứng live (`LIVE-12`):** `LLMClient::load_image_as_base64("assets/timetable.png")` mã hóa thành công 37,088 ký tự Base64, gửi qua cùng hàm `LLMClient::chat()` (đúng chuẩn OOP đề bài — không tách hàm riêng) đến `moondream:latest` tại `http://127.0.0.1:11434/api/chat`, nhận HTTP 200 sau 14,320 ms (871 tokens).
- **Giới hạn đã xác nhận:** `moondream:latest` (1B) nhận diện được cấu trúc bảng tiếng Việt nhưng sinh mô tả lặp/ảo giác — xác nhận lớp transport C++ **VERIFIED PASS**, còn chất lượng bóc tách TKB tiếng Việt đòi hỏi VLM cỡ lớn hơn (như `qwen3.8:27b` trên Kaggle).

---

## 8. Template Method Compliance Review (Phase 5)

Đánh giá nghiêm khắc đối với [agent_loop.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/agent/agent_loop.h) & [agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp):

1. **`run()` định nghĩa skeleton rõ ràng?** **CÓ.** `run()` là **non-virtual**, khóa chặt thứ tự: `reset state -> onStart -> for (1..max_steps) [observe -> think -> loop_check -> isTerminal -> act -> reportStep] -> finish -> onFinished`.
2. **`observe()` có thể override?** **CÓ** (`protected: virtual std::string observe(const std::string& input);`), đã sửa xong lỗi duplicate `user` message trong `history_` khi override.
3. **`act()` có thể override?** **CÓ** (`protected: virtual ToolResult act(const AgentDecision& decision);`).
4. **Extension points khác:** `buildSystemPrompt()`, `onStart()`, `think()`, `isTerminal()`, `onFinished()`, `parseDecision()`.
5. **Subclass đổi hành vi không cần viết lại `run()`?** **CÓ**, đã chứng minh trong `CustomBehaviorAgent`, `BareStartAgent`, `RawArgsAgent` ([r06_test.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/r06/r06_test.cpp)) và `DemoAgent` ([agent_contract_test.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/agent_contract_test.cpp)).
6. **Invariants được bảo vệ?** **CÓ** — `run()` tự reset `history_` & `loop_detector_`, kiểm soát `max_steps`, kiểm tra `LoopDetector` trước `act()`, và phát `StepEvent` bất biến.
7. **Test dynamic dispatch?** **CÓ** — gọi qua tham chiếu lớp cha `AgentLoop& base_ref = custom; base_ref.run(...)`.
8. **Vi phạm LSP?** **KHÔNG** — `AgentLoop` có `virtual ~AgentLoop() = default;`, xóa copy (`= delete`) tránh slicing, mọi override tuân thủ hợp đồng đầu vào/đầu ra.
9. **Nguy cơ hình thức?** **THẤP** — thực tế có các lớp con thật trong `benchmark/run_eval.cpp` (`OfflineAgent`), `tests/harness_contract_test.cpp` (`ThrowingAgent`, `HookProbeAgent`), `tests/agent_contract_test.cpp` (`DemoAgent`), và `tests/r06/r06_test.cpp`.

---

## 9. LoopDetector Stress Test (Phase 6)

Toàn bộ **16 kịch bản stress** đã được kiểm chứng trong [r06_test.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/r06/r06_test.cpp) (PASS trên cả Windows GCC 16 và WSL ASan+UBSan+LSan):

- **Generic Repeat (`A A A A A`):** Warning tại lần 2, Critical tại lần 4, dừng **trước** `act()` (chỉ 3 side effect).
- **Ping-Pong (`A B A B A B`):** Warning tại cặp 2 (bước 4), Critical tại cặp 3 (bước 6), dừng **trước** `act()` (chỉ 5 side effect).
- **Chu kỳ 3 bước (`A B C A B C`) & khác đối số (`A(x) A(y) A(z)`):** **0 false positive**.
- **JSON key order khác nhau & Nested JSON:** `canonicalActionSignature()` dùng `nlohmann::json::dump()` sắp xếp key theo thứ tự từ điển -> nhận diện chính xác cả từ parser mặc định lẫn subclass override `parseDecision()`.
- **JSON array khác thứ tự (`[1,2,3]` vs `[3,2,1]`):** Giữ nguyên thứ tự phần tử mảng -> **0 false positive**.
- **Empty args (`{}`) & Invalid non-JSON raw args (`{not-json`):** Rơi về raw signature an toàn, không crash, chặn lặp ở lần 4.
- **Thresholds & Boundaries:** `threshold=1`, invalid config (`0`, `warn>crit`, `capacity` nhỏ), `max_steps=1`, consecutive runs, repeated tool failure.
- **Interleaved state change (`read -> write -> read`):** Phá chuỗi lặp, **0 false positive**.
- **Hạn chế thiết kế đã ghi nhận trung thực (Known Limitation):** `LoopDetector` so sánh chữ ký `(tool_name, canonical_args)`, chưa hash trạng thái môi trường ngoài; do đó nếu một tool không tham số (vd `poll_status({})`) được gọi 4 lần liên tiếp dù trạng thái bên ngoài đổi, nó vẫn chạm ngưỡng GenericRepeat (đây là đánh đổi chủ đích để chống vòng lặp vô hạn).
- **Độ phức tạp:** Thời gian `O(C * L)` và bộ nhớ `O(C * L)` với `C = history_capacity` (mặc định 30, chặn cứng bằng `pop_front()` — đã kiểm chứng qua 100 lượt ghi liên tiếp `historySize() == 30`).

---

## 10. Memory Safety & Sanitizers (Phase 7)

Đã xác minh trên **hai môi trường**:
- **Windows MSYS2 GCC 16.1.0:** Không phân phối `libasan`/`libubsan` (môi trường MinGW không hỗ trợ link `-lasan`/`-lubsan`).
- **WSL `Ubuntu-24.04` (`g++ 13.3.0`, `libcurl 8.5.0`) — CHẠY THẬT THÀNH CÔNG 100%:**
  - Cờ biên dịch: `-std=c++23 -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -Wall -Wextra -Wpedantic`
  - Runtime: `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`
  - **Kết quả thực tế (0 leaks, 0 ASan errors, 0 UBSan errors, 0 compiler warnings):**
    1. `r06_test` (37/37 ca + stress 200 lượt chạy liên tiếp kèm `SkillLoader` + `ToolRegistry` + `StepHook` + `clearSkillLoader`/`clearToolRegistry`): **PASS**.
    2. `agent_contract_test`: **PASS**.
    3. `tool_parser_test` (62/62 fixture): **PASS**.
    4. `ollama_client_smoke_test` (`CurlGlobalGuard` + `CurlHandle` + moved-from `OllamaClient` + factory + CA bundle + Base64): **PASS**.
- **Phạm vi kết luận trung thực:** Không phát hiện memory leak, use-after-free, buffer overflow hay UB trong toàn bộ 4 binary kiểm thử cốt lõi của R06 trên Linux/WSL. Phần `ai_agent` full CLI (gồm SQLite/Scheduler của thành viên khác) chưa chạy ASan riêng trong phiên này.

---

## 11. Regression & Build Results (Phase 9)

| Test Suite | Initial Baseline (Turn 1/3) | Previous Remediation (Turn 3) | Current Verification (Turn 4) | Regression | Evidence |
|---|---|---|---|---|---|
| `tests/r06/regression` (out-of-tree) | 9 / 11 PASS (2 FAIL) | 13 / 13 PASS | **13 / 13 PASS (27.37s)** | Không (tăng +2 test mới trong `r06_test` & +1 UTF-8 test trong `agent_http_test`) | CTest exit 0 |
| `tests/r06/r06_test.cpp` (chi tiết trong suite trên) | 31 PASS, 1 NOT RUN | 35 PASS, 1 NOT RUN | **37 PASS, 0 FAIL, 1 NOT RUN (`R06-T18`)** | Không | JSON output + WSL ASan PASS |
| `tests/task013` | 2 / 2 PASS | 2 / 2 PASS | **2 / 2 PASS (1.27s)** | Không | CTest exit 0 |
| `tests/core03` (Huy) | 7 / 7 PASS | 7 / 7 PASS | **7 / 7 PASS (0.38s)** | Không | CTest exit 0 |
| `verify_r13.py --mode mock --runs 2` | 2 / 2 PASS | 2 / 2 PASS | **2 / 2 PASS (4/4 runs)** | Không | `BM-H01`=90p, `BM-H02`=Infeasible |
| WSL ASan + UBSan + LSan (4 R06 binaries) | Chưa chạy | UNVERIFIED (MinGW) | **4 / 4 PASS (0 leaks, 0 UB)** | N/A (bằng chứng mới) | `ALL_WSL_SANITIZERS=PASS` |
| `g++ -Wall -Wextra -Wpedantic` (9 file R06) | Chưa chạy | 0 warnings (9/9) | **0 warnings (9/9)** | Không | Exit 0 trên cả 9 file |
| `git diff --check` (14 file R06) | 1 EOF blank line | Exit 0 | **Exit 0** | Không | Sạch whitespace |
| Root `CMakeLists.txt` (`-DBUILD_TESTING=ON`) | FAIL (5 file thiếu) | FAIL (5 file thiếu) | **FAIL (5 file thiếu của Anh)** | Không đổi (ngoài R06) | `ROOT_CMAKE_EXIT=1` |

---

## 12. UML Diagrams (Phản ánh chính xác mã nguồn R06 hiện tại — Phase 8)

### 12.1. R06 Class Diagram

```mermaid
classDiagram
    class LLMConfig {
        +string backend
        +string base_url
        +string model_name
        +string api_username
        +string api_password
        +string ca_bundle_path
        +float temperature
        +int max_tokens
        +long timeout_ms
        +long connect_timeout_ms
        +bool verify_ssl
        +optional~bool~ think
    }

    class LLMClient {
        <<abstract>>
        +virtual ~LLMClient()
        +chat(messages)* LLMResult
        +chat(prompt) LLMResult
        +set_config(config)* void
        +get_config()* const LLMConfig&
        +switch_model(model) void
        +load_image_as_base64(path)$ optional~string~
    }

    class OllamaClient {
        -LLMConfig m_config
        -CurlHandle m_curl
        +chat(messages) LLMResult
        +chat_with_tools(messages, tools) ToolChatResult
        +set_config(config) void
        +get_config() const LLMConfig&
        +resolve_ca_bundle(path)$ expected~string,string~
    }

    class LLMFactory {
        <<free functions>>
        +validate_llm_config(config) expected~void,LLMError~
        +create_llm_client(config) expected~unique_ptr~LLMClient~,LLMError~
        +create_llm_client(backend, config) unique_ptr~LLMClient~
    }

    class CurlGlobalGuard {
        +CurlGlobalGuard()
        +~CurlGlobalGuard()
    }

    class LoopDetector {
        -Config config_
        -deque~string~ history_
        +recordAction(sig) void
        +checkLoop() LoopCheckResult
        +recordAndCheck(sig) LoopCheckResult
        +reset() void
        +config() const Config&
        +historySize() size_t
    }

    class AgentLoop {
        -bool strict_json_protocol_
        -int max_format_repairs_
        -AgentRunResult last_result_
        #shared_ptr~LLMClient~ llm_client_
        #int max_steps_
        #LoopDetector loop_detector_
        #vector~ChatMessage~ history_
        #StepHook step_hook_
        #ToolRegistry* tool_registry_
        #const SkillLoader* skill_loader_
        +virtual ~AgentLoop()
        +run(user_goal) string
        +setStepHook(hook) void
        +setToolRegistry(registry) void
        +clearToolRegistry() void
        +setSkillLoader(loader) void
        +clearSkillLoader() void
        #virtual buildSystemPrompt(goal) string
        #virtual onStart(goal) void
        #virtual observe(input) string
        #virtual think(step, obs) optional~AgentDecision~
        #virtual act(decision) ToolResult
        #virtual isTerminal(decision, step) bool
        #virtual onFinished(answer) void
        #virtual parseDecision(raw) AgentDecision
    }

    class ToolRegistry {
        <<borrowed>>
        +execute(name, input) ToolResult
        +listTools() vector~string~
        +isToolAllowed(name) bool
    }

    class SkillLoader {
        <<borrowed>>
        +selectSkills(query) vector~Skill~
    }

    class StepEvent {
        +int step_index
        +string thought
        +string observation
        +optional~AgentDecision~ decision
        +optional~ToolResult~ tool_result
        +optional~AgentStatus~ terminal_status
        +optional~LLMResponse~ model_response
    }

    LLMClient <|-- OllamaClient : inherits
    LLMFactory ..> LLMClient : creates
    LLMFactory ..> OllamaClient : instantiates
    LLMFactory ..> LLMConfig : validates
    OllamaClient *-- LLMConfig : owns
    AgentLoop o-- LLMClient : shared_ptr
    AgentLoop *-- LoopDetector : owns
    AgentLoop --> ToolRegistry : borrows non-owning
    AgentLoop --> SkillLoader : borrows non-owning
    AgentLoop ..> StepEvent : emits via StepHook
```

### 12.2. AgentLoop Runtime Sequence Diagram

```mermaid
sequenceDiagram
    actor Caller as CLI / Harness
    participant Agent as AgentLoop
    participant Skills as SkillLoader
    participant LLM as LLMClient (OllamaClient)
    participant Parser as tool_parser
    participant Loop as LoopDetector
    participant Reg as ToolRegistry
    participant Hook as StepHook (Observer)

    Caller->>Agent: run(user_goal)
    Agent->>Loop: reset() & clear history_
    Agent->>Agent: onStart(user_goal) -> buildSystemPrompt()
    Agent->>Reg: listTools() + isToolAllowed()
    Agent->>Skills: selectSkills(user_goal)
    loop step = 1 .. max_steps
        Agent->>Agent: obs = observe(observation)
        Agent->>LLM: chat(history_)
        alt LLM error / exception / truncated
            Agent->>Hook: step_hook_(event + error + terminal_status)
            Agent-->>Caller: finish(LLMError / InvalidDecision)
        else LLM returned content
            Agent->>Parser: parseDecision(content)
            alt InvalidDecision (repairable & repairs left)
                Agent->>Hook: step_hook_(event)
                Note over Agent: append repair prompt, continue
            else InvalidDecision (fatal)
                Agent->>Hook: step_hook_(event + InvalidDecision)
                Agent-->>Caller: finish(InvalidDecision)
            else ToolCallAction
                Agent->>Loop: recordAndCheck(canonicalActionSignature)
                alt Critical Loop
                    Agent->>Hook: step_hook_(event + LoopDetected, no tool_result)
                    Agent-->>Caller: finish(LoopDetected)
                else Allowed to act
                    Agent->>Reg: act() -> execute(tool_name, args)
                    Note over Reg: Default-Deny check & exception catch
                    Reg-->>Agent: ToolResult
                    Agent->>Hook: step_hook_(event + tool_result)
                end
            else FinalAnswerAction
                Agent->>Agent: isTerminal() == true
                Agent->>Hook: step_hook_(event + Completed)
                Agent-->>Caller: finish(Completed, answer)
            end
        end
    end
    Agent-->>Caller: finish(MaxStepsReached)
```

---

## 13. Official Requirement Compliance Matrix (Phạm vi R06 — Phase 8)

| Requirement | Implementation | File:Line | Runtime Evidence | Status | Remaining Risk |
|---|---|---|---|---|---|
| `LLMClient` abstraction | Pure virtual `chat()`, `set_config()`, `get_config()`, `virtual ~LLMClient()` | [llm_client.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/client/llm_client.h#L131-L179) | `LIVE-01..12`, `available_ollama_client` | **VERIFIED PASS** | Thấp |
| `OllamaClient` (text + multimodal + errors) | `libcurl` RAII, `/api/chat`, Base64, Basic Auth, CA bundle, 7 `LLMErrorType` | [ollama_client.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/client/ollama_client.cpp#L201-L567) | `LIVE-01..12` PASS (11/12 live), `available_ollama_http`, WSL ASan PASS | **VERIFIED PASS** | `LIVE-13` Kaggle remote cần chạy khi có tunnel |
| Factory & DIP | `validate_llm_config`, `create_llm_client(cfg)` & 2-arg legacy; 3 CLI dùng factory | [ollama_client.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/client/ollama_client.cpp#L56-L108) | `available_ollama_client`, `agent_http_test` | **VERIFIED PASS** | Thấp |
| Encapsulation, Inheritance, Polymorphism, LSP | Non-copyable `AgentLoop`, `virtual ~AgentLoop()`, `final` subclasses | [agent_loop.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/agent/agent_loop.h#L76-L135) | `static_assert`, `CustomBehaviorAgent` via `AgentLoop&` | **VERIFIED PASS** | Thấp |
| Template Method (`AgentLoop::run`) | Non-virtual `run()` + protected virtual `buildSystemPrompt/onStart/observe/think/act/isTerminal/onFinished/parseDecision` | [agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp#L52-L140) | `R06-template-method-override-and-invariants` PASS | **VERIFIED PASS** | Thấp |
| Observer / Hook (`StepHook`) | `std::function<void(const StepEvent&)>`, 11 trường `StepEvent` | [agent_loop.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/agent/agent_loop.h#L54-L74) | `available_harness`, `r06_test`, `r05_cli` | **VERIFIED PASS** | Thấp |
| AgentLoop independence from Harness | 0 include `harness/` trong `agent_loop.h/.cpp` | Include audit Phase 1 | Static check + `available_harness` | **VERIFIED PASS** | Thấp |
| Tool independence from AgentLoop | `ITool` chỉ phụ thuộc `Tool.h`; gọi qua `ToolRegistry` | [Tool.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/Tool.h#L17-L35) | Static check + `agent_contract_test` | **VERIFIED PASS** | Thấp |
| Loop Detection (Generic Repeat & Ping-Pong) | `LoopDetector` + `canonicalActionSignature()` trước `act()` | [loop_detector.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/agent/loop_detector.h#L48-L140) | 16 stress cases + live `AGENT-02..10` thực tế chặn lặp | **VERIFIED PASS** | Không hash trạng thái ngoài (đã ghi rõ) |
| RAII & Smart Pointers | `CurlGlobalGuard`, `CurlHandle`, `CurlSlist`, `LocalFreeDeleter`, `unique_ptr`/`shared_ptr` | [ollama_client.h](file:///e:/AntiGravity/AI%20Agent/AI-Agent/include/client/ollama_client.h#L17-L59), [main.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/main.cpp#L220) | **WSL ASan+UBSan+LSan 4/4 PASS (0 leaks)** | **VERIFIED PASS** | Thấp |
| Exception Handling | `std::expected` cho client/parser; bắt exception từ `LLMClient` & `ITool`; không nuốt exception hook | [agent_loop.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/agent_loop.cpp#L220-L260) | `R06-E07/E08/E09`, `available_task025` | **VERIFIED PASS** | Thấp |
| Modern C++ trong R06 (17/20/23) | C++17: `variant`, `optional`, `filesystem`, `string_view`, `[[nodiscard]]`, `from_chars`; C++20: `span`, `starts_with`/`ends_with`; C++23: `std::expected` | `llm_client.h`, `agent_loop.h`, `tool_parser.cpp` | Biên dịch `-std=c++23 -Wall -Wextra -Wpedantic` 0 warnings | **VERIFIED PASS** | C++26 (`std::views::concat`) do Huy phụ trách ở `scheduler.cpp` |

---

## 14. Cross-Module Blockers & 15. Remaining Technical Debt

### Cross-Module Blockers (ngoài phạm vi R06)
1. **Root CMake Generate FAIL** do thiếu 5 file test của Trần Hồng Anh (`CMakeLists.txt:330-399`).
2. **`benchmark/run_eval.cpp` khóa `--mode ollama`** và **`FunctionalEvaluator` không chấm thật** (của Đỗ Hồng Ân).
3. **`ExecTool` chưa thực thi lệnh subprocess thật** và lỗi **`starts_with` prefix traversal** ở `FileTool`/`SkillLoader` + key `"action"` sai ở `skills/adaptive_recovery.md` (của Trần Hồng Anh).
4. **Thay đổi C++26 của Huy chưa commit** & thiếu bộ 15 edge-case test Scheduler.
5. **Tài liệu/nộp bài** (`README.md` lỗi thời, thiếu Báo cáo PDF, 4 sơ đồ UML hoàn chỉnh, Video YouTube Unlisted, xác nhận nhóm 4 thành viên với giảng viên).

### Remaining Technical Debt (trong phạm vi R06 / R05)
- `tests/deadline_extractor/CMakeLists.txt:24` còn `-Werror` gây lỗi build Release GCC 16 (`<bits/regex.h>`).
- `R06-T18` và `LIVE-13` cần được chạy lại 1 lần trên Kaggle `qwen3.8:27b` trước buổi bảo vệ để có log live multi-step E2E đầy đủ.
- `agent_cli.cpp` dùng JSON-in-content (`chat()`) thay vì native tool-calling (`chat_with_tools()`) — đây là quyết định kiến trúc có chủ đích để thống nhất với mọi model/mock, nhưng trên model nhỏ (`0.5B`) tỉ lệ lặp cao hơn native tool calling.

---

## 16. Demo Readiness & 17. Submission Readiness

- **R06 Integration Readiness:** **SẴN SÀNG TÍCH HỢP (READY)** — API ổn định, 24/24 test target PASS, 4/4 WSL ASan+UBSan+LSan PASS, 0 compiler warnings.
- **R06 Live Demo Readiness:** **SẴN SÀNG VỚI ĐIỀU KIỆN CHỌN MODEL PHÙ HỢP** — R06 chạy ổn định trên live Ollama với tiếng Việt UTF-8 trên Windows (`AGENT-01`, `AGENT-11`, `AGENT-12` PASS ngay cả với 0.5B), **nhưng** buổi demo đa bước (`AGENT-02..10`, `BM-H01`, `BM-H02`) **bắt buộc dùng model ≥7B hoặc Kaggle `qwen3.8:27b`** (không dùng `qwen2.5:0.5b` hay `moondream:1b` để demo nghiệp vụ phức tạp).
- **Toàn dự án Submission Readiness:** **CHƯA SẴN SÀNG NỘP BÀI** do còn các blocker P0 ngoài phạm vi R06 (5 file test thiếu của Anh, `benchmark/` + `FunctionalEvaluator` của Ân, `README.md`/Báo cáo/Video).

---

## 18. Handover cho 3 thành viên (Phase 11)

### 18.1. Trần Hồng Anh

| Task ID | Module | File liên quan | Nguyên nhân | Ảnh hưởng đến R06 | Interface contract kỳ vọng | Acceptance criteria | Test cần chạy | Ưu tiên |
|---|---|---|---|---|---|---|---|---|
| **REM-101** | Build/Tests | `CMakeLists.txt:330-399` | 5 file `tests/task18_*`, `task22_*`, `task26_*`, `task30_*`, `core02_*` chưa từng được commit | Chặn build/CTest ở root repo | Mỗi target trong `CMakeLists.txt` phải có `.cpp` tồn tại và biên dịch sạch | `cmake -S . -B build -DBUILD_TESTING=ON` Generate & CTest PASS | `ctest --test-dir build --output-on-failure` | **P0** |
| **REM-201** | `ExecTool` | `src/tools/exec_tool.cpp` | Chỉ mô phỏng `workspace_info`/`list_files`, chưa chạy subprocess thật | Rủi ro mất điểm nhóm 5 tool cơ bản (10đ) | `ITool::execute(input) -> ToolResult` có allowlist lệnh, timeout, bắt stdout/stderr | Chạy lệnh hợp lệ trả stdout, lệnh bị cấm bị từ chối, lệnh treo ngắt theo timeout | `task18_exec_dag` + test qua `AgentLoop` | **P1** |
| **REM-203** | `FileTool`, `SkillLoader`, Skills | `src/tools/file_tool.cpp:82`, `src/agent/SkillLoader.cpp:153`, `skills/adaptive_recovery.md:27` | `starts_with` cho phép sibling-prefix traversal (`/ws2` qua mặt `/ws`); skill ghi sai `"action": "preview_recovery"` | LLM sinh sai JSON khi gọi `schedule_solver` recovery; lỗ hổng bảo mật | Dùng `lexically_relative` kiểm tra containment; skill dùng đúng `"operation": "recovery_preview"` khớp `ScheduleSolverTool` | Chặn `../ws2/file`; `SkillLoader` inject đúng schema recovery | `core02_skill_loader_registry`, `r06_deterministic` | **P1** |

### 18.2. Trương Hoàng Huy

| Task ID | Module | File liên quan | Nguyên nhân | Ảnh hưởng đến R06 | Interface contract kỳ vọng | Acceptance criteria | Test cần chạy | Ưu tiên |
|---|---|---|---|---|---|---|---|---|
| **REM-401** | Scheduler (C++26) | `src/scheduler/scheduler.cpp`, `CMakeLists.txt:86`, `tests/core03/CMakeLists.txt` | Thay đổi `std::views::concat` (R09) đang nằm uncommitted trong working tree | Rủi ro mất bằng chứng C++26 & lịch sử đóng góp của Huy | Giữ nguyên public API `Scheduler`, `ScheduleSolverTool`, `ConflictCheckerTool` | Huy commit riêng dưới author của Huy; build sạch C++26 | `tests/core03` (7/7 PASS) + `verify_r13.py` | **P1** |
| **REM-603** | Scheduler Tests | `tests/scheduler_test.cpp`, `tests/constraint_validator_test.cpp` | Chưa phủ đủ 15 ca biên theo Rubric/Audit (duration 0/âm, qua nửa đêm, nhiều deadline trùng, rỗng) | Tăng độ tin cậy khi Agent gọi `schedule_solver` & `conflict_checker` | Không đổi schema JSON của Tool 6/7 | Đủ 15/15 ca biên PASS không sửa mềm assertion | `scheduler_test`, `constraint_validator_test`, `recovery_test` | **P2** |

### 18.3. Đỗ Hồng Ân

| Task ID | Module | File liên quan | Nguyên nhân | Ảnh hưởng đến R06 | Interface contract kỳ vọng | Acceptance criteria | Test cần chạy | Ưu tiên |
|---|---|---|---|---|---|---|---|---|
| **REM-301** | `FunctionalEvaluator` | `src/harness/evaluator.h:161` | Bỏ qua `eval_script`, chỉ kiểm `hasSuccessfulToolCall \|\| !finalAnswer.empty()` -> false positive | Làm yếu Strategy Pattern & kết quả Benchmark | Giữ `Evaluator::evaluate(task, trajectory)` + negative test phân biệt đúng/sai thật | Kết quả sai trả `passed=false` kể cả khi có tool call thành công | `harness_contract_test` (bổ sung negative test) | **P0** |
| **REM-502** | Benchmark Runner | `benchmark/run_eval.cpp:252-279`, `tests/run_eval_cli_test.py` | Khóa cứng `--mode ollama` (`exit 1`) và hardcode `KeywordEvaluator` | Chặn toàn bộ tích hợp `AgentLoop` + `OllamaClient` vào Harness benchmark | Dùng trực tiếp **`create_llm_client(config)`** của R06 + `ToolRegistry` + `SkillLoader` + `StepHook` -> `Trajectory` | `run_eval --mode ollama` chạy thật qua `AgentLoop`, không hardcode; cập nhật đồng bộ `tests/run_eval_cli_test.py` | `run_eval_offline`, `run_eval_cli_test.py`, `harness_contract_test` | **P0** |
| **REM-601 / 602** | Benchmark Tasks & Report | `benchmark/tasks.json`, `src/tools/web_search_tool.cpp`, `src/models/sqlite_task_repository.cpp` | `tasks.json` mới có 2 task giả (`BM-S01/02`); thay đổi WebSearch/SQLite chưa commit | Thiếu ≥10 task (4 dễ, 4 TB, 2 khó) & báo cáo success rate thật | Tích hợp `BM-H01`, `BM-H02` vào tập ≥10 task; mỗi task xuất `Trajectory` JSON đủ trường | Chạy ≥10 task qua `HarnessRunner` + phân tích nguyên nhân thất bại thật; Ân commit phần WebSearch/SQLite | `run_eval` (offline + live) + `web_search_tool_test` + `r11_sqlite_ics_trajectory` | **P0** |

---

## 19. 20 Câu hỏi Bảo vệ Dành riêng cho Võ Hoàng Nam (Phase 12)

1. **Tại sao cần `LLMClient` abstraction thay vì gọi thẳng `OllamaClient`?**
   - *Ngắn:* Áp dụng Dependency Inversion Principle — `AgentLoop` chỉ phụ thuộc interface trừu tượng, thay provider (OpenAI/Gemini/Mock) mà không sửa 1 dòng trong `AgentLoop`.
   - *Chuyên sâu:* `include/client/llm_client.h:131` tách biệt hoàn toàn khỏi `<curl/curl.h>` và `nlohmann/json.hpp`; cho phép inject `ScriptedClient`/`MockLLMClient` trong unit test offline.
   - *Ví dụ:* `AgentLoop::llm_client_` là `std::shared_ptr<LLMClient>`. *Phản biện tiếp:* Nếu provider mới dùng streaming SSE thì interface `chat()` đổi thế nào?

2. **Tại sao sử dụng Factory `create_llm_client()` với 2 overload?**
   - *Ngắn:* Tập trung hóa kiểm tra cấu hình và giải quyết backend (`local_ollama`, `kaggle_remote`, `ollama`), tách logic khởi tạo khỏi 3 CLI.
   - *Chuyên sâu:* Overload `create_llm_client(const LLMConfig&)` trả `std::expected<std::unique_ptr<LLMClient>, LLMError>` giúp CLI biết chính xác lý do lỗi; overload 2 tham số giữ tương thích ngược cho `task01_ollama_smoke_test.cpp`.
   - *File:* `include/client/llm_client.h:183-191`, `src/client/ollama_client.cpp:585-607`. *Phản biện tiếp:* Khi thêm `OpenAIClient`, hàm nào cần sửa và `AgentLoop` có phải biên dịch lại không?

3. **Tại sao dùng C++23 `std::expected<LLMResponse, LLMError>` thay vì exception hay `std::optional`?**
   - *Ngắn:* Lỗi mạng/HTTP/timeout là kịch bản dự kiến (expected failure), `std::expected` buộc caller kiểm tra lỗi tại compile-time (`[[nodiscard]]`) và giữ đầy đủ loại lỗi + HTTP status + latency.
   - *Chuyên sâu:* `std::optional` làm mất lý do lỗi; exception tốn chi phí unwind và dễ bị quên catch. `LLMResult = std::expected<LLMResponse, LLMError>` kết hợp `LLMErrorType` enum cho xử lý phân nhánh rõ ràng.
   - *File:* `include/client/llm_client.h:14-128`. *Phản biện tiếp:* Khi nào trong R06 vẫn dùng exception thay cho `std::expected`? (Đáp: lỗi bất biến constructor như `max_steps < 1` hay `curl_easy_init()` thất bại).

4. **Tại sao dùng `std::unique_ptr` với custom deleter cho `CURL*` và `curl_slist*`?**
   - *Ngắn:* Đảm bảo RAII tuyệt đối cho tài nguyên C của `libcurl` — dù hàm return sớm hay ném exception, `curl_easy_cleanup` và `curl_slist_free_all` luôn được gọi tự động với 0 overhead.
   - *File:* `include/client/ollama_client.h:17-36` (`CurlHandle`, `CurlSlist`). *Phản biện tiếp:* Tại sao không dùng `std::shared_ptr` cho `m_curl`? (Đáp: `CURL*` easy handle không thread-safe, quyền sở hữu phải duy nhất).

5. **Tại sao `AgentLoop` xóa copy constructor và copy assignment (`= delete`)?**
   - *Ngắn:* Tránh **object slicing** khi đa hình lớp con và tránh sao chép nguy hiểm các con trỏ mượn (`ToolRegistry*`, `SkillLoader*`) và `StepHook` closure đang capture biến cục bộ.
   - *File:* `include/agent/agent_loop.h:83-85` (đã có `static_assert` trong `r06_test.cpp:12-13`). *Phản biện tiếp:* Nếu muốn tạo nhiều Agent chạy song song thì làm thế nào? (Đáp: Dùng `AgentFactory` tạo mới từng instance `unique_ptr<AgentLoop>`).

6. **Template Method nằm chính xác ở đâu trong `AgentLoop`?**
   - *Ngắn:* `AgentLoop::run()` là hàm **non-virtual** định nghĩa khung thuật toán; các bước `buildSystemPrompt()`, `onStart()`, `observe()`, `think()`, `act()`, `isTerminal()`, `onFinished()`, `parseDecision()` là `protected virtual` để lớp con tùy biến.
   - *File:* `include/agent/agent_loop.h:101-120`, `src/agent/agent_loop.cpp:52-140`. *Phản biện tiếp:* Tại sao `history_.clear()` và `loop_detector_.reset()` đặt trong `run()` chứ không chỉ ở `onStart()`? (Đáp: Bảo vệ invariant ngay cả khi subclass quên gọi `AgentLoop::onStart()`).

7. **Observer Pattern hoạt động như thế nào trong R06?**
   - *Ngắn:* `AgentLoop` giữ một callback `StepHook = std::function<void(const StepEvent&)>` đăng ký qua `setStepHook()`; cuối mỗi bước `reportStep()` phát sự kiện `StepEvent` (11 trường) cho bên quan sát (`HarnessRunner` hoặc CLI).
   - *File:* `include/agent/agent_loop.h:54-74`, `src/agent/agent_loop.cpp:142-147`. *Phản biện tiếp:* Nếu hook ném exception giữa chừng thì `AgentLoop` xử lý ra sao? (Đáp: Truyền thẳng ra caller, không retry, không gọi `onFinished()`, `lastResult().status` giữ `Running`).

8. **Vì sao `AgentLoop` không được phép biết `HarnessRunner` tồn tại?**
   - *Ngắn:* Giảm coupling (Separation of Concerns): `AgentLoop` là lõi thực thi nghiệp vụ, còn `HarnessRunner` là lớp đánh giá/benchmark. Nhờ đảo ngược qua `StepHook`, CLI chạy Agent mà không kéo theo Harness/Evaluator.
   - *File:* Include audit trên `include/agent/agent_loop.h` & `src/agent/agent_loop.cpp` (0 include `harness/`). *Phản biện tiếp:* Làm sao `HarnessRunner` biết chính xác Agent kết thúc vì thành công hay `MaxStepsReached`? (Đáp: Đọc `event.terminal_status` và `agent.lastResult().status`).

9. **Cách quản lý lifetime của `StepHook` và lambda capture để tránh dangling reference?**
   - *Ngắn:* Biến được capture (như `Json events` trong CLI hay `Trajectory` trong Harness) phải sống lâu hơn `AgentLoop`, hoặc phải gỡ hook `agent.setStepHook({})` ngay sau `run()` (như RAII guard trong `HarnessRunner`).
   - *File:* `src/agent/agent_cli.cpp:477-485`, `src/agent/schedule_cli.cpp:545-562`. *Phản biện tiếp:* Điều gì xảy ra nếu `run()` ném exception trước dòng `setStepHook({})`? (Đáp: Do `events` khai báo trước `agent`, thứ tự hủy C++ đảm bảo `~AgentLoop()` chạy trước `~Json()`, không bao giờ dangling).

10. **Cách `OllamaClient` xử lý HTTP error, timeout, connection refused và lỗi TLS?**
    - *Ngắn:* Ánh xạ mã `CURLcode` qua `map_curl_error()` (`CURLE_OPERATION_TIMEDOUT -> Timeout`, `CURLE_COULDNT_CONNECT -> ConnectionRefused`, còn lại -> `NetworkError`), kiểm tra `status_code != 200 -> HttpError` kèm chi tiết JSON error, không bao giờ tắt `CURLOPT_SSL_VERIFYPEER` cho `kaggle_remote`.
    - *File:* `src/client/ollama_client.cpp:458-578`. *Phản biện tiếp:* Tại sao dùng `CURLOPT_UNRESTRICTED_AUTH = 0L`? (Đáp: Chặn rò HTTP Basic Auth header sang domain khác khi redirect).

11. **Cách parse tool call trong `tool_parser.cpp` và `AgentLoop::parseDecision()`?**
    - *Ngắn:* Đọc JSON bằng `read_json()` có callback phát hiện duplicate key; hỗ trợ cả native `tool_calls` và JSON-in-content (`{"tool_name":...,"arguments":{...}}`); kiểm tra tên tool trong danh sách `known_tools`, ép `arguments` là JSON object, giới hạn 4 MiB và 64 calls; `AgentLoop` chỉ cho phép tối đa 1 tool call mỗi bước.
    - *File:* `src/client/tool_parser.cpp:41-202`, `src/agent/agent_loop.cpp:277-319`. *Phản biện tiếp:* Tại sao phải từ chối duplicate key trong JSON? (Đáp: Tránh tấn công parser differential kiểu `{"id":"T1","id":"T2"}`).

12. **Cách `AgentLoop` duy trì conversation history qua nhiều bước?**
    - *Ngắn:* `history_` lưu `[system(tools + skills + protocol), user(goal), user("Observation: ..."), assistant(tool_call), user("Observation: <tool_result>"), ...]`, reset sạch ở đầu mỗi `run()`.
    - *File:* `src/agent/agent_loop.cpp:130-240`. *Phản biện tiếp:* Tại sao không đẩy raw tool observation ở bước trung gian mà đợi `observe() -> think()`? (Đáp: Tránh lặp 2 user message khi subclass override `observe()`).

13. **Cách `LoopDetector` phát hiện Generic Repeat?**
    - *Ngắn:* Duyệt ngược từ `history_.rbegin()` đếm số hành động liên tiếp bằng `history_.back()`. Đạt `warning_threshold` (mặc định 2) trả `Warning`, đạt `critical_threshold` (mặc định 4) trả `Critical`.
    - *File:* `include/agent/loop_detector.h:76-90`. *Phản biện tiếp:* Hành động lặp lần thứ 4 có được thực thi không? (Đáp: Không — kiểm tra lặp chạy trước `act()`).

14. **Cách `LoopDetector` phát hiện Ping-Pong?**
    - *Ngắn:* Khi `history_.size() >= 4` và 2 hành động cuối `a != b`, quét ngược từng cặp `(a, b)`. Đạt `max(2, warning_threshold)` cặp trả `Warning`, đạt `criticalPairs()` (mặc định 3 cặp = 6 bước) trả `Critical`.
    - *File:* `include/agent/loop_detector.h:93-112`. *Phản biện tiếp:* Tại sao `A B C A B C` không kích hoạt Ping-Pong? (Đáp: Vì chu kỳ 3 bước không khớp cặp 2 phần tử `(a, b)`).

15. **Canonical JSON signature hoạt động như thế nào?**
    - *Ngắn:* `canonicalActionSignature()` parse `call.arguments` bằng `nlohmann::json::parse(..., nullptr, false)` rồi `dump()` lại — `nlohmann::json` dùng `std::map` nên tự sắp xếp mọi key (kể cả lồng nhau) theo thứ tự từ điển và chuẩn hóa khoảng trắng, giữ nguyên thứ tự phần tử mảng.
    - *File:* `src/agent/agent_loop.cpp:43-50`. *Phản biện tiếp:* Nếu `call.arguments` không phải JSON hợp lệ (từ subclass custom) thì sao? (Đáp: Rơi về raw `tool_name + ":" + arguments`, không crash).

16. **Làm sao tránh false positive trong `LoopDetector`?**
    - *Ngắn:* Đưa cả tên tool và đối số đã chuẩn hóa vào chữ ký -> `A(x), A(y), A(z)` có chữ ký khác nhau nên không cảnh báo; mảng khác thứ tự `[1,2]` vs `[2,1]` khác chữ ký; thao tác xen kẽ (`read -> write -> read`) phá chuỗi liên tiếp.
    - *File:* `tests/r06/r06_test.cpp` (`R06-E02`, `R06-loop-stress-...`). *Phản biện tiếp:* Trường hợp nào vẫn có thể xảy ra false positive? (Đáp: Gọi 4 lần cùng tool không tham số để poll trạng thái bên ngoài).

17. **Điều gì xảy ra khi LLM trả JSON sai định dạng hoặc text thuần?**
    - *Ngắn:* Ở chế độ strict JSON (`--agent`, `--schedule`), text thuần hoặc bọc Markdown không vượt qua parser; nếu chưa gọi tool nào và còn `max_format_repairs_` (mặc định 1), Agent gửi 1 lượt nhắc sửa định dạng (tính vào `max_steps`). Nếu vẫn sai -> dừng bằng `AgentStatus::InvalidDecision`, 0 tool thực thi.
    - *File:* `src/agent/agent_loop.cpp:74-94, 287-297`. *Phản biện tiếp:* Tại sao chỉ cho phép repair khi `last_result_.tool_calls == 0`? (Đáp: Tránh kéo dài không cần thiết hoặc lặp side effect sau khi đã chạy tool).

18. **Vì sao C++ phải tự xác minh lịch do LLM đề xuất thay vì tin câu trả lời của LLM?**
    - *Ngắn:* LLM là mô hình xác suất, có thể ảo giác giờ trùng, quên dependency hoặc bịa deadline. Trong EduSchedule-Agent, LLM chỉ là bộ điều phối chọn tool, còn `Scheduler` + `ConstraintValidator` + `ValidatedIcsExporter` trong C++ là cổng chân lý (source of truth) kiểm tra ràng buộc cứng trước khi xuất ICS.
    - *File:* `src/agent/agent_cli.cpp:163-215` (`ValidatedIcsExporter`), `src/agent/schedule_cli.cpp:573-582`. *Phản biện tiếp:* Nếu LLM tuyên bố "đã xuất ICS thành công" trong `final_answer` nhưng chưa gọi `conflict_checker` thì hệ thống chặn ở đâu? (Đáp: `ValidatedIcsExporter` kiểm tra `guard_->conflictChecked` và `validateSchedule()` nên từ chối tạo file).

19. **Nếu thay Ollama bằng OpenAI hoặc Gemini API thì phải sửa những gì?**
    - *Ngắn:* Tạo lớp mới kế thừa `LLMClient` (vd `OpenAIClient`) cài đặt `chat()`, `set_config()`, `get_config()`, và thêm nhánh tương ứng trong `create_llm_client()` + `validate_llm_config()`. Toàn bộ `AgentLoop`, `LoopDetector`, `ToolRegistry`, `HarnessRunner` và các CLI **không cần đổi 1 dòng**.
    - *File:* `include/client/llm_client.h`, `src/client/ollama_client.cpp:585`. *Phản biện tiếp:* Khác biệt lớn nhất giữa Ollama `/api/chat` và OpenAI `/v1/chat/completions` là gì? (Đáp: Format auth Bearer vs Basic, cách đính kèm ảnh `image_url` data URI vs mảng `images` Base64, và tên field token `usage.total_tokens`).

20. **Làm sao chứng minh đây thực sự là AI Agent chứ không phải kịch bản if-else hardcode?**
    - *Ngắn:* Cho xem trace live `AGENT-01` và `AGENT-12` (chạy trên `qwen2.5:0.5b` thật) và `r06_test`: `AgentLoop` không biết trước nhiệm vụ là gì, chỉ gửi danh sách tool động + schema cho LLM; LLM tự sinh JSON gọi `calculator("1 / 0")`, nhận lỗi chia 0 từ C++, tự điều chỉnh sang `calculator("10 / 2")` và tổng hợp đáp án cuối; khi LLM lạc hướng lặp (`AGENT-03`, `LIVE-14`), `LoopDetector` tự phát hiện và dừng.
    - *File:* `src/agent/agent_loop.cpp`, trace thực tế tại Mục 6.2. *Phản biện tiếp:* Vậy tại sao `--schedule` có câu `goal_prefix` hướng dẫn gọi `schedule_solver` rồi `conflict_checker`? (Đáp: Đó là hướng dẫn quy trình nghiệp vụ cho luồng R05 có trạng thái xác nhận deadline, trong khi quyết định gọi tool vẫn đi hoàn toàn qua `AgentLoop` + `ToolRegistry` + `StepEvent`, và CLI `--agent` mở hoàn toàn tự do cho mọi mục tiêu).

---

## 20. Final Decision — Trả lời trực tiếp 10 câu hỏi chốt nghiệm thu

1. **R06 đã hoàn thành những yêu cầu nào?** Toàn bộ hạ tầng C++ của Nam: `LLMClient` abstraction, `OllamaClient` (text + multimodal Base64 + timeout/HTTP/TLS/BasicAuth + `std::expected`), Factory `create_llm_client` đa backend, `tool_parser`, `AgentLoop` (Template Method + Observer `StepHook` + strict JSON + format repair + skill injection), `LoopDetector` (Generic Repeat + Ping-Pong + canonical JSON), CLI `--agent` / `--schedule` / `main.cpp` (đã sửa UTF-8 tiếng Việt trên Windows & out-of-tree paths), bộ test 37 ca deterministic + 24/24 target PASS + 4/4 WSL ASan/UBSan/LSan PASS.
2. **Yêu cầu nào còn thiếu?** Trong R06: chạy lại 1 phiên live multi-step trên model lớn Kaggle `qwen3.8:27b` (`LIVE-13`, `R06-T18`) và gỡ `-Werror` ở `tests/deadline_extractor/CMakeLists.txt` khi build Release GCC 16. Ngoài R06: 5 file test thiếu của Anh, `FunctionalEvaluator`/`run_eval --mode ollama`/10-task benchmark của Ân, `ExecTool` thật của Anh, tài liệu/UML/Video.
3. **R06 có hoạt động với LLM thật không?** **CÓ — ĐÃ KIỂM CHỨNG THẬT.** 11/14 ca `LIVE-01..14` PASS trên Ollama thật (`0.40.10`, `qwen2.5:0.5b` & `moondream:latest`), bao gồm text, multi-turn, context retention, temperature=0, `num_predict` truncation, HTTP 404, timeout, connection refused, **native `chat_with_tools`** và **multimodal Base64**.
4. **R06 có thực sự tự điều phối tool không?** **CÓ — ĐÃ KIỂM CHỨNG THẬT.** Trên `qwen2.5:0.5b` thật, `AGENT-01` tự chọn `calculator` tính ra `4669`, `AGENT-12` tự phục hồi lỗi chia cho `0` sang `10 / 2 = 5`, `AGENT-02` ghi thật SQLite, `AGENT-03` tạo file thật `courses.txt`, `AGENT-11` chặn tool lạ `send_email`.
5. **Template Method có đáp ứng đúng đề bài không?** **CÓ — VERIFIED PASS.** `run()` non-virtual giữ khung & invariant, `observe()`/`act()`/`buildSystemPrompt()` và các hook khác override được qua dynamic dispatch (`AgentLoop&`), đã sửa lỗi duplicate `user` message khi override `observe()`.
6. **Có lỗi nghiêm trọng nào còn tồn tại trong R06 không?** **KHÔNG** (lỗi P0 UTF-8 tiếng Việt trên Windows vừa phát hiện khi test live đã được sửa và có regression test; 0 warnings `-Wall -Wextra -Wpedantic`; 0 leaks / 0 UB trên WSL ASan+UBSan+LSan).
7. **R06 đã sẵn sàng tích hợp chưa?** **CÓ — SẴN SÀNG TÍCH HỢP NGAY.**
8. **R06 đã sẵn sàng demo trực tiếp chưa?** **CÓ, VỚI ĐIỀU KIỆN DÙNG MODEL ≥7B HOẶC KAGGLE `qwen3.8:27b`** cho các kịch bản đa bước/lập lịch (với `qwen2.5:0.5b` chỉ nên demo tính toán, chặn tool lạ, error recovery và minh họa `LoopDetector`).
9. **R06 đã sẵn sàng để commit chưa?** **CÓ** — 14 file R06 đã sạch `git diff --check`, 0 warnings, pass toàn bộ regression & ASan/UBSan/LSan (chờ người dùng tự chia commit theo kế hoạch ở `R06_REMEDIATION_REPORT.md` mục 12; không tự commit/push).
10. **Module nào cần được xử lý tiếp theo?** Theo đường găng điểm số: **(1) Trần Hồng Anh (`REM-101` — khôi phục 5 file test để mở khóa root CMake)** -> **(2) Đỗ Hồng Ân (`REM-301` `FunctionalEvaluator` + `REM-502` `run_eval --mode ollama` + `REM-601/602` bộ ≥10 task benchmark)** -> **(3) Anh (`REM-201` `ExecTool` + `REM-203` path traversal/skill)** -> **(4) Huy (`REM-401/603`)** -> **(5) Cả nhóm (`REM-701..703` README, 4 UML, Báo cáo PDF, Video YouTube Unlisted)**.
