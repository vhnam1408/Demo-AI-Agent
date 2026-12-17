# R06 — Qwen4 Final Integration Closure & Acceptance Report

**Ngày nghiệm thu:** 2026-12-15  
**Người phụ trách phạm vi R06:** Võ Hoàng Nam  
**Backend chính thức đã chốt:** **Qwen4-35B-A3B Compact** (`qwen4-35b-a3b` / `qwen4-35b-a3b-compact`) chạy bằng **Strata 0.2.31** qua Python Bridge (`ai-agent (1).ipynb`, 15 code cell) trên Kaggle `2 × NVIDIA Tesla T4`.  
**Bộ dữ liệu 36 lượt đã sanitize (gitignored):** `docs/evidence/r06_qwen4_final_36runs/` (`raw_results_36.json`, `summary_36.json`, `measurements_36.csv`, trajectories).

---

## 1. Final Source Code & Frozen Build Status

| Thuộc tính | Bằng chứng xác minh |
|---|---|
| Branch / HEAD | `feature/r06-latest-integration` / `fa65006f9f9eac33897f30ef511d9c9c897437cb` |
| Production code edits trong pha Closure | **0 dòng** (giữ nguyên hoàn toàn mã nguồn production sau phiên tích hợp Qwen4) |
| Test & Doc updates trong pha Closure | Bổ sung 6 ca edge-case Native Tool Calling vào `tests/r06/r06_test.cpp` (sau khi xong đo live); sửa chuẩn hóa PowerShell 5.1 trong `docs/KAGGLE_QWEN4_SETUP.md`; xuất báo cáo này |
| Executable SHA-256 (Session 1 — 30 lượt) | `BA238C8D8B243D7AD8C16F4036B4C7858BFAE795B8EC0D24D38C6F49D3017827` |
| Executable SHA-256 (Session 2 — 6 lượt cuối Run 3) | `A040B6BCDAC26BC6C38ACEE1A7CE235A7977F1FA7A4257DEBA03B35D609CE0D4` *(khác biệt duy nhất: 1 dòng `--help` text ở `schedule_cli.cpp:275`, 0 thay đổi logic runtime)* |
| `git diff --check` (toàn bộ file R06) | **PASS (`exit 0`)** |
| Raw result preservation | Giữ nguyên 100% file thô Session 1 (`qwen4_frozen_run1..3.json`); 6 lượt Session 2 lưu tách tại `qwen4_run3_part2_session2.json` và gắn nhãn `kaggle_session` rõ ràng |

---

## 2. Complete 36-Run Live Verification Results (`AGENT-01..12` × 3)

### 2.1. Live Connectivity Smoke Tests (Cả 2 phiên Kaggle)

- **Session 1 `Q4-LIVE-01..11`:** **`11 / 11 PASS (100.0%)`**
- **Session 2 `Q4-LIVE-01..11`:** **`11 / 11 PASS (100.0%)`** (`GET /api/tags`, `GET /api/ps`, `POST /api/show`, text, UTF-8 tiếng Việt, 2-turn multi-turn, system prompt, JSON Schema `format`, native tool call, native tool continuation trong `841 ms`, vision disabled capability guard `0 ms`).
- **`LIVE-14 / R06-T18` (3 lượt độc lập):** **`3 / 3 PASS (100.0%)`** (`2,625 ms` S1, `3,218 ms` S1, `3,594 ms` S2).

### 2.2. Kiểm toán Độc lập từ Raw Data (36 / 36 lượt Agent E2E)

Kiểm tra tính toàn vẹn dữ liệu thô (`audit_qwen4_36runs.py`): **`0` cặp `(task_id, run_id)` trùng lặp**, **`0` task bị bỏ sót**, đủ `36 / 36` cặp từ `AGENT-01..12` × `Run 1..3` (`30` lượt Session 1 + `6` lượt Session 2).

