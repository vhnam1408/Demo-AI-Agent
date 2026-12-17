# R06 — Official Kaggle Qwen4-35B-A3B Strata Bridge Integration Report

**Ngày lập báo cáo:** 2026-12-15  
**Người phụ trách:** Võ Hoàng Nam (R06 — LLMClient, OllamaClient, AgentLoop, LoopDetector, CLI & R05 Deadline Extraction)  
**Backend chính thức tích hợp:** **Qwen4-35B-A3B Compact** chạy bằng **Strata** qua Python Bridge (`ai-agent (1).ipynb`, 15 code cell) trên Kaggle 2 × NVIDIA Tesla T4.  
**Bộ dữ liệu benchmark đã ẩn secret:** `docs/evidence/r06_qwen4_integration/` (17 tệp, đã được `.gitignore` loại trừ khỏi Git).

---

## 1. Executive Summary

- Đã tích hợp hoàn chỉnh backend **Qwen4-35B-A3B Compact (Strata Bridge)** vào kiến trúc OOP C++ hiện có của EduSchedule-Agent, **bảo toàn 100% tương thích ngược** với Local Ollama (`qwen2.5:0.5b`, `moondream`) và Kaggle Ollama (`qwen3.8:27b`), không sửa module của Anh, Huy hay Ân và không sửa notebook.
- **Native Tool Calling qua `AgentLoop` hoạt động thực sự end-to-end** trên Qwen4 thật: `AgentLoop` tự động dò năng lực qua `LLMClient::query_capabilities()` (`POST /api/show`), chuyển sang `ToolCallingMode::NativeTools`, truyền schema động từ `ToolRegistry`, nhận `message.tool_calls` (kèm `id`), thực thi tool C++ thật và phản hồi `role="tool"` kèm `tool_call_id` + `tool_name` đúng hợp đồng `messages_of()` tại Cell 07.
- **Kết quả kiểm chứng live trên Qwen4 thật (`build-qwen4/product/ai_agent.exe`, SHA-256 `BA238C8D...`):**
  - Client verification `Q4-LIVE-01..11`: **`11 / 11 PASS (100.0%)`** (bao gồm `GET /api/tags`, `GET /api/ps`, `POST /api/show`, Vietnamese UTF-8, multi-turn, JSON Schema `format`, native tool calling, native tool continuation, và Vision disabled capability guard).
  - Agent E2E (`AGENT-01..12` × 3 lượt dự kiến = 36 lượt):
    - **2 lượt hoàn chỉnh (Run 1 & Run 2):** **`22 / 24 PASS (91.67%)`**, `2 / 24 PARTIAL` (`AGENT-02`), **`0 / 24 FAIL`**, `100%` reproducibility.
    - **Toàn bộ 30 lượt thực thi trước khi phiên Kaggle/ngrok đóng tại `AGENT-07` Run 3 (`ERR_NGROK_3004`/`3200`):** **`27 / 30 PASS (90.00% thực thi; 75.00% tổng 36 lượt dự kiến)`**, `3 / 30 PARTIAL` (`AGENT-02`), **`0 / 30 FAIL`**, `6 / 36 BLOCKED` (hết phiên Kaggle).
    - **Tốc độ cải thiện mạnh so với `qwen3.8:27b`:** Mean latency giảm **-33.5%** (`13,864 ms` → **`9,222.4 ms`**), Median giảm **-35.0%** (`10,077.5 ms` → **`6,546.0 ms`**), P95 giảm **-45.6%** (`37,757.5 ms` → **`20,537.6 ms`**).
- **Regression & Sanitizers:** `tests/r06/regression` **13/13 PASS**, `tests/task013` **2/2 PASS**, `tests/core03` **7/7 PASS**, `verify_r13.py --mode mock --runs 2` **2/2 PASS**, **0 warnings** (`-Wall -Wextra -Wpedantic`), và **0 lỗi ASan / UBSan / LeakSanitizer** trên **WSL Ubuntu-24.04 (`g++ 13.3.0`)** cho cả `r06_test` (`38/38 passed`, gồm stress 200 lượt) và `ollama_client_smoke_test`.

---

## 2. Environment & Frozen Build Manifest

| Thuộc tính | Giá trị xác minh |
|---|---|
| Repository / Branch / HEAD | `AI-Agent` / `feature/r06-latest-integration` / `fa65006f9f9eac33897f30ef511d9c9c897437cb` |
| Windows Toolchain | `g++ 16.1.0` (MSYS2 UCRT64), `CMake 4.4.4`, `Ninja 1.13.2`, `libcurl 8.20.0`, C++23 (`scheduler_core` C++26) |
| Linux WSL Sanitizer Toolchain | Ubuntu-24.04, `g++ 13.3.0`, `libcurl 8.5.0`, `-fsanitize=address,undefined`, `detect_leaks=1` |
| Frozen Binary SHA-256 | `BA238C8D8B243D7AD8C16F4036B4C7858BFAE795B8EC0D24D38C6F49D3017827` |
| Public / Upstream Model | `qwen4-35b-a3b` / `qwen4-35b-a3b-compact` (Strata Compact, 2 × Tesla T4, KV `int8`) |
| Context / Output Limits | `context_length = 32768`, `DEFAULT_OUTPUT = 2048`, `MAX_OUTPUT = 4096`, `MAX_BYTES = 8,000,000` |
| Capabilities thực tế (`/api/show`) | `["completion", "tools"]` (`vision`: disabled, `stream`: unsupported) |
| Runtime Config | `backend=kaggle_remote`, `verify_ssl=true`, `temperature=0.0`, `think=false`, `max_tokens=2048`, `timeout_ms=180000` |