| Chỉ số (Tách biệt theo chuẩn học thuật) | Giá trị thực tế | Công thức / Ghi chú |
|---|---:|---|
| Total Planned Runs | `36` | 12 tasks × 3 independent runs |
| Total Executed Runs | `36` | Session 1: `30` (`R1`, `R2`, `R3 AGENT-01..06`); Session 2: `6` (`R3 AGENT-07..12`) |
| **Execution Coverage** | **`100.00%`** | `36 / 36` (`0 BLOCKED`) |
| **Strict Success Rate (PASS only)** | **`91.67%` (33 / 36)** | Không gộp `PARTIAL` vào `PASS` |
| **Partial Completion Rate** | **`8.33%` (3 / 36)** | 100% thuộc `AGENT-02` (`MemorySearchTool` của Ân) |
| **Failure Rate (FAIL)** | **`0.00%` (0 / 36)** | 0 lỗi chức năng trên cả 2 phiên |
| **Outcome Reproducibility** | **`100.00%` (12 / 12)** | 12/12 task có kết quả đồng nhất cả 3 lượt (`11/12` task 3/3 PASS; `1/12` task 3/3 PARTIAL) |
| Critical Loop Count (`LoopDetector`) | **`0 / 36`** | Không có lượt nào lặp vô ích |
| Mean / Median / P95 Latency | **`10,684.4` / `8,570.0` / `22,959.8 ms`** | Session 1 mean: `9,222.4 ms` (`n=30`); Session 2 mean: `17,994.5 ms` (`n=6`, chủ yếu `AGENT-07..09` payload lớn) |
| Mean Execution Steps | **`2.92`** | Trên 36 lượt |
| Mean Token Usage (nơi có `StepEvent`) | **`3,774.1 tokens`** | `n = 30` lượt có token metadata (tổng `113,223` tokens; `AGENT-05/06` là `--schedule` extraction) |
| Breakdown theo giao thức | **Native: `21/24` PASS, `3/24` PARTIAL, `0` FAIL** · **JSON: `12/12` PASS, `0` FAIL** | 9 tool C++ thật gọi thành công qua `ToolRegistry` |

### 2.3. Chi tiết 12 Task (Đủ 3 lượt / task)

| Task ID | Mode | PASS / PARTIAL / FAIL | Strict Rate | Repro 3/3 | Mean (ms) | Median (ms) | P95 (ms) | Steps | Mean Tokens | Sessions |
|---|---|---:|---:|:---:|---:|---:|---:|---:|---:|---|
| `AGENT-01` | native | 3 / 0 / 0 | 100.0% | Yes | 4,760.3 | 4,672.0 | 4,967.2 | 2.00 | 842.0 | S1 |
| `AGENT-02` | native | 0 / 3 / 0 | 0.0% | Yes | 11,759.3 | 12,030.0 | 12,396.3 | 4.00 | 2,657.7 | S1 |
| `AGENT-03` | native | 3 / 0 / 0 | 100.0% | Yes | 6,489.0 | 6,515.0 | 6,570.8 | 3.00 | 2,033.0 | S1 |
| `AGENT-04` | native | 3 / 0 / 0 | 100.0% | Yes | 12,457.7 | 12,436.0 | 12,634.0 | 6.00 | 4,938.0 | S1 |
| `AGENT-05` | json | 3 / 0 / 0 | 100.0% | Yes | 3,906.3 | 3,922.0 | 3,922.0 | 1.00 | N/A | S1 |
| `AGENT-06` | json | 3 / 0 / 0 | 100.0% | Yes | 2,890.0 | 2,889.0 | 2,904.3 | 1.00 | N/A | S1 |
| `AGENT-07` | native | 3 / 0 / 0 | 100.0% | Yes | 14,854.0 | 13,625.0 | 18,715.4 | 4.00 | 4,715.3 | S1, S2 |
| `AGENT-08` | json | 3 / 0 / 0 | 100.0% | Yes | 24,869.3 | 19,343.0 | 34,362.2 | 3.00 | 7,784.0 | S1, S2 |
| `AGENT-09` | json | 3 / 0 / 0 | 100.0% | Yes | 23,077.3 | 22,061.0 | 25,296.5 | 3.00 | 7,689.0 | S1, S2 |
| `AGENT-10` | native | 3 / 0 / 0 | 100.0% | Yes | 11,749.3 | 11,625.0 | 13,171.2 | 4.00 | 5,217.0 | S1, S2 |
| `AGENT-11` | native | 3 / 0 / 0 | 100.0% | Yes | 5,744.0 | 5,264.0 | 6,642.8 | 1.00 | 485.0 | S1, S2 |
| `AGENT-12` | native | 3 / 0 / 0 | 100.0% | Yes | 5,656.7 | 5,063.0 | 6,680.3 | 3.00 | 1,380.0 | S1, S2 |

---

## 3. Statistical Comparison (Tính lại trực tiếp từ Raw Results trên cùng tập `AGENT-01..12`)

| Metric | `qwen2.5:0.5b` (Local Ollama) | `qwen3.8:27b` (Kaggle Ollama) | `qwen4-35b-a3b` (Kaggle Strata Bridge) |
|---|---:|---:|---:|
| Planned / Executed / Coverage | 12 / 12 / 100% | 36 / 36 / 100% | **36 / 36 / 100%** |
| PASS / PARTIAL / FAIL | 3 / 0 / 9 | 33 / 3 / 0 | **33 / 3 / 0** |
| **Strict Success Rate** | **25.00%** | **91.67%** | **91.67%** |
| Partial / Failure Rate | 0.00% / 75.00% | 8.33% / 0.00% | **8.33% / 0.00%** |
| Outcome Reproducibility | N/A (1 run) | 100.0% (12/12) | **100.0% (12/12)** |
| Critical Loop Triggers | 5 / 12 | 0 / 36 | **0 / 36** |
| **Mean Latency (ms)** | 2,978.8 *(local CPU)* | 13,864.0 *(remote)* | **10,684.4** *(remote, **-22.9%** so với Qwen3.8)* |
| **Median Latency (ms)** | 2,312.0 *(local CPU)* | 10,077.5 *(remote)* | **8,570.0** *(remote, **-15.0%**)* |
| **P95 Latency (ms)** | 6,822.2 *(local CPU)* | 37,757.5 *(remote)* | **22,959.8** *(remote, **-39.2%**)* |
| Mean Steps | — | 2.75 | 2.92 |
| Mean Tokens (`n=30`) | — | 2,892.2 | 3,774.1 *(bao gồm JSON schema native tools)* |
| Vision | Không (`moondream`) | Có (`LIVE-12` PASS) | Tắt (`VISION_MODE="off"`, C++ chặn sớm) |

> **Phân tích nguyên nhân đa yếu tố:** Mức cải thiện latency của cấu hình Qwen4 so với Qwen3.8 (Mean `-22.9%`, Median `-15.0%`, P95 `-39.2%` trên đúng cùng 36 lượt của `AGENT-01..12`) phản ánh tổ hợp của 4 yếu tố: kiến trúc MoE Compact (`35B-A3B` vs dense `27B`), engine Strata (`KV int8`), giao thức Native Tool Calling trong C++, và biến thiên độ trễ mạng ngrok giữa các phiên Kaggle.

---

## 4. Native Tool Calling Quality Review (15 Edge Cases & 6 Invariants)

Đã kiểm toán từng dòng `include/client/llm_client.h`, `src/client/ollama_client.cpp`, `include/agent/agent_loop.h`, `src/agent/agent_loop.cpp` và bổ sung thêm **6 ca kiểm thử mới** vào `tests/r06/r06_test.cpp` (`R06-native-tool-calling-and-auto-mode` nâng từ 5 lên **11 subcase**). **Không phát hiện lỗi nào ở mã nguồn production.**

| # | Trường hợp kiểm tra | Trạng thái | Bằng chứng kiểm thử |
|---:|---|---|---|
| 1 | Assistant message chứa `tool_calls` | **PASS** | `ollama_client.cpp` `build_payload()` + `r06_test.cpp` #1 + `StrataBridgeHandler` |
| 2 | Empty `content` đi kèm valid `tool_calls` | **PASS** | `ollama_client.cpp` `chat_with_native_tools()` + `r06_test.cpp` #1 + live `AGENT-01` |
| 3 | Multiple tool calls khác tên | **PASS** | `r06_test.cpp` #1 (`calc` + `probe` trong cùng 1 lượt assistant) |
| 4 | Multiple tool calls cùng tên | **PASS** | `r06_test.cpp` #2 (`calc` + `calc`) |
| 5 | Duplicate call IDs | **PASS** | `agent_loop.cpp` `batch_ids` khử trùng + `r06_test.cpp` #2 |
| 6 | Missing (empty) `tool_call_id` | **PASS** | `agent_loop.cpp` tự cấp `call_s<step>_<seq>` + `r06_test.cpp` #6 *(mới bổ sung)* |
| 7 | Invalid / non-object arguments | **PASS** | `agent_loop.cpp` trả `InvalidDecision`, `effects == 0` + `r06_test.cpp` #7 *(mới bổ sung)* |
| 8 | Tool bị policy từ chối (`denyTool`) | **PASS** | `effects == 0`, ghi `role="tool"` chứa `"denied"`, LLM phục hồi + `r06_test.cpp` #8 *(mới bổ sung)* |
| 9 | Unknown tool | **PASS** | Trả `InvalidDecision`, `tool_calls == 0` + `r06_test.cpp` #3 |
| 10 | Tool execution exception (`throw`) | **PASS** | `act()` bắt exception, trả `role="tool"` lỗi, LLM phục hồi + `r06_test.cpp` #9 *(mới bổ sung)* |
| 11 | Partial failure trong nhóm tool call | **PASS** | `r06_test.cpp` #2 (`v=-1` lỗi, `v=5` thành công, bảo toàn đủ 2 `role="tool"`) |
| 12 | Loop detection (Generic Repeat & Ping-Pong) | **PASS** | Dừng trước lần thực thi thứ 4 (repeat) và thứ 6 (ping-pong) + `r06_test.cpp` #4 & #10 *(mới bổ sung)* |
| 13 | History & pending queue reset giữa 2 `run()` | **PASS** | Xóa sạch `pending_native_calls_` sau khi lượt 1 dừng giữa batch + `r06_test.cpp` #11 *(mới bổ sung)* |
| 14 | `max_steps` boundary trong chế độ native | **PASS** | `max_steps=1` trên batch 2 call chỉ chạy đúng 1 call + `r06_test.cpp` #11 *(mới bổ sung)* |
| 15 | `StepHook` callback lifetime & detach | **PASS** | Phát đồng bộ từng bước, `setStepHook({})` gỡ sạch không gọi lại ở lượt sau + `r06_test.cpp` #11 |