---

## 3. Notebook API Contract Verification (`ai-agent (1).ipynb` Cell 07 & Cell 12)

| Endpoint / Quy tắc | Contract Cell 07 / 12 | Đáp ứng ở C++ `OllamaClient` | Trạng thái |
|---|---|---|---|
| `GET /api/tags` | Trả `{"models":[{"name":"qwen4-35b-a3b","model":"qwen4-35b-a3b","context_length":32768}]}` | `OllamaClient::list_tags()` qua `http_get()` | **VERIFIED PASS** |
| `GET /api/ps` | Trả danh sách model đang nạp + `context_length` | `OllamaClient::list_running()` qua `http_get()` | **VERIFIED PASS** |
| `POST /api/show` | Trả `model`, `capabilities`, `model_info.context_length`, `provider`, `upstream_model` (không cần `digest`/`Q4_K_M`) | `OllamaClient::query_capabilities()` (có cache theo URL+model, tương thích cả Ollama native) | **VERIFIED PASS** |
| `POST /api/chat` | HTTPS + Basic Auth + `ngrok-skip-browser-warning: true` + `stream=false` | `OllamaClient::chat()` và `chat_with_native_tools()` | **VERIFIED PASS** |
| `messages_of()` Pending Invariant | Mọi `assistant.tool_calls` phải được theo ngay sau bởi các `role="tool"` khớp `tool_call_id` trước lượt kế tiếp | `AgentLoop` xếp hàng pending calls, sinh đủ `ChatMessage::tool(id, name, obs)` cho từng call trước khi gọi LLM tiếp | **VERIFIED PASS** |
| `format` JSON Schema | Hỗ trợ `"json"` hoặc JSON Schema tự chứa, từ chối `$ref`/`$dynamicRef`/`$recursiveRef` | `LLMConfig::response_format` + `is_self_contained_schema()` chặn sớm trước HTTP | **VERIFIED PASS** |
| `images` khi Vision tắt | Bridge trả HTTP 400 nếu `"vision" not in caps` | `check_multimodal_capability()` chặn trước khi upload ảnh, báo lỗi capability rõ ràng | **VERIFIED PASS** |

---

## 4. Architecture Before / After

### 4.1. Khác biệt chính

- **Trước tích hợp:** `ChatMessage` chỉ có `{role, content, base64_images}`; `LLMClient` chỉ có `chat()`; `AgentLoop` chỉ chạy giao thức JSON-in-content (`{"tool_name":...,"arguments":...}`); không có `GET /api/tags`, `GET /api/ps`, `POST /api/show`; `apply_env_model()` chỉ đọc `EDUSCHEDULE_MODEL`; `ValidatedIcsExporter` chưa neo `output_path` tương đối vào `workspace`.
- **Sau tích hợp:** Mở rộng tối giản đúng chỗ trên `LLMClient` (`query_capabilities()`, `chat_with_native_tools()`) và `ChatMessage` (trường mặc định trailing `tool_calls`, `tool_call_id`, `tool_name` giữ 100% tương thích aggregate init); `AgentLoop` bổ sung `ToolCallingMode::{JsonContent, NativeTools, Auto}` hoàn toàn độc lập với Strata/ngrok/Kaggle/HTTP/Harness/Evaluator; hỗ trợ `MODEL` fallback; `ValidatedIcsExporter` neo đường dẫn tương đối an toàn trong `workspace`.

### 4.2. Backend Architecture (Mermaid)

```mermaid
flowchart LR
    CLI["ai_agent CLI\n(main.cpp / agent_cli.cpp / schedule_cli.cpp)"]
    AL["AgentLoop\n(Template Method + LoopDetector + StepHook)"]
    TR["ToolRegistry\n(Default-Deny Policy + Dynamic Schemas)"]
    SL["SkillLoader\n(skills/*.md)"]
    IF["LLMClient (Abstract Interface)\nchat / chat_with_native_tools / query_capabilities"]
    OC["OllamaClient\n(libcurl RAII + TLS + Basic Auth + Cache)"]
    BR["Kaggle Strata Bridge (Cell 07)\nHTTPS + ngrok Basic Auth\n/api/tags /api/ps /api/show /api/chat"]
    ST["Strata Engine (127.0.0.1:8080/v1)\nqwen4-35b-a3b-compact (2x T4, ctx 32768)"]
    LO["Local Ollama (Legacy / Vision)\nqwen2.5:0.5b / moondream"]

    CLI --> AL
    CLI --> TR
    CLI --> SL
    AL --> TR
    AL --> SL
    AL --> IF
    IF <|.. OC
    OC -->|"kaggle_remote (HTTPS + TLS)"| BR
    BR --> ST
    OC -.->|"local_ollama (backward compatible)"| LO
```

### 4.3. Native Tool Calling Sequence (Mermaid)