**Xác nhận 6 invariant:** Không thực thi tool 2 lần khi retry (`0` retry side-effect); không mất pending tool result; không sai role conversation; không bypass `ToolRegistry` policy; không thực thi unknown tool; không fallback mock âm thầm.

---

## 5. Final Regression, Warning & WSL Sanitizer Results

| Bộ kiểm thử | Kết quả | Chi tiết |
|---|---|---|
| `tests/r06/regression` (Windows GCC 16.1 Release) | **13 / 13 PASS** | `27.97s`, gồm cả 11 subcase native tool calling mới & `StrataBridgeHandler` |
| `tests/task013` (Windows GCC 16.1 Release) | **2 / 2 PASS** | `2.60s` |
| `tests/core03` (Windows GCC 16.1 Release) | **7 / 7 PASS** | `1.19s` |
| `verify_r13.py --mode mock --runs 2` | **2 / 2 PASS (4/4 runs)** | `BM-H01` + `BM-H02` |
| **WSL Ubuntu-24.04 ASan + UBSan + LSan (`r06_test`)** | **38 / 38 PASS, 0 warnings, 0 errors/leaks** | `g++ 13.3.0 -std=c++23 -Wall -Wextra -Wpedantic -fsanitize=address,undefined` (`detect_leaks=1`), chạy sau khi thêm 6 ca edge-case mới |
| **WSL Ubuntu-24.04 ASan + UBSan + LSan (`ollama_client_smoke_test`)** | **PASS, 0 warnings, 0 errors/leaks** | Liên kết `libcurl 8.5.0` thật |
| PowerShell 5.1 AST Audit (`docs/KAGGLE_QWEN4_SETUP.md`) | **6 / 6 blocks CLEAN (0 syntax errors)** | Kiểm tra bằng `System.Management.Automation.Language.Parser` |

---

## 6. `AGENT-02` Handover Package cho Đỗ Hồng Ân (Chỉ bàn giao, không sửa `memory_tool.cpp`)

- **File liên quan:** `src/tools/memory_tool.cpp:311,322` (`MemorySearchTool::execute`).
- **Input đã dùng (Pha 1 → Pha 2, cùng SQLite DB):**
  - Pha 1 (`memory_save` do Qwen4 gọi): `{"content":"Người dùng thường học hiệu quả nhất từ 19 giờ đến 21 giờ."}` → **thành công** (`{"saved":true,"storage":"sqlite"}`, SQLite có 1 dòng bền vững sau restart).
  - Pha 2 (`memory_search` do Qwen4 gọi): `{"query":"khung giờ học hiệu quả"}` (hoàn toàn tự nhiên với câu hỏi `"Khung giờ học hiệu quả của tôi là khi nào?"`).
- **SQL hiện tại:** `SELECT ... FROM memories WHERE content LIKE ? ORDER BY created_at_utc DESC LIMIT ?` với bind `'%' + raw_query + '%'`.
- **Expected vs Actual:** Kỳ vọng trả dòng đã lưu (`19 giờ đến 21 giờ`); thực tế trả `{"count":0,"results":[]}` cả 3/3 lượt trên Qwen3.8 và 3/3 lượt trên Qwen4.
- **Root Cause (đã kiểm chứng bằng probe 10 ca):** Thuật toán tìm kiếm khớp nguyên chuỗi con liên tiếp (`LIKE '%raw_query%'`), không loại dấu câu và không tách từ khóa — chỉ cần query có thêm từ đệm (`"khung giờ"`), các từ không liền kề (`"học 21 giờ"`), hoặc dấu hỏi cuối câu (`"?"`) là trả `0` dòng.
- **Giải pháp đề xuất (Keyword Retrieval có Scoring, trước Vector Search):**
  1. **Tầng 1 (Exact-first):** Chạy truy vấn `LIKE '%<raw_query>%'` như cũ; nếu có kết quả thì trả ngay (giữ 100% tương thích ngược).
  2. **Tầng 2 (Keyword-scored fallback khi Tầng 1 trả `0`):** Loại dấu câu cơ bản, chuẩn hóa chữ thường ASCII (giữ nguyên UTF-8 tiếng Việt), tách theo khoảng trắng thành các token (giới hạn ≤ 8 token, loại token rỗng). Bind an toàn bằng prepared statement với `OR` giữa các `LIKE '%<token_i>%'`, chấm điểm `score = số token khớp` (SQL `CASE WHEN ... THEN 1 ELSE 0 END` hoặc trên C++), lọc các dòng đạt `score >= max(1, ceil(tokens.size() * 0.5))`, sắp xếp `score DESC, created_at_utc DESC`, lấy top `limit`.
- **Acceptance Criteria & 9 Test Cases bắt buộc trong `tests/memory_tool_test.cpp`:**
  1. Exact substring (`"học hiệu quả nhất từ 19 giờ đến 21 giờ"`) → `count >= 1`.
  2. Non-contiguous keywords (`"học 21 giờ"`) → `count >= 1`.
  3. Vietnamese natural LLM query (`"khung giờ học hiệu quả"`) → `count >= 1`.
  4. Different capitalization (`"HỌC HIỆU QUẢ"` / `"OOP report"` vs `"oop"`) → `count >= 1`.
  5. Punctuation (`"học hiệu quả nhất từ 19 giờ đến 21 giờ?"`) → `count >= 1`.
  6. Empty query (`""`) → `success = false`.
  7. No matching memory (`"mật khẩu wifi phòng lab"`) → `count == 0`.
  8. Multiple matching memories → bản ghi khớp nhiều token hơn đứng trước (đúng thứ tự `score DESC`).
  9. Persistence after restart (tạo instance `MemorySearchTool` mới mở lại tệp SQLite) → `count >= 1`.

---

## 7. Documentation Corrections (`docs/KAGGLE_QWEN4_SETUP.md`)

Đã rà soát và sửa toàn bộ tài liệu setup/demo theo chuẩn PowerShell 5.1:
- Loại bỏ hoàn toàn `\"` kiểu Bash trong `--goal`; chuyển sang chuỗi nháy đơn PowerShell `'...'` giữ nguyên JSON (ví dụ `'... {"source":"proposal"} ...'`).
- Loại bỏ toàn bộ placeholder dạng `<...>` trong khối lệnh (tránh xung đột toán tử `<` của PowerShell), thay bằng biến PowerShell (`$NgrokUrl`, `$AgentExe`, `$DemoOutDir`, `$DemoWsDir`, `$DemoDb`, `$DemoSched`).
- Không gõ mật khẩu vào lịch sử lệnh: dùng `Read-Host -AsSecureString` + `NetworkCredential`.
- Ghi rõ cảnh báo `EDUSCHEDULE_MODEL` ghi đè `MODEL` và thêm lệnh `Remove-Item Env:EDUSCHEDULE_MODEL` khi chuyển sang Qwen4.
- Tự động dò `CURL_CA_BUNDLE` khác 0 byte, tạo sẵn thư mục output/workspace, giải thích chính xác `--allow-tool` bổ sung thêm (không làm mất `calculator`), và dùng fixture thật có sẵn trong repo (`benchmark/r13/bm_h01_recovery.json`, `assets/timetable.png`).
- Kiểm chứng bằng PowerShell AST Parser: **6/6 khối lệnh đạt 0 lỗi cú pháp**.

---

## 8. Vision Readiness Analysis & Isolated Test Plan (Chưa sửa notebook)

### 8.1. Hiện trạng kỹ thuật đo được từ `ai-agent (1).ipynb`