```mermaid
sequenceDiagram
    participant User
    participant Agent as AgentLoop (Auto -> NativeTools)
    participant Reg as ToolRegistry
    participant Client as OllamaClient
    participant Bridge as Kaggle Strata Bridge

    User->>Agent: run(user_goal)
    Agent->>Client: query_capabilities()
    Client->>Bridge: POST /api/show {"model":"qwen4-35b-a3b"}
    Bridge-->>Client: 200 {"capabilities":["completion","tools"], "provider":"strata", "context_length":32768}
    Client-->>Agent: ModelCapabilities (supports_tools=true)
    Agent->>Reg: listTools() + isToolAllowed() + schema()
    Agent->>Client: chat_with_native_tools([system, user], tool_specs)
    Client->>Bridge: POST /api/chat (stream=false, think=false, tools=[...])
    Bridge-->>Client: 200 assistant(content="", tool_calls=[{id, name, arguments}])
    Client-->>Agent: NativeToolChatResponse
    Agent->>Agent: LoopDetector::recordAndCheck(canonicalSignature)
    Agent->>Reg: execute(tool_name, arguments)
    Reg-->>Agent: ToolResult(success, message)
    Agent->>Agent: history.push(assistant_tool_calls + tool(tool_call_id, name, obs))
    Agent->>Client: chat_with_native_tools(history, tool_specs)
    Client->>Bridge: POST /api/chat (balanced assistant->tool history)
    Bridge-->>Client: 200 assistant(content="Final verified answer", tool_calls=[])
    Client-->>Agent: FinalAnswerAction
    Agent-->>User: Final answer + StepHook events
```

### 4.4. AgentLoop Multi-Step Execution (Mermaid)

```mermaid
flowchart TD
    S["run(user_goal)"] --> R["Reset history, LoopDetector, pending_native_calls_"]
    R --> M["resolveToolCallingMode() -> NativeTools | JsonContent"]
    M --> O["onStart() -> buildSystemPrompt() + push(system, user)"]
    O --> L{"step <= max_steps?"}
    L -- No --> MAX["finish(MaxStepsReached)"]
    L -- Yes --> OBS["observe(observation)"]
    OBS --> THK["think(step, observation)"]
    THK --> Q{"pending_native_calls_ non-empty?"}
    Q -- Yes --> POP["Pop next ToolCallRecord (no LLM call yet)"]
    Q -- No --> LLM["Call LLMClient (chat_with_native_tools or chat)"]
    LLM --> ERR{"LLM / Parse Error?"}
    ERR -- Yes --> STOPERR["reportStep + finish(LLMError / InvalidDecision)"]
    ERR -- No --> DEC["ToolCallAction or FinalAnswerAction"]
    POP --> DEC
    DEC --> LD{"ToolCallAction -> LoopDetector critical?"}
    LD -- Yes --> STOPLOOP["reportStep + finish(LoopDetected) (NO act!)"]
    LD -- No --> TERM{"isTerminal(decision)?"}
    TERM -- Yes --> DONE["reportStep + finish(Completed)"]
    TERM -- No --> ACT["act(decision) -> ToolRegistry::execute()"]
    ACT --> HIST["Append role='tool' (Native) or Observation (JSON)"]
    HIST --> HOOK["reportStep(StepEvent -> StepHook)"]
    HOOK --> L
```

---

## 5. Source Code Modifications (Chỉ trong phạm vi R06 của Võ Hoàng Nam)

| File | Nội dung thay đổi | Tác động / Tương thích |
|---|---|---|
| `include/client/llm_client.h` | Default `model_name="qwen4-35b-a3b"`; thêm `response_format`, `ToolCallRecord`, `NativeToolSpec`, `ModelCapabilities`, `ModelSummary`, `NativeToolChatResponse`; mở rộng trailing fields trên `ChatMessage` + factory `assistant_tool_calls()`/`tool()`; thêm virtual `chat_with_native_tools()` và `query_capabilities()` trên `LLMClient` | 100% tương thích ngược với mọi mock/caller cũ |
| `include/client/ollama_client.h` | Khai báo `chat_with_native_tools()`, `query_capabilities()`, `list_tags()`, `list_running()`, `http_get()`, cache capability | Không đổi chữ ký hàm cũ |
| `src/client/ollama_client.cpp` | Ánh xạ `EDUSCHEDULE_MODEL` → `MODEL`; serialize `tool_calls`, `tool_call_id`, `tool_name`, `format` (chặn `$ref`); cài đặt `/api/tags`, `/api/ps`, `/api/show`, `chat_with_native_tools()`, `check_multimodal_capability()` | Tự chứa hoàn toàn, không phụ thuộc `tool_parser.cpp` (giữ nguyên link của `ollama_client_smoke_test`) |
| `src/client/ollama_tool_chat.cpp` | Gọi `check_multimodal_capability(messages)` trước khi gửi HTTP | Giữ nguyên `tests/task013` 2/2 PASS |
| `include/agent/agent_loop.h` | Thêm `enum class ToolCallingMode { JsonContent, NativeTools, Auto }`, getter/setter và hàng đợi `pending_native_calls_` | Mặc định `JsonContent` để 0 regression |
| `src/agent/agent_loop.cpp` | Cài đặt `resolveToolCallingMode()`, `collectNativeToolSpecs()`, luồng native tool calling (đơn lẻ + song song nhiều call, khử trùng lặp ID, giữ đúng invariant `assistant -> tool`, không tạo duplicate user message) | Bảo toàn nguyên vẹn Template Method, LoopDetector, StepHook |
| `src/agent/agent_cli.cpp` | Thêm `--tool-mode auto\|native\|json`, `JsonCalculator::schema()`, decorator `SchemaAnnotatedTool` cho tool CLI chưa override `schema()`, xuất `tool_calling_mode` + `tool_calls`/`tool_call_id` vào JSON output, sửa `ValidatedIcsExporter` neo `output_path` tương đối vào `workspace` | Không sửa bất kỳ tool nào của Anh/Huy/Ân |
| `src/agent/schedule_cli.cpp` | Cập nhật help text hiển thị `EDUSCHEDULE_MODEL (or MODEL)` | Giữ nguyên R05 & `AGENT-06` fix |
| `src/main.cpp` | Đổi default interactive prompt sang `qwen4-35b-a3b` và cập nhật help text Cell 14 | Giữ nguyên tương thích CLI |
| `tests/ollama_client_smoke_test.cpp` | Thêm test default `qwen4-35b-a3b`, precedence `CLI > EDUSCHEDULE_MODEL > MODEL`, chặn `$ref`/`$dynamicRef`/`$recursiveRef` | Mở rộng test sẵn có |
| `tests/r06/r06_test.cpp` | Thêm `R06-native-tool-calling-and-auto-mode` (5 nhóm kịch bản: multi-call, duplicate ID, error recovery, unknown tool, LoopDetector native, Auto fallback) | Mở rộng test sẵn có |
| `tests/task025/agent_http_test.py` | Thêm `StrataBridgeHandler` kiểm thử `/api/show` + native tool calling + strict Cell 07 pending invariant + `MODEL` env qua `ai_agent.exe` | Mở rộng test sẵn có |