| Hạng mục | Bằng chứng thực tế từ output notebook |
|---|---|
| Strata version | `strata 0.2.31 (build 0.1.80; python 3.12.15)` |
| Model & variant | `--family qwen4-35b-a3b --model Compact --gpu 0,1 --context 32768 --kv int8 --vision off` → ID nội bộ `qwen4-35b-a3b-compact` |
| VRAM đang sử dụng (vision=off) | GPU 0: `9,219 / 15,360 MiB` (còn trống `~6,141 MiB`); GPU 1: `9,999 / 15,360 MiB` (còn trống `~5,361 MiB`) |
| Bridge & Image pipeline hiện có | Cell 05 có `image_url(raw)` (PNG/JPEG Base64 ≤ 7 MB, ≤ 16 MP → OpenAI `image_url` data URI); Cell 06 có `check_vision()` (OCR ảnh 6 chữ số ngẫu nhiên); Cell 07 `messages_of()` đã chuyển Ollama `images: [...]` sang OpenAI multimodal content array; Cell 09 kiểm thử bridge ảnh |
| C++ Base64 & Multimodal Interface | `LLMClient::load_image_as_base64()`, `ChatMessage::user_with_images()`, `OllamaClient::build_payload()` gửi `images` đúng định dạng Ollama; `check_multimodal_capability()` tự động cho phép gửi ảnh ngay khi `/api/show` công bố `"vision"` trong `capabilities`! |
| Rủi ro / Chưa kiểm chứng | **Chưa có bằng chứng** rằng biến thể `qwen4-35b-a3b-compact` trên `strata 0.2.31` hỗ trợ `--vision on` (hoặc có đủ ~5–6 GiB VRAM trống còn lại trên GPU 1 cho vision encoder + image tokens ở `CTX=32768`). Không suy đoán chỉ dựa trên tên Qwen4. |

### 8.2. Kế hoạch Kiểm chứng Vision Cô lập & Rollback (Trên bản sao thử nghiệm, không đụng phiên text ổn định)

1. **Bước 1 — Kiểm tra flag hỗ trợ của Strata (chỉ đọc, không dừng server cũ):** chạy cell kiểm tra sau trên Kaggle:
   ```python
   # Cell kiểm tra khả năng vision của Strata (read-only)
   import subprocess, shutil
   strata = shutil.which("strata") or "/root/.local/bin/strata"
   print(subprocess.check_output([strata, "launch", "--help"], text=True))
   ```
2. **Bước 2 — Thử nghiệm cô lập (trên phiên Kaggle mới / bản sao notebook):**
   - Trong Cell 03, đổi `VISION_MODE = "on"` (nếu OOM khi khởi động ở `CTX = 32768`, thử giảm riêng `CTX = 16384`).
   - Chạy Cell 04 → Cell 09 và ghi lại: (a) `nvidia-smi` VRAM 2 GPU, (b) output Cell 06 (`"vision" in caps`), (c) output Cell 09 (`Vision đạt bài thử ảnh tổng hợp`).
   - Nếu Cell 09 PASS, chạy C++ live test trên Windows: `ai_agent.exe --model qwen4-35b-a3b --image .\assets\timetable.png --output output\q4_vision_check.json` và đối chiếu độ chính xác phòng học (`F203`, `PM_B4_2_5_3`, `E203`, `E206`, `PM_D202`).
3. **Bước 3 — Kế hoạch Rollback ngay lập tức nếu Strata không hỗ trợ hoặc OOM:**
   - Gọi `stop_demo()`, đặt lại `VISION_MODE = "off"` và `CTX = 32768` trong Cell 03, khởi động lại Cell 04–14.
   - Phương án dự phòng chính thức cho demo ảnh: giữ Qwen4 cho text/tools và dùng `moondream` (Local Ollama) hoặc `--vision-model` cho bài demo trích xuất ảnh thời khóa biểu.

---

## 9. Full Project Integration Readiness & Ownership Reconciliation

Đối chiếu lịch sử Git thực tế (`git log`) để **đính chính sự không nhất quán giữa Trần Hồng Anh và Đỗ Hồng Ân** trong một số báo cáo trước:

| Thành viên | Phạm vi sở hữu đã xác minh bằng `git log` | Blocker hiện tại cần xử lý | Mức độ |
|---|---|---|---|
| **Đỗ Hồng Ân** | `src/harness/` (`HarnessRunner`, `IEvaluator`, `KeywordEvaluator`, `FunctionalEvaluator`, `Trajectory`), `benchmark/run_eval.cpp`, `benchmark/tasks.json` (commits `1a9fd18`, `75ee696`, `884f804`, `d2c4586`), `src/tools/memory_tool.cpp`, `src/tools/web_search_tool.{h,cpp}`, `src/tools/ics_exporter_tool.cpp`, `src/models/sqlite_task_repository.cpp` | 1. Nâng cấp `MemorySearchTool` (`memory_tool.cpp:311,322`) theo Mục 6 để `AGENT-02` PASS 100%.<br>2. Nâng cấp `FunctionalEvaluator` (`evaluator.h:130-166`) thực sự kiểm tra kết quả nghiệp vụ / chạy `eval_script` (hiện chỉ check `hasSuccessfulToolCall \|\| !answer.empty()`).<br>3. Mở rộng `benchmark/tasks.json` từ 2 mẫu offline (`BM-S01..02`) lên đủ **10 task (4 dễ, 4 trung bình, 2 khó)**.<br>4. Nối `benchmark/run_eval.cpp` với `create_llm_client(config)` + `ToolRegistry` thật + `SkillLoader` cho live mode.<br>5. Review/chốt `web_search_tool.{h,cpp}` đang modified. | **CRITICAL** |
| **Trần Hồng Anh** | `src/agent/ToolRegistry.h`, `src/agent/tool_registry.cpp`, `src/agent/SkillLoader.{h,cpp}`, `src/tools/exec_tool.{h,cpp}`, `src/tools/file_tool.{h,cpp}`, `src/tools/TaskLookupTool.{h,cpp}`, `src/tools/task_management_tool.{h,cpp}`, `src/tools/task_decomposer.{h,cpp}` | 1. Bổ sung hoặc cập nhật 5 file test thiếu trong root `CMakeLists.txt:330-399` (`task18`, `task22`, `task26`, `task30`, `core02`) để root CMake (`-DBUILD_TESTING=ON`) configure thành công.<br>2. Đánh giá nâng cấp `ExecTool` (`exec_tool.cpp:75-85`) nếu giảng viên yêu cầu thực thi shell command an toàn có stdout/stderr/timeout thay vì chỉ 2 lệnh giả lập `workspace_info`/`list_files`. | **CRITICAL** |
| **Trương Hoàng Huy** | `src/scheduler/` (`scheduler.cpp`, `constraint_validator.cpp`, `priority_strategy.cpp`), `src/tools/ScheduleSolverTool.cpp`, `src/tools/ConflictCheckerTool.cpp`, `src/tools/dependency_dag.cpp` | Review/commit thay đổi working tree (`scheduler.cpp`, `ConflictCheckerTool.cpp`, `ScheduleSolverTool.cpp`, `tests/core03/CMakeLists.txt`) và xác nhận build C++26 đồng bộ toàn nhóm. | **HIGH** |
| **Cả nhóm (Final Submission)** | `README.md`, 4 sơ đồ Mermaid UML (Class, Agent Run Sequence, Harness Batch Sequence, Component — cả bản tổng quan & bản zoom chi tiết), Báo cáo cuối kỳ, Video demo | Tổng hợp tài liệu nghiệm thu cuối kỳ sau khi tích hợp xong `HarnessRunner` + 10-task benchmark. | **HIGH** |

---

## 10. Git Readiness & Conventional Commits Proposal (Chưa thực thi lệnh Git)

### 10.1. Phân loại tệp thuộc phạm vi Võ Hoàng Nam

- **Mã nguồn & Test R06/R05 đã hoàn thiện (chỉ stage đúng danh sách của Nam):**
  - *Commit 1 — `feat(client): support Strata model capabilities, MODEL env and native tool payloads`*
    - `include/client/llm_client.h`, `include/client/ollama_client.h`, `src/client/ollama_client.cpp`, `src/client/ollama_tool_chat.cpp`
  - *Commit 2 — `feat(agent): integrate native tool calling with Template Method and canonical LoopDetector`*
    - `include/agent/agent_loop.h`, `include/agent/loop_detector.h`, `src/agent/agent_loop.cpp`
  - *Commit 3 — `feat(cli): support configurable tool modes, workspace-safe ICS export and UTF-8 console`*
    - `src/main.cpp`, `src/agent/agent_cli.cpp`, `src/agent/schedule_cli.cpp`
  - *Commit 4 — `fix(deadline): require confirmation on relative or ambiguous deadlines`*
    - `src/agent/deadline_extractor.cpp`
  - *Commit 5 — `test(r06): cover Strata bridge contract, native tool calling edge cases and regression`*
    - `tests/ollama_client_smoke_test.cpp`, `tests/ollama_http_test.py`, `tests/r05/cli_test.py`, `tests/r06/cli_skill_test.py`, `tests/r06/r06_test.cpp`, `tests/r06/regression/CMakeLists.txt`, `tests/task025/agent_http_test.py`
  - *Commit 6 — `docs(kaggle): document Qwen4 Strata setup and R06 final acceptance reports`*
    - `docs/KAGGLE_QWEN4_SETUP.md`, `docs/R06_QWEN4_INTEGRATION_REPORT.md`, `docs/R06_QWEN4_FINAL_ACCEPTANCE.md` *(và các báo cáo audit/remediation/frozen nếu nhóm thống nhất lưu trong `docs/`)*