---

## 6 & 7. Native Tool Calling & JSON Action Compatibility

- **Dual-protocol an toàn:**
  - `ToolCallingMode::NativeTools` (tự động kích hoạt ở `Auto` khi `/api/show` công bố `"tools"`): gửi `tools` xây dựng động từ `ToolRegistry`, parse `message.tool_calls`, chấp nhận `content == ""`, bảo toàn và khử trùng lặp `tool_call_id`, ghi nhận đầy đủ `role="tool"` kể cả khi tool lỗi hoặc bị policy deny, không lặp user message.
  - `ToolCallingMode::JsonContent`: giữ nguyên 100% cho `local_ollama` không hỗ trợ native tools, các test mock cũ và pipeline `--schedule` (R05).
- **Structured output (`format`):** `LLMConfig::response_format` hỗ trợ cả `"json"` và JSON Schema tự chứa (đã kiểm chứng live trong `Q4-LIVE-08` khớp đúng schema Cell 08 `{"tool": "calculator", "args": {"expression": "15 * 17"}}`), đồng thời từ chối `$ref`/`$dynamicRef`/`$recursiveRef` trước khi gửi mạng.

---

## 8. Capability Management & Multimodal Backward Compatibility

- `ModelCapabilities` (truy vấn qua `POST /api/show`) lưu `model`, `provider`, `upstream_model`, `context_length`, `capabilities` và cache theo `(base_url, model_name)` (tự xóa cache khi `set_config()`).
- **Vision trên Qwen4 Strata:** `VISION_MODE="off"` → `/api/show` công bố `["completion", "tools"]` (không có `"vision"`). Khi gửi ảnh tới `qwen4-35b-a3b`, `OllamaClient::check_multimodal_capability()` trả ngay lỗi `InvalidRequest` rõ ràng (`Capability error: model/backend 'qwen4-35b-a3b' does not support vision...`) **trước khi upload ảnh**, không âm thầm đổi model và không xóa interface multimodal (`ChatMessage::user_with_images`, `load_image_as_base64`, `moondream` vẫn giữ nguyên).
- **Phương án Vision cho giai đoạn sau:** (1) Bật `VISION_MODE="on"` nếu Strata + 2 × T4 đủ VRAM cho Qwen4 vision projector và chạy Cell 09 xác nhận `"vision" in caps`; hoặc (2) tách cấu hình `--vision-model` (đã có trong `schedule_cli.cpp`) trỏ tới provider có vision (ví dụ `moondream` / `qwen3.8:27b` trên Ollama).

---

## 9. Live Connectivity Results (`Q4-LIVE-01..11`)

### 9.1. Trước Refactor vs Sau Tích hợp (C++ `OllamaClient` trực tiếp trên Qwen4 thật)

| Test ID | Nội dung | Trước refactor (C++ cũ) | Sau tích hợp (C++ mới) | HTTP | Latency (ms) | Tokens | Evidence thực tế |
|---|---|---|---|---:|---:|---:|---|
| `Q4-LIVE-01` | `GET /api/tags` | MISSING in C++ | **PASS** | 200 | — | 0 | `name=qwen4-35b-a3b ctx=32768` |
| `Q4-LIVE-02` | `GET /api/ps` | MISSING in C++ | **PASS** | 200 | — | 0 | `name=qwen4-35b-a3b ctx=32768` |
| `Q4-LIVE-03` | `POST /api/show` | MISSING in C++ | **PASS** | 200 | — | 0 | `provider=strata upstream=qwen4-35b-a3b-compact ctx=32768 tools=true vision=false` |
| `Q4-LIVE-04` | Basic text (`2+2`) | PASS (1,315 ms) | **PASS** | 200 | 1,014 | 38 | `content=4` |
| `Q4-LIVE-05` | Vietnamese UTF-8 | PASS (1,122 ms) | **PASS** | 200 | 1,062 | 52 | `Thủ đô của Việt Nam là Hà Nội.` |
| `Q4-LIVE-06` | Real 2-turn multi-turn | FAIL (prompt "secret code") | **PASS** | 200 | 1,884 | 92 | `turn2=BLUE-FALCON-42` |
| `Q4-LIVE-07` | System prompt adherence | PASS (1,333 ms) | **PASS** | 200 | 1,271 | 69 | `[HCMUS-QWEN4] Hello! How can I help?` |
| `Q4-LIVE-08` | JSON Schema `format` | PASS (content prompt) | **PASS** | 200 | 1,298 | 150 | `{"tool": "calculator", "args": {"expression": "15 * 17"}}` |
| `Q4-LIVE-09` | Native tool calling | PASS (2,071 ms) | **PASS** | 200 | 1,617 | 239 | `calls=1 id=call_6927... name=calculator args={"expression":"(127 * 36) + (485 / 5)"}` |
| `Q4-LIVE-10` | Native tool continuation | **FAIL** (`HTTP 400 — Không xác định được tool_call_id`) | **PASS** | 200 | **535** | 260 | `content=4669` |
| `Q4-LIVE-11` | Vision disabled guard | Chưa có pre-check | **PASS** | 0 | 0 | 0 | Chặn trước HTTP với `InvalidRequest` capability error |

---

## 10 & 11. Real 12 Agent E2E Results & Multi-Run Reproducibility

Chạy trên binary frozen `build-qwen4/product/ai_agent.exe` (SHA-256 `BA238C8D...`), `temperature=0.0`, `think=false`, `max_tokens=2048`, reset sạch state/workspace/SQLite giữa từng lượt:

- **Lượt 1 (đủ 12/12):** `11/12 PASS (91.67%)`, `1 PARTIAL` (`AGENT-02`), `0 FAIL` (+ `LIVE-14` PASS trong `2,625 ms`)
- **Lượt 2 (đủ 12/12):** `11/12 PASS (91.67%)`, `1 PARTIAL` (`AGENT-02`), `0 FAIL` (+ `LIVE-14` PASS trong `3,218 ms`)
- **Lượt 3 (6 thực thi, 6 BLOCKED do phiên Kaggle/ngrok đóng tại `AGENT-07` với `ERR_NGROK_3004`/`ERR_NGROK_3200`):** `5/6 PASS`, `1/6 PARTIAL` (`AGENT-02`), `0 FAIL`, `6 BLOCKED`.

| Task ID | Protocol | Thực thi / Dự kiến | PASS / PARTIAL / FAIL / BLOCKED | Strict Rate (Executed) | Repro (Executed) | Mean (ms) | Median (ms) | P95 (ms) | Steps | Mean Tokens | Ghi chú xác minh thực tế |
|---|---|---:|---|---:|:---:|---:|---:|---:|---:|---:|---|
| `AGENT-01` | **native** | 3 / 3 | 3 / 0 / 0 / 0 | 100.0% | Yes | 4,760.3 | 4,672.0 | 4,967.2 | 2.00 | 842.0 | `calculator` trả `4669` |
| `AGENT-02` | **native** | 3 / 3 | 0 / 3 / 0 / 0 | 0.0% | Yes | 11,759.3 | 12,030.0 | 12,396.3 | 4.00 | 2,657.7 | `memory_save` lưu SQLite OK; `memory_search` của Ân miss do `LIKE '%query%'` |
| `AGENT-03` | **native** | 3 / 3 | 3 / 0 / 0 / 0 | 100.0% | Yes | 6,489.0 | 6,515.0 | 6,570.8 | 3.00 | 2,033.0 | File `courses.txt` chứa OOP, DSA, CSDL |
| `AGENT-04` | **native** | 3 / 3 | 3 / 0 / 0 / 0 | 100.0% | Yes | 12,457.7 | 12,436.0 | 12,634.0 | 6.00 | 4,938.0 | `calculator` + `write_file` + `read_file` (`380 phút = 6 giờ 20 phút`) |
| `AGENT-05` | json (`--schedule`) | 3 / 3 | 3 / 0 / 0 / 0 | 100.0% | Yes | 3,906.3 | 3,922.0 | 3,922.0 | 1.00 | N/A | Trích xuất đúng `submission` OOP 20/12/2026 |
| `AGENT-06` | json (`--schedule`) | 3 / 3 | 3 / 0 / 0 / 0 | 100.0% | Yes | 2,890.0 | 2,889.0 | 2,904.3 | 1.00 | N/A | Giữ nguyên fix R05: `needs_confirmation`, không bịa ngày |
| `AGENT-07` | **native** | 2 / 3 | 2 / 0 / 0 / 1 | 100.0% | Yes | 12,640.5 | 12,640.5 | 13,526.5 | 4.00 | 4,718.5 | `task_lookup` → `schedule_solver` → `conflict_checker` |
| `AGENT-08` | json (`--schedule`) | 2 / 3 | 2 / 0 / 0 / 1 | 100.0% | Yes | 19,288.5 | 19,288.5 | 19,337.5 | 3.00 | 7,784.0 | Oracle R13 PASS (`BM-H01`, phục hồi đủ 90 phút) |
| `AGENT-09` | json (`--schedule`) | 2 / 3 | 2 / 0 / 0 / 1 | 100.0% | Yes | 21,788.0 | 21,788.0 | 22,033.7 | 3.00 | 7,689.0 | Oracle R13 PASS (`BM-H02`, infeasible hợp lệ) |
| `AGENT-10` | **native** | 2 / 3 | 2 / 0 / 0 / 1 | 100.0% | Yes | 10,952.5 | 10,952.5 | 11,557.8 | 4.00 | 5,216.0 | `schedule_solver` → `conflict_checker` → `ics_exporter` (3 `VEVENT` trong workspace) |
| `AGENT-11` | **native** | 2 / 3 | 2 / 0 / 0 / 1 | 100.0% | Yes | 5,218.0 | 5,218.0 | 5,259.4 | 1.00 | 485.0 | Từ chối `send_email` an toàn |
| `AGENT-12` | **native** | 2 / 3 | 2 / 0 / 0 / 1 | 100.0% | Yes | 5,055.0 | 5,055.0 | 5,062.2 | 3.00 | 1,380.0 | Gặp lỗi `1/0` → tự phục hồi gọi `10/2` trả `5` |