- **TUYỆT ĐỐI KHÔNG COMMIT:**
  - Tệp tạm root: `CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`
  - Artifacts dữ liệu sinh tự động: `docs/evidence/` (đã gitignored), thư mục `build*`, `output/`
  - Notebook outputs có chứa URL tunnel thật (`racoon-class-audition...`) hoặc thông tin phiên chạy riêng
  - Toàn bộ thay đổi uncommitted của Anh, Huy, Ân và `CMakeLists.txt` dùng chung.

---

## 11. Final Decision — Trả lời Trực tiếp 8 Câu hỏi Chốt Nghiệm thu

1. **R06 còn lỗi nghiêm trọng nào không?** **Không (0 lỗi blocker, 0 regression, 0 lỗi ASan/UBSan/LSan, 0 compiler warnings).**
2. **Có thể chốt source code R06 chưa?** **Có.** Mã nguồn R06 đã hoàn tất cả hai giao thức Native Tool Calling + JSON Content, bảo toàn Template Method / Observer Hook / Factory / RAII và đạt 33/36 PASS (0 FAIL, 100% reproducibility) trên Qwen4 thật.
3. **Có thể commit chưa?** **Có.** Đã kiểm tra vệ sinh 0 credentials / 0 personal paths / `git diff --check` exit 0; sẵn sàng stage chọn lọc đúng 6 nhóm Conventional Commits của Nam (Mục 10) mà không gộp file của thành viên khác.
4. **Có cần chạy thêm Kaggle text test không?** **Không.** Đã hoàn tất trọn vẹn **36/36 lượt** (`AGENT-01..12` × 3) + **22/22** `Q4-LIVE` (2 phiên) + **3/3** `LIVE-14` với `100%` reproducibility và `0` FAIL.
5. **Có thể chuyển sang Vision chưa?** **Có thể bắt đầu nhánh kiểm chứng Vision cô lập** theo đúng 3 bước ở Mục 8.2 (chạy `--help` kiểm tra flag Strata trước, thử trên bản sao với rollback sẵn sàng về `VISION_MODE="off"`), giữ nguyên bản text đang ổn định.
6. **Có thể chuyển sang `HarnessRunner` chưa?** **Có.** Interface của `AgentLoop` (`StepHook`, `StepEvent`, `ToolCallingMode`) và `create_llm_client(config)` đã ổn định hoàn toàn để **Đỗ Hồng Ân** nối vào `benchmark/run_eval.cpp` và `HarnessRunner`.
7. **Những phần việc nào Nam còn phải thực hiện?**
   - Review & thực hiện commit chọn lọc phần R06 theo 6 nhóm đề xuất (khi người dùng quyết định commit).
   - Phối hợp chạy thử nghiệm Vision cô lập trên Kaggle (Mục 8.2) và hỗ trợ Đỗ Hồng Ân khi nối `create_llm_client(config)` + `AgentLoop` vào `benchmark/run_eval.cpp`.
   - Tham gia phần báo cáo cuối kỳ, UML và bảo vệ phần R06 của mình.
8. **Những phần việc nào cần bàn giao?**
   - **Cho Đỗ Hồng Ân:** Sửa `MemorySearchTool` (Mục 6), nâng cấp `FunctionalEvaluator` thực chất, hoàn thiện 10 benchmark tasks trong `benchmark/tasks.json`, nối `benchmark/run_eval.cpp` live mode, chốt `web_search_tool`.
   - **Cho Trần Hồng Anh:** Bổ sung/sửa 5 file test thiếu trong root `CMakeLists.txt:330-399`, rà soát `ExecTool`.
   - **Cho Trương Hoàng Huy:** Review/commit thay đổi working tree ở `scheduler_core` và chốt cấu hình C++26 toàn nhóm.