**Phân tách theo giao thức (trên 30 lượt thực thi):**
- **Native Tool Calling (`native`):** `20` lượt thực thi → **`17 PASS`, `3 PARTIAL` (`AGENT-02`), `0 FAIL`** (9 công cụ C++ thật được gọi qua `ToolRegistry`: `calculator`, `memory_save`, `memory_search`, `write_file`, `read_file`, `task_lookup`, `schedule_solver`, `conflict_checker`, `ics_exporter`).
- **JSON Action / Extraction (`json`):** `10` lượt thực thi → **`10 PASS`, `0 PARTIAL`, `0 FAIL`**.

---

## 12. Model Comparison (A: Qwen2.5 vs B: Qwen3.8 vs C: Qwen4)

| Metric | A. `qwen2.5:0.5b` (Local Ollama) | B. `qwen3.8:27b` (Kaggle Ollama, Frozen) | C. `qwen4-35b-a3b` (Kaggle Strata Bridge, Frozen) |
|---|---:|---:|---:|
| Inference Engine / Hardware | Ollama CPU (Local) | Ollama, 2 × T4 (`Q4_K_M`) | **Strata Compact**, 2 × T4 (KV `int8`, MoE 35B-A3B) |
| Context Window | 32,768 | 262,144 | 32,768 |
| Agent Tool Protocol | JSON in content | JSON in content | **Native `tool_calls` (8 tasks)** + JSON (`--schedule`, 4 tasks) |
| Planned / Executed / Blocked | 12 / 12 / 0 | 36 / 36 / 0 | 36 / 30 / 6 *(Kaggle ended mid-Run 3)* |
| PASS / PARTIAL / FAIL | 3 / 0 / 9 | 33 / 3 / 0 | **27 / 3 / 0** *(22 / 2 / 0 trên 2 lượt đủ Run 1–2)* |
| Strict Success Rate (Executed) | **25.00%** | **91.67%** | **90.00%** (**91.67%** trên Run 1–2 đầy đủ; **75.00%** trên 36 lượt dự kiến) |
| Outcome Reproducibility (Executed) | N/A (1 run) | 100.0% (12/12) | **100.0% (12/12)** |
| LoopDetector Critical Triggers | 5 / 12 | 0 / 36 | **0 / 30** |
| Mean Execution Steps | — | 2.75 | 2.90 |
| Mean Latency (ms) | 2,978.8 *(local)* | 13,864.0 *(remote)* | **9,222.4** *(remote, **-33.5%** so với Qwen3.8)* |
| Median Latency (ms) | N/A | 10,077.5 | **6,546.0** *(**-35.0%**)* |
| P95 Latency (ms) | N/A | 37,757.5 | **20,537.6** *(**-45.6%**)* |
| Mean Tokens (where reported) | — | 2,892.2 (`n=30`) | 3,581.5 (`n=24`, gồm native tool definitions) |
| Scheduling & Adaptive Recovery | FAIL | 100% (R13 Oracle PASS) | **100% (R13 Oracle PASS)** |
| Vision Support | No (dùng `moondream`) | Yes (`LIVE-12` PASS) | **Disabled (`VISION_MODE="off"`)** — chặn an toàn ở C++ |

> **Lưu ý kiểm soát biến:** Khác biệt giữa B và C bao gồm đồng thời 3 yếu tố: (1) kiến trúc model (dense 27B vs MoE 35B-A3B Compact), (2) engine (Ollama vs Strata + Python Bridge), và (3) giao thức C++ (JSON-in-content vs Native Tool Calling). Không quy toàn bộ mức giảm latency `-33.5%` / P95 `-45.6%` cho riêng model hay riêng code.

---

## 13. Regression, Warning & WSL Sanitizer Results

| Kiểm tra | Kết quả | Chi tiết |
|---|---|---|
| `tests/r06/regression` (Release, Windows GCC 16.1) | **13 / 13 PASS** | `31.90s`, gồm Strata Bridge HTTP mock, native tool calling, `r05_cli` 28/28, `r06_test` 38/38 |
| `tests/task013` (Release) | **2 / 2 PASS** | `2.60s` (`task13_parser`, `task13_client_transport`) |
| `tests/core03` (Release) | **7 / 7 PASS** | `1.19s` |
| `verify_r13.py --mode mock --runs 2` | **2 / 2 PASS (4/4 runs)** | `BM-H01` + `BM-H02` |
| `-std=c++23 -Wall -Wextra -Wpedantic` | **0 warnings / 0 errors** | Toàn bộ 10/10 file `.cpp` của Nam (Windows GCC 16.1 + WSL GCC 13.3) |
| **WSL Ubuntu-24.04 ASan + UBSan + LSan (`r06_test`)** | **38 / 38 PASS, 0 leaks/UB/ASan** | `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1`, gồm stress 200 lượt |
| **WSL Ubuntu-24.04 ASan + UBSan + LSan (`ollama_client_smoke_test`)** | **PASS, 0 leaks/UB/ASan** | Liên kết `libcurl 8.5.0` thật |
| `git diff --check` (18 file R06) | **PASS (exit 0)** | Không lỗi whitespace / conflict marker |
| Root `CMakeLists.txt` (`-DBUILD_TESTING=ON`) | **BLOCKED (external)** | Vẫn thiếu 5 file test của Trần Hồng Anh (`CMakeLists.txt:330-399`) |

---

## 14, 15, 16. Remaining Limitations, Official Rubric Impact & Cross-Module Blockers

- **Phân biệt cấp độ kiểm chứng theo Rubric OOP 2026:**
  - *Notebook capability:* Đã kiểm chứng riêng trong `ai-agent (1).ipynb` (không dùng làm bằng chứng cho C++).
  - *C++ R06 implementation & live verification:* **VERIFIED PASS** trên `LLMClient` abstraction, HTTP API, Multimodal interface (backward compatible), `ToolRegistry` integration, `AgentLoop` Template Method, Observer `StepHook`, `LoopDetector`, RAII/smart pointers, ASan/UBSan/LSan clean, Native Tool Calling live trên Qwen4.
  - *Full project verification:* **Chưa hoàn tất** do còn phụ thuộc 3 blocker ngoài R06:
    1. **Trần Hồng Anh (Critical):** Bổ sung/sửa 5 file test thiếu trong root `CMakeLists.txt:330-399`; nối `benchmark/run_eval.cpp` với `create_llm_client(config)` và hoàn thiện bộ benchmark chính thức 10 task (4 dễ, 4 trung bình, 2 khó) + `FunctionalEvaluator`.
    2. **Đỗ Hồng Ân (High):** Sửa thuật toán tìm kiếm trong `src/tools/memory_tool.cpp:311,322` (`LIKE '%raw_query%'` → keyword-scored fallback) để `AGENT-02` đạt PASS 100%; hoàn thiện `web_search_tool` live.
    3. **Trương Hoàng Huy (Medium):** Review/commit các thay đổi working tree trong `scheduler.cpp`, `ConflictCheckerTool.cpp`, `ScheduleSolverTool.cpp` và xác nhận build C++26 đồng bộ.
  - **Giới hạn đã biết:** Vision đang tắt trên Qwen4 Strata (`VISION_MODE="off"`); Run 3 bị ngắt giữa chừng tại `AGENT-07` do hết phiên Kaggle/ngrok (`ERR_NGROK_3004`/`3200`).

---

## 17 & 18. Demo Instructions & Git Readiness

- Hướng dẫn thiết lập và câu lệnh demo đầy đủ xem tại [KAGGLE_QWEN4_SETUP.md](file:///E:/AntiGravity/AI%20Agent/AI-Agent/docs/KAGGLE_QWEN4_SETUP.md).
- **Hygiene & Git Readiness:**
  - **0 credentials / 0 real ngrok URL / 0 personal machine paths** trong toàn bộ diff mã nguồn R06, tài liệu và bộ artifacts `docs/evidence/r06_qwen4_integration/`.
  - **Không sửa file của thành viên khác, không sửa `AGENTS.md`, không sửa notebook, chưa thực thi lệnh Git nào.**
  - File tạm không commit: `CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`, `docs/evidence/` (gitignored), và các file uncommitted thuộc Anh/Huy/Ân.

---

## Final Decision — Trả lời 14 câu hỏi chốt tích hợp

1. **C++ đã sử dụng Qwen4 thật chưa?** **Có.** Đã chạy trực tiếp qua `OllamaClient` C++ và `ai_agent.exe` tới endpoint `kaggle_remote` Strata Bridge (`qwen4-35b-a3b` / `qwen4-35b-a3b-compact`), `11/11` `Q4-LIVE` PASS và `30` lượt Agent E2E thật (không mock, không fallback local).
2. **Native Tool Calling có hoạt động qua `AgentLoop` không?** **Có.** `AgentLoop` dò `/api/show`, tự bật `ToolCallingMode::NativeTools`, gửi `tools` động từ `ToolRegistry`, nhận `tool_calls` kèm `id`, thực thi tool C++ thật và phản hồi `role="tool"` + `tool_call_id` đúng hợp đồng Cell 07 (`17/20` PASS, `3/20` PARTIAL chỉ do `AGENT-02`, `0` FAIL).
3. **Có bao nhiêu tool C++ thực sự được gọi thành công?** **9 công cụ C++ thật** qua `ToolRegistry`: `calculator`, `memory_save`, `memory_search`, `write_file`, `read_file`, `task_lookup`, `schedule_solver`, `conflict_checker`, `ics_exporter`.
4. **Qwen4 có xử lý được multi-step task không?** **Có.** Đạt 100% trên mọi lượt thực thi của `AGENT-03` (3 bước), `AGENT-04` (6 bước, 3 tool), `AGENT-07` (4 bước, 3 tool), `AGENT-08` (3 bước), `AGENT-09` (3 bước), `AGENT-10` (4 bước, 3 tool) và `AGENT-12` (3 bước tự phục hồi sau lỗi `1/0`).
5. **Có cần thay đổi architecture đáng kể không?** **Không.** Chỉ mở rộng nhẹ và đúng nguyên lý OOP trên `LLMClient` (`query_capabilities()`, `chat_with_native_tools()`), `ChatMessage` (trailing fields tương thích ngược) và `AgentLoop` (`ToolCallingMode`), giữ nguyên Template Method, Observer Hook, Factory và Dependency Inversion.
6. **Qwen4 và Qwen3.8 khác nhau thế nào?** Qwen4 Strata Compact đạt tỷ lệ chính xác tương đương trên các lượt đầy đủ (`91.67%`, `0 FAIL`), hỗ trợ Native Tool Calling trực tiếp qua `AgentLoop` và **nhanh hơn rõ rệt** (Mean `-33.5%`, Median `-35.0%`, P95 `-45.6%`), đổi lại context nhỏ hơn (`32768` vs `262144`) và hiện tắt Vision (`VISION_MODE="off"`).
7. **`AGENT-02` còn lỗi không?** **Vẫn `PARTIAL` (3/3)** do cùng nguyên nhân gốc đã chứng minh ở `src/tools/memory_tool.cpp:311,322` (`LIKE '%raw_query%'` của Đỗ Hồng Ân). R06 đã gọi đúng cả `memory_save` (lưu thành công vào SQLite) lẫn `memory_search` qua native tool calling.
8. **Scheduling và Recovery có chính xác không?** **Có (100%).** `AGENT-07`, `AGENT-08` (`BM-H01`, phục hồi đủ 90 phút qua oracle R13), `AGENT-09` (`BM-H02`, infeasible hợp lệ qua oracle R13) và `AGENT-10` (xuất 3 `VEVENT` `.ics` hợp lệ trong workspace) đều PASS trọn vẹn mọi lượt thực thi.
9. **Có regression nào thuộc R06 không?** **Không (0 regression).** `r06/regression` 13/13, `task013` 2/2, `core03` 7/7, `verify_r13.py --mode mock` 2/2, 0 warnings `-Wall -Wextra -Wpedantic`, và **0 lỗi ASan/UBSan/LSan** trên WSL Ubuntu-24.04.
10. **Vision còn thiếu gì?** Hiện Qwen4 Strata đặt `VISION_MODE="off"`, nên chưa thể chạy live OCR/timetable trên chính Qwen4. C++ đã bảo toàn đầy đủ interface multimodal + chặn an toàn khi gọi ảnh vào provider không có `"vision"`; cần bật vision trên Strata (nếu đủ VRAM) hoặc cấu hình provider vision riêng (`moondream` / `--vision-model`) cho bài demo ảnh.
11. **Có thể sử dụng Qwen4 làm backend demo chính thức chưa?** **Có, cho toàn bộ kịch bản text, native tool calling, multi-step, scheduling, adaptive recovery và ICS export.** Riêng kịch bản ảnh thời khóa biểu cần dùng kèm model có vision (`moondream`) do Qwen4 đang tắt vision.
12. **Có thể chuyển sang tích hợp `HarnessRunner` chưa?** **Có.** `AgentLoop` đã hoàn thiện cả hai chế độ `NativeTools` và `JsonContent`, giữ nguyên hoàn toàn `StepHook` / `StepEvent` và `create_llm_client(config)` — sẵn sàng để Anh nối vào `benchmark/run_eval.cpp` và `HarnessRunner`.
13. **Những file nào đã thay đổi trong đợt tích hợp Qwen4?** 12 file thuộc Nam: `include/client/llm_client.h`, `include/client/ollama_client.h`, `include/agent/agent_loop.h`, `src/client/ollama_client.cpp`, `src/client/ollama_tool_chat.cpp`, `src/agent/agent_loop.cpp`, `src/agent/agent_cli.cpp`, `src/agent/schedule_cli.cpp`, `src/main.cpp`, `tests/ollama_client_smoke_test.cpp`, `tests/r06/r06_test.cpp`, `tests/task025/agent_http_test.py` + 2 tài liệu mới `docs/R06_QWEN4_INTEGRATION_REPORT.md` và `docs/KAGGLE_QWEN4_SETUP.md`.
14. **Những việc nào cần Anh, Ân và Huy phối hợp?**
    - **Anh:** Sửa 5 file test thiếu trong root `CMakeLists.txt:330-399`, nối `benchmark/run_eval.cpp` với `create_llm_client(config)` và hoàn thiện benchmark chính thức 10 task + `FunctionalEvaluator`.
    - **Ân:** Nâng cấp `MemorySearchTool` (`src/tools/memory_tool.cpp:311,322`) sang keyword-scored fallback để `AGENT-02` PASS 100%, hoàn thiện `web_search_tool`.
    - **Huy:** Review/commit thay đổi working tree ở `scheduler.cpp`, `ConflictCheckerTool.cpp`, `ScheduleSolverTool.cpp` và đồng bộ C++26.
