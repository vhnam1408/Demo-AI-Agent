# R06 — Final Frozen Build Verification Report (EduSchedule-Agent)

**Ngày lập báo cáo:** 2026-12-15  
**Người phụ trách phạm vi kiểm chứng:** Võ Hoàng Nam (R06 — LLMClient, AgentLoop, LoopDetector, CLI & R05 Deadline Extraction integration)  
**Chế độ kiểm chứng:** **STRICT FROZEN BUILD** — 0 thay đổi mã nguồn, 0 thay đổi test, 0 thay đổi Git trong suốt quá trình thu thập số liệu.  
**Bộ dữ liệu xuất kèm (đã ẩn toàn bộ secret/path máy cá nhân):** `docs/evidence/r06_frozen_verification/` (15 tệp, đã được `.gitignore` loại trừ khỏi Git).

---

## 1. Frozen Implementation Manifest

### 1.1. Trạng thái Git & Build Configuration

| Thuộc tính | Giá trị xác minh thực tế |
|---|---|
| Repository | `AI-Agent` (EduSchedule-Agent) |
| Branch hiện tại | `feature/r06-latest-integration` |
| HEAD Commit | `fa65006f9f9eac33897f30ef511d9c9c897437cb` |
| Staged changes (`git diff --cached`) | `0` tệp |
| Unstaged modified files (toàn repo) | `30` tệp (18 tệp R06/R05 của Nam + 12 tệp khác/dùng chung tồn tại trước phiên làm việc) |
| Compiler | `g++.exe (Rev5, Built by MSYS2 project) 16.1.0` (UCRT64) |
| Build tools | `CMake 4.4.4`, `Ninja 1.13.2` |
| Build type | `Release` (`-DCMAKE_BUILD_TYPE=Release`, build ngoài cây repo trong thư mục tạm) |
| C++ Standard | `C++23` (`scheduler_core` sử dụng `C++26` theo `CMakeLists.txt`) |
| Frozen executable | `build-r06-frozen/product/ai_agent.exe` |
| **Executable SHA-256** | `687F126D4147F82D980A97891422E1A2A42221E0B169A4DA25588F8E75AE7FB9` |

### 1.2. Cấu hình Model & Runtime (Đã ẩn thông tin xác thực)

| Tham số | Giá trị thực tế |
|---|---|
| Backend | `kaggle_remote` (khởi tạo qua `create_llm_client(config)`) |
| Endpoint | `https://<REDACTED_KAGGLE_NGROK>` |
| TLS Verification (`verify_ssl`) | `true` (bắt buộc; `--insecure` bị từ chối với `kaggle_remote`) |
| Authentication | HTTP Basic Auth (thông tin xác thực đọc từ biến môi trường, không lưu/in) |
| Exact Model Tag | `qwen3.8:27b` (`parent_model: qwen3.8:27b-q4_K_M`) |
| Model Digest | `aaee06c39dcf2437cde036998d960e1fc1494b8191be7cc9657d01e509097813` |
| Quantization / Params | `Q4_K_M` / `27.3B` |
| Context Length | `262144` tokens (từ `/api/show`) |
| Model Capabilities | `["completion", "vision", "tools", "thinking"]` |
| Temperature | `0.0` |
| Think mode | `false` (`--think=false` / `think: false`) |
| Token limit (`max_tokens`) | Mặc định CLI `1024` (riêng `LIVE-06` kiểm thử giới hạn `8`, `LIVE-12` `256`) |
| `max_steps` | Mặc định `6` (`8` cho `AGENT-04`, `AGENT-07`, `AGENT-10`; `4` cho `AGENT-11`) |
| Timeout | `180000 ms` (Agent E2E) / `300000 ms` (Client probe; riêng `LIVE-09` test `100 ms`) |

### 1.3. SHA-256 Manifest của 19 Source & Test Files thuộc R06/R05

| File | SHA-256 |
|---|---|
| `include/client/llm_client.h` | `087B8281B5D5E8127294527C91CAC1223AF3C057C7E582656FDA8D3D451E7CE2` |
| `include/client/ollama_client.h` | `33F971836E94FF400F5951301706EBB1B7C89BA54817877DD75A0FD220D821DB` |
| `include/agent/agent_loop.h` | `A64DE83FA3211C307C5E1040AB0103E3478D42A3F8469FA0218BB0C54B41E542` |
| `include/agent/loop_detector.h` | `316233DAA99D02A5D52BA4E782CABAA795274E37339F12303C4AB97CABB56DEF` |
| `src/client/ollama_client.cpp` | `C3B69209B3200907666046C73E1484A78B35B7556B576BE403FA29F3597642F4` |
| `src/client/ollama_tool_chat.cpp` | `BE95B5DF8F6CB2D7DACFCEDE1FA904DAFEAC7D87D5E48E9186796B7BACF085C4` |
| `src/client/tool_parser.cpp` | `9090D6015E4E64EBA722A0A540B2DF208256B5A4A8F8F940B5256FE037D863E0` |
| `src/agent/agent_loop.cpp` | `3EB66C90667D34C9871F934AA74DA86E170A8E682853B9D441D5A4F95ABB0400` |
| `src/agent/agent_cli.cpp` | `4160969353473F142BDAE54D1D9B26D73FC53A94418BB0BB209B286ED067625B` |
| `src/agent/schedule_cli.cpp` | `19DB3042991A9CD415A1B8C261EF11FE8615E982D653171AB47E7A7B5FCEF091` |
| `src/agent/deadline_extractor.cpp` | `E2C6A1224D5E52E8DA158F1ABD6A14D5A84C5E17DC7C1EFAB8DFC17BCBCB948A` |
| `src/main.cpp` | `31A3BD64ADD5AD9680E0FE3A58E2E10409B46CE331D26D4F22A2CFA43FFDC1DC` |
| `tests/ollama_client_smoke_test.cpp` | `9E438CB987086F57FF53EAEBAE19246B996E57A989AC1712442B2BD473321EFA` |
| `tests/ollama_http_test.py` | `4ECE9ED315A85CC68D283EEF4A7BE477FD67090FB22F112B5E42AF3E63383C63` |
| `tests/r05/cli_test.py` | `4BECCE8C1493442F62C6A818382C8E0A2AEF9F314CE5F77232A21DC78DB8453C` |
| `tests/r06/cli_skill_test.py` | `839C7F967A08101180567E7051D8A3B03B7358D8EC1496124E9640F6369E47B9` |
| `tests/r06/r06_test.cpp` | `1BFBB7F26013C3520F497DBE9D6EDFFB74E971ACF0C79458FB7A3637834B69C9` |
| `tests/r06/regression/CMakeLists.txt` | `8545D33C05FD1E0AFB740DDB07F6460463430FF32D742C63DA473B7B485F8AEE` |
| `tests/task025/agent_http_test.py` | `C0D0DF8E12FF852F0481800282D6E28B98B54527FC6C570A7E16FF7132D2839F` |

---

## 2. Full Live Kaggle Verification — `LIVE-01..LIVE-14`

Toàn bộ 14 bài kiểm thử client được chạy trực tiếp trên bản build frozen (`OllamaClient` C++ và `ai_agent.exe`), **không fallback local, không mock**:

**Kết quả tổng hợp:** **`14 / 14 PASS (100.0%)`**

| Test ID | Nội dung kiểm thử | Backend | HTTP | Latency (ms) | Tokens (P/C/T) | Kết quả quan sát thực tế | Status |
|---|---|---|---|---:|---:|---|---|
| `LIVE-01` | Basic text generation (`2+2`) | `kaggle_remote` | 200 | 1,210 | 26 / 2 / 28 | `content=4` | **PASS** |
| `LIVE-02` | Multi-turn turn 1 | `kaggle_remote` | 200 | 1,177 | 29 / 4 / 33 | `turn1=Acknowledged.` | **PASS** |
| `LIVE-03` | Context retention turn 2 | `kaggle_remote` | 200 | 1,448 | 61 / 8 / 69 | `turn2=BLUE-FALCON-42` | **PASS** |
| `LIVE-04` | System prompt adherence | `kaggle_remote` | 200 | 1,579 | 34 / 9 / 43 | `content=[HCMUS-OOP] Hello!` | **PASS** |
| `LIVE-05` | Temperature `0.0` determinism | `kaggle_remote` | 200 | 1,884 | 42 / 4 / 46 | `r1=Paris \| r2=Paris` | **PASS** |
| `LIVE-06` | `max_tokens=8` truncation | `kaggle_remote` | 200 | 1,331 | 28 / 8 / 36 | `completion_tokens=8, truncated=true` | **PASS** |
| `LIVE-07` | Nonexistent model handling | `kaggle_remote` | 404 | 291 | 0 | HTTP 404 `model 'nonexistent-model-xyz:99b' not found` | **PASS** |
| `LIVE-08` | Connection refused (isolated port) | `local_ollama(isolated)` | 0 | 2,047 | 0 | `[libcurl] Could not connect to server` (`ConnectionRefused`) | **PASS** |
| `LIVE-09` | Timeout handling (`100 ms`) | `kaggle_remote` | 0 | 106 | 0 | `[libcurl] Timeout was reached` (`Timeout`) | **PASS** |
| `LIVE-10` | Invalid config (`kaggle_remote` + `--insecure`) | `kaggle_remote` | 0 | 0 | 0 | Từ chối trước khi gửi request (`InvalidRequest`) | **PASS** |
| `LIVE-11` | Native `chat_with_tools` | `kaggle_remote` | 200 | 4,102 | 290 / 43 / 333 | `calls=1`, `calculator`, `args={"expression":"(127 * 36) + (485 / 5)"}` | **PASS** |
| `LIVE-12` | Multimodal Vision (`assets/timetable.png`) | `kaggle_remote` | 200 | 34,053 | 446 / 256 / 702 | Đọc chính xác lịch HCMUS: Xác suất Thống kê (`F203`, `PM_B4_2_5_3`), PP LTHĐT (`E203`, `PM_D202`), Mạng máy tính (`E206`), Toán tổ hợp (`F203`, `PM_D202`) | **PASS** |
| `LIVE-13` | `kaggle_remote` TLS + Basic Auth | `kaggle_remote` | 200 | 1,312 | 17 / 2 / 19 | `verified_tls=true, basic_auth=true, content=OK` | **PASS** |
| `LIVE-14` | `R06-T18` contract (`ai_agent.exe`, 3 runs) | `kaggle_remote` | 200 | 3,811 (R1) | 583 | 3/3 PASS (`3811 / 3733 / 3640 ms`), 2 steps, `answer=32` | **PASS** |

---

## 3. Full 36-Run Frozen Agent E2E Measurements (`AGENT-01..12` × 3)

Mỗi task chạy **3 lượt độc lập hoàn toàn** trên cùng một binary frozen (`ai_agent.exe` SHA-256 `687F126D...`). Giữa các lượt, workspace tạm, SQLite DB, output ICS/file, conversation history và `LoopDetector` đều được reset sạch (riêng `AGENT-02` giữ nguyên SQLite DB giữa pha Save và pha Search trong cùng 1 lượt để kiểm chứng persistence, sau đó reset trước lượt kế tiếp).

### 3.1. Tổng hợp chỉ số toàn cục (36 lượt)

| Chỉ số | Giá trị thực tế | Ghi chú phương pháp |
|---|---:|---|
| Tổng lượt dự kiến (`Planned`) | `36` | 12 tasks × 3 runs |
| Tổng lượt thực thi (`Executed`) | `36` | 0 lỗi môi trường |
| **PASS (trọn vẹn)** | **`33`** | Chỉ tính đáp ứng đầy đủ mọi điều kiện nghiệp vụ |
| **PARTIAL** | **`3`** | Toàn bộ 3 lượt thuộc `AGENT-02` (không gộp vào PASS) |
| **FAIL** | **`0`** | `0.00%` |
| **BLOCKED** | **`0`** | `0.00%` |
| **Strict Success Rate (Planned)** | **`91.67%` (33 / 36)** | `PASS / Planned` |
| **Strict Success Rate (Executed)** | **`91.67%` (33 / 36)** | `PASS / Executed` |
| Số task đạt PASS cả 3/3 lượt | **`11 / 12` (91.67%)** | `AGENT-01, 03, 04, 05, 06, 07, 08, 09, 10, 11, 12` |
| **Outcome Reproducibility** | **`12 / 12` (100.0%)** | 12/12 task có kết quả đồng nhất cả 3 lượt (0 lỗi chập chờn) |
| Mean Latency | **`13,864.0 ms`** | Tính trên cả 36 lượt (gồm network RTT qua ngrok) |
| Median Latency (P50) | **`10,077.5 ms`** | |
| **P95 Latency** | **`37,757.5 ms`** | Chủ yếu từ `AGENT-08` và `AGENT-09` (payload lớn) |
| Mean Execution Steps | **`2.75 steps`** | Trên 36 lượt |
| Mean Token Usage | **`2,892.2 tokens`** | Tính trên `n = 30` lượt có `StepEvent` token usage (`AGENT-05/06` chạy `--schedule` extraction không xuất `StepEvent`, tổng 86,767 tokens) |

> **Phân biệt học thuật bắt buộc:**
> - **100.0% Outcome Reproducibility (12/12 task)** ≠ **100% Task Success**: `AGENT-02` tái lập đồng nhất `PARTIAL` cả 3/3 lượt (0 lượt PASS, 0 lượt FAIL), nên Strict Task Success Rate là **`91.67%` (33/36)**, không phải 100%.
> - Bộ 12 kịch bản `AGENT-01..12` là bộ kiểm chứng năng lực R06 trên thực tế, **không thay thế** cho bộ benchmark chính thức 10 task (4 dễ, 4 trung bình, 2 khó) của Harness/Evaluator.

### 3.2. Bảng kết quả chi tiết theo từng Task (3 lượt / task)

| Task ID | Kịch bản | Tools thực thi | PASS / PARTIAL / FAIL | Strict Rate | Repro 3/3 | Mean (ms) | Median (ms) | P95 (ms) | Steps | Mean Tokens | Stop Reason | Failure Classification |
|---|---|---|---:|---:|:---:|---:|---:|---:|---:|---:|---|---|
| `AGENT-01` | Calculator `(127*36)+(485/5)` | `calculator` | 3 / 0 / 0 | 100.0% | Yes | 4,353.3 | 4,313.0 | 4,451.6 | 2.00 | 635.0 | `completed` | None |
| `AGENT-02` | Persistent Memory Save → Search | `memory_save`, `memory_search` | 0 / 3 / 0 | 0.0% | Yes | 15,113.7 | 14,999.0 | 15,323.0 | 4.00 | 1,593.0 | `completed` (2 phases) | **Category H** (`MemorySearchTool` SQL `LIKE` in `src/tools/memory_tool.cpp`) |
| `AGENT-03` | File Write + Read workspace | `write_file`, `read_file` | 3 / 0 / 0 | 100.0% | Yes | 7,775.3 | 7,733.0 | 7,903.1 | 3.00 | 1,297.0 | `completed` | None |
| `AGENT-04` | Multi-tool (`4*95m` → file → read) | `calculator`, `write_file`, `read_file` | 3 / 0 / 0 | 100.0% | Yes | 12,280.7 | 12,078.0 | 12,737.7 | 4.00 | 1,922.0 | `completed` | None |
| `AGENT-05` | Deadline Extraction rõ ràng | `--schedule` extractor | 3 / 0 / 0 | 100.0% | Yes | 9,234.0 | 9,202.0 | 9,357.7 | 1.00 | N/A | `needs_confirmation` | None |
| `AGENT-06` | Ambiguous Deadline ("thứ Sáu tuần tới") | `--schedule` extractor | **3 / 0 / 0** | **100.0%** | **Yes** | 6,879.0 | 6,905.0 | 6,932.9 | 1.00 | N/A | `needs_confirmation` | **None (Fixed)** |
| `AGENT-07` | Multi-course Scheduling + Validator | `task_lookup`, `schedule_solver`, `conflict_checker` | 3 / 0 / 0 | 100.0% | Yes | 13,332.3 | 13,250.0 | 13,839.5 | 4.00 | 3,490.0 | `completed` | None |
| `AGENT-08` | Adaptive Recovery (`BM-H01`, 90m) | `schedule_solver`, `conflict_checker` | 3 / 0 / 0 | 100.0% | Yes | 39,108.7 | 37,780.0 | 41,394.4 | 3.00 | 7,556.0 | `completed` | None |
| `AGENT-09` | Infeasible Schedule (`BM-H02`) | `schedule_solver`, `conflict_checker` | 3 / 0 / 0 | 100.0% | Yes | 36,104.3 | 36,172.0 | 36,467.2 | 3.00 | 7,316.0 | `completed` | None |
| `AGENT-10` | Verified Schedule → ICS Export | `schedule_solver`, `conflict_checker`, `ics_exporter` | 3 / 0 / 0 | 100.0% | Yes | 11,369.3 | 10,796.0 | 12,358.4 | 4.00 | 3,784.3 | `completed` | None |
| `AGENT-11` | Unknown Tool Refusal | *(none — refused cleanly)* | 3 / 0 / 0 | 100.0% | Yes | 5,509.3 | 5,546.0 | 5,587.4 | 1.00 | 282.0 | `completed` | None |
| `AGENT-12` | Tool Error Recovery (`1/0 → 10/2`) | `calculator` (err), `calculator` (ok) | 3 / 0 / 0 | 100.0% | Yes | 5,307.7 | 5,297.0 | 5,423.9 | 3.00 | 1,047.0 | `completed` | None |

> **Xác minh nghiệp vụ thực tế (không chỉ dựa vào text trả lời của LLM):**
> - `AGENT-01`: `calculator` trả `4669` trong cả 3 lượt.
> - `AGENT-03 / AGENT-04`: Tệp thực sự tồn tại trên filesystem tạm và nội dung khớp (`380 phút = 6 giờ 20 phút`).
> - `AGENT-06`: Cả 3 lượt trả đúng cấu trúc `status=needs_confirmation`, `items=1`, `confirmations=1` (không tự bịa ngày cụ thể).
> - `AGENT-08 / AGENT-09`: Đối chiếu trực tiếp bằng oracle R13 (`verify_r13.py` logic) xác nhận khôi phục đúng `90` phút không xung đột (`BM-H01`) và phát hiện đúng infeasible không tự dời deadline (`BM-H02`).
> - `AGENT-10`: Tệp `.ics` thực sự sinh ra với `3` khối `BEGIN:VEVENT` hợp lệ.

---

## 4. Xác minh nguyên nhân `AGENT-02` (`MemorySearchTool`) — Read-Only Diagnostic

Theo yêu cầu mục 4 (chỉ phân tích, **không sửa** module `src/tools/memory_tool.cpp` của Đỗ Hồng Ân), đã biên dịch và chạy một probe độc lập 10 ca trực tiếp lên `MemorySaveTool` và `MemorySearchTool` với bản ghi thực tế từ `AGENT-02`:
> `"Người dùng thường học hiệu quả nhất từ 19 giờ đến 21 giờ."`

### 4.1. Kết quả 10-Case Diagnostic

| # | Test Case | Query đầu vào | `success` | `count` | Kết luận |
|---|---|---|---:|---:|---|
| 1 | `exact_substring` | `"học hiệu quả nhất từ 19 giờ đến 21 giờ"` | `true` | `1` | Tìm thấy |
| 2 | `single_keyword` | `"19"` | `true` | `1` | Tìm thấy |
| 3 | `multiple_contiguous_keywords` | `"học hiệu quả"` | `true` | `1` | Tìm thấy |
| 4 | `multiple_non_contiguous_keywords` | `"học 21 giờ"` | `true` | **`0`** | **MISS** |
| 5 | `vietnamese_llm_query` (đúng chuỗi LLM sinh ra) | `"khung giờ học hiệu quả"` | `true` | **`0`** | **MISS** |
| 6 | `query_with_punctuation` | `"học hiệu quả nhất từ 19 giờ đến 21 giờ?"` | `true` | **`0`** | **MISS** |
| 7 | `semantically_similar_query` | `"thời gian học tập tối ưu buổi tối"` | `true` | **`0`** | **MISS** |
| 8 | `empty_query` | `""` | `false` | `-1` | Từ chối đúng (validation OK) |
| 9 | `nonexistent_memory` | `"mật khẩu wifi phòng lab"` | `true` | `0` | Trả rỗng đúng |
| 10 | `persistence_after_restart` (instance mới mở lại DB) | `"19 giờ đến 21 giờ"` | `true` | `1` | SQLite lưu bền vững OK |

### 4.2. Phân loại nguyên nhân gốc có bằng chứng

| Thành phần | Trạng thái | Bằng chứng |
|---|---|---|
| Storage (`MemorySaveTool` / SQLite) | **PASS** | Case 0 & 10: lưu thành công `1` dòng, mở lại DB bằng instance mới vẫn đọc được |
| Agent Orchestration (`AgentLoop` R06) | **PASS** | Gọi đúng `memory_save` ở pha 1 và `memory_search` ở pha 2 cả 3/3 lượt |
| Query Generation (LLM) | **Hợp lý** | LLM sinh `{"query": "khung giờ học hiệu quả"}` — hoàn toàn tự nhiên với câu hỏi người dùng |
| **Search Algorithm (`MemorySearchTool`)** | **NGUYÊN NHÂN GỐC** | `src/tools/memory_tool.cpp:311,322` dùng đúng một mệnh đề SQL `WHERE content LIKE ?` với pattern `'%' + raw_query + '%'` nên mọi truy vấn có từ không liền kề, có thêm danh từ đệm (`"khung giờ"`), hoặc có dấu câu đều trả `0` kết quả |

### 4.3. Đề xuất sửa `MemorySearchTool` cho Đỗ Hồng Ân (Đơn giản, OOP, không cần Vector Embedding)

1. **Chuẩn hóa & tách từ khóa (Tokenization):**
   - Loại bỏ dấu câu ASCII/Unicode cơ bản (`?`, `!`, `.`, `,`, `:`, `;`, `(`, `)`, `"`, `'`), chuyển chữ thường ASCII (và giữ nguyên UTF-8 tiếng Việt).
   - Tách theo khoảng trắng thành danh sách token (loại token rỗng / quá ngắn 1 ký tự nếu cần, có thể lọc stopword nhỏ tiếng Việt/Anh tùy chọn; giới hạn tối đa ~8 token để tránh SQL phình to).
2. **Chiến lược truy vấn 2 tầng (Exact-first → Keyword-scored fallback):**
   - **Tầng 1 (ưu tiên cao nhất):** Thử `LIKE '%<raw_query>%'` như hiện tại. Nếu có kết quả → trả ngay (giữ 100% tương thích ngược với các test hiện có).
   - **Tầng 2 (fallback khi Tầng 1 trả `0` và có ≥ 2 token):** Dùng SQL với prepared statement bind an toàn (tránh SQL injection):
     - Truy vấn các dòng khớp **ít nhất 1 token** (`content LIKE ?1 OR content LIKE ?2 ...`), sau đó **chấm điểm số token khớp** (`match_count`) trên C++ (hoặc trực tiếp trong SQL bằng `SUM(CASE WHEN content LIKE ?i THEN 1 ELSE 0 END) AS score`), lọc những dòng có `score >= min_required` (ví dụ `max(1, ceil(tokens.size() * 0.5))`), sắp xếp theo `score DESC, created_at_utc DESC`, lấy top `limit`.
   - Ví dụ với `"khung giờ học hiệu quả"` (5 token: `khung`, `giờ`, `học`, `hiệu`, `quả`): bản ghi `"Người dùng thường học hiệu quả nhất từ 19 giờ đến 21 giờ."` khớp **4/5 token (`80%`)** → lập tức được trả về đầu danh sách!
3. **Bổ sung unit test cho Ân:** Thêm các ca 4, 5, 6 vào test của `MemorySearchTool` để chống regression.

---

## 5. Final Regression & Build Hygiene Audit

Toàn bộ suite hồi quy chạy lại trên bản frozen (sau tất cả chỉnh sửa, không sửa bất kỳ dòng code nào):

| Kiểm tra | Kết quả | Chi tiết / Exit code |
|---|---|---|
| `tests/r06/regression` (`ctest` Release) | **13 / 13 PASS** | `33.78s`, `exit 0` |
| `tests/task013` | **2 / 2 PASS** | `exit 0` |
| `tests/core03` | **7 / 7 PASS** | `exit 0` |
| `verify_r13.py --mode mock --runs 2` (frozen exe) | **2 / 2 PASS (4/4 runs)** | `exit 0` |
| Compiler warning audit (`g++ -std=c++23 -Wall -Wextra -Wpedantic`) | **0 warnings / 0 errors** | Kiểm tra toàn bộ 10 file `.cpp` thuộc R06/R05 (bao gồm `deadline_extractor.cpp`) |
| `git diff --check` (19 file Nam R06/R05) | **PASS (exit 0)** | Không lỗi whitespace / conflict marker |
| Root `CMakeLists.txt` (`-DBUILD_TESTING=ON`) | **BLOCKED (external)** | `exit 1` — vẫn thiếu đúng 5 file test của Trần Hồng Anh (`CMakeLists.txt:330-399`: `tests/unit/test_task.cpp`, `tests/unit/test_scheduler.cpp`, `tests/unit/test_validator.cpp`, `tests/unit/test_tool_registry.cpp`, `tests/unit/test_agent_loop.cpp`). Không tự tạo stub theo `AGENTS.md`. |

---

## 6. So sánh 3 Cấu hình & Bộ Artifacts Báo cáo Học thuật

### 6.1. Bảng so sánh 3 cấu hình thực nghiệm

| Chỉ số | Config A: Local `qwen2.5:0.5b` (Baseline trước) | Config B: Kaggle `qwen3.8:27b` (Trước sửa `deadline_extractor.cpp`) | Config C: Kaggle `qwen3.8:27b` (Frozen Release — Sau sửa) | So sánh tách biệt nguyên nhân |
|---|---:|---:|---:|---|
| Số lượt Agent E2E | 12 (1 lượt/task) | 36 (3 lượt/task) | 36 (3 lượt/task) | B và C có điều kiện tương đương tuyệt đối |
| PASS (Strict) | `3 / 12` (**25.00%**) | `30 / 36` (**83.33%**) | **`33 / 36` (91.67%)** | **+58.33 pp** (A→B: đổi model); **+8.34 pp** (B→C: sửa prompt R05) |
| PARTIAL | `0 / 12` | `3 / 36` (`AGENT-02`) | `3 / 36` (`AGENT-02`) | Bất biến vì lỗi nằm ở `MemorySearchTool` của Ân |
| FAIL | `9 / 12` | `3 / 36` (`AGENT-06`) | **`0 / 36` (0.00%)** | `AGENT-06` chuyển từ `0/3 FAIL` → **`3/3 PASS`** |
| Task đạt PASS toàn phần | `3 / 12` | `10 / 12` | **`11 / 12`** | Chỉ còn duy nhất `AGENT-02` ở mức `PARTIAL` |
| LoopDetector trigger | `5 / 12` | `0 / 36` | `0 / 36` | Không còn lặp vô ích trên 27B |
| Mean Latency (ms) | `2,978.8` *(local CPU)* | `13,176.2` *(remote GPU + ngrok)* | `13,864.0` *(remote GPU + ngrok)* | Không so thuần tốc độ A vs B/C vì khác hạ tầng & network RTT |
| Median / P95 Latency (ms) | N/A | — | `10,077.5` / `37,757.5` | Phân bố lệch phải do payload lớn của `AGENT-08/09` |
| `LIVE-01..14` | — | `14 / 14 PASS` | **`14 / 14 PASS`** | Ổn định tuyệt đối |

> **Kiểm soát quan hệ nhân quả:**
> 1. **A → B (+58.33 pp):** Không chỉnh sửa source code; khác biệt đến từ việc thay đổi năng lực model (`0.5B` → `27B` có native tool calling & vision) đi kèm khác biệt môi trường chạy (local CPU vs Kaggle remote GPU).
> 2. **B → C (+8.34 pp, loại bỏ 100% FAIL):** Giữ nguyên model, endpoint, cấu hình `temperature=0.0`, `think=false`, evaluator và bộ test; biến thay đổi duy nhất là 3 dòng hướng dẫn ambiguity trong `src/agent/deadline_extractor.cpp` + build Release đóng băng → có bằng chứng trực tiếp rằng bản vá R05 sửa triệt để `AGENT-06` (0/3 → 3/3 PASS) và không gây regression trên 11 task còn lại.

### 6.2. Danh sách Artifacts đã xuất (Sanitized, gitignored)

Thư mục `docs/evidence/r06_frozen_verification/` gồm 15 tệp sẵn sàng đưa vào phụ lục báo cáo:
1. `manifest.json` — Thông tin Git, compiler, SHA-256 binary & 19 source files, runtime config đã ẩn secret.
2. `raw_results.json` — Dữ liệu thô đầy đủ của `LIVE-01..14`, `36` lượt `AGENT-01..12` và `10` ca diagnostic `MemorySearchTool`.
3. `summary.json` — Số liệu tổng hợp (strict pass rate, per-task mean/median/P95, 3-config comparison).
4. `measurements.csv` — Bảng đo 36 hàng chuẩn CSV để nhập Excel/LaTeX/Matplotlib.
5. `trajectories/` (11 tệp JSON đã sanitize cho Run 1): `AGENT-01_run1.json`, `AGENT-02_save_run1.json`, `AGENT-02_search_run1.json`, `AGENT-04_run1.json`, `AGENT-06_run1.json`, `AGENT-07_run1.json`, `AGENT-08_run1.json`, `AGENT-09_run1.json`, `AGENT-10_run1.json`, `AGENT-12_run1.json`, `LIVE-14_R06-T18_run1.json`.

---

## 7. Final Acceptance & Git Readiness Audit

### 7.1. Kiểm tra vệ sinh mã nguồn (Hygiene Check)

- **Accidental credentials / secrets:** **0 phát hiện** trong toàn bộ diff R06 và trong 15 tệp artifacts (không có password, không có `Authorization: Basic`, không có Base64 credential, không có ngrok URL thật).
- **Personal machine absolute paths:** **0 phát hiện** (`C:/Users/...`, `E:/AntiGravity/...`) trong toàn bộ diff source/test R06 và trong 15 tệp artifacts.
- **Line ending warning:** Git cảnh báo LF→CRLF khi thao tác với một số file (`agent_loop.h/.cpp`, `schedule_cli.cpp`, v.v.); `git diff --check` vẫn đạt `exit 0`.
- **Ảnh hưởng tới module khác:** Không sửa bất kỳ file nào của Anh, Huy hoặc Ân; tương thích API được giữ nguyên (`tests/task013` 2/2 PASS, `tests/core03` 7/7 PASS, `verify_r13.py` 2/2 PASS).

### 7.2. Phân loại thay đổi trong Working Tree (Trước phiên làm việc vs Mới bổ sung)

| Nhóm tệp | Nguồn gốc thay đổi | Owner | Hành động khuyến nghị |
|---|---|---|---|
| `include/client/llm_client.h`, `include/client/ollama_client.h`, `src/client/ollama_client.cpp`, `src/client/ollama_tool_chat.cpp` | Hỗn hợp: có chỉnh sửa nền trước phiên (config/TLS) + mới bổ sung backend factory (`local_ollama`/`kaggle_remote`), error handling, hardening | **Nam (R06)** | Đưa vào **Commit 1** |
| `include/agent/agent_loop.h`, `include/agent/loop_detector.h`, `src/agent/agent_loop.cpp` | Mới bổ sung Template Method (`observe`/`act`/`buildSystemPrompt`), canonical JSON `LoopDetector`, critical-threshold pre-execution guard | **Nam (R06)** | Đưa vào **Commit 2** |
| `src/main.cpp`, `src/agent/agent_cli.cpp`, `src/agent/schedule_cli.cpp` | Hỗn hợp: nền R05/R06 trước phiên + mới hoàn thiện UTF-8 Windows console, CLI flags, wiring `create_llm_client` | **Nam (R06/R05)** | Đưa vào **Commit 3** |
| `src/agent/deadline_extractor.cpp` | Hỗn hợp: nền R05 trước phiên + mới bổ sung quy tắc bắt buộc xác nhận deadline mơ hồ (`AGENT-06` fix) | **Nam (R05)** | Đưa vào **Commit 4** |
| `tests/ollama_client_smoke_test.cpp`, `tests/ollama_http_test.py`, `tests/r05/cli_test.py`, `tests/r06/cli_skill_test.py`, `tests/r06/r06_test.cpp`, `tests/r06/regression/CMakeLists.txt`, `tests/task025/agent_http_test.py` | Hỗn hợp: test nền + mới bổ sung toàn bộ regression test R06 (factory, Template Method subclass, LoopDetector stress, UTF-8, `R06-T18`) | **Nam (R06)** | Đưa vào **Commit 5** |
| `docs/agent_contract.md`, `docs/PROJECT_AUDIT_REPORT.md`, `docs/REMEDIATION_PLAN.md`, `docs/R06_REMEDIATION_REPORT.md`, `docs/R06_FINAL_ACCEPTANCE_REPORT.md`, `docs/R06_KAGGLE_VERIFICATION_REPORT.md`, `docs/R06_FROZEN_VERIFICATION_REPORT.md` | `agent_contract.md` có từ trước; 6 báo cáo audit/verification mới tạo | **Nam (Docs)** | Đưa vào **Commit 6** (chọn các báo cáo cần nộp) |
| `src/scheduler/scheduler.cpp`, `src/tools/ConflictCheckerTool.cpp`, `src/tools/ScheduleSolverTool.cpp`, `tests/core03/CMakeLists.txt` | **Đã tồn tại trước phiên** (không đụng chạm) | **Huy** | **KHÔNG** gộp vào commit của Nam |
| `src/tools/TaskLookupTool.cpp`, `CMakeLists.txt` | **Đã tồn tại trước phiên** (không đụng chạm) | **Anh / Dùng chung** | **KHÔNG** gộp vào commit của Nam (review riêng `CMakeLists.txt`) |
| `src/models/sqlite_task_repository.cpp`, `src/tools/web_search_tool.{h,cpp}`, `tests/web_search_tool_test.cpp` | **Đã tồn tại trước phiên** (không đụng chạm) | **Ân** | **KHÔNG** gộp vào commit của Nam |
| `.gitignore`, `benchmark/fixtures/`, `benchmark/r13/`, `kaggle/`, `docs/R09.md`, `docs/R10_Tool_Registry.md` | **Đã tồn tại trước phiên** (nền tích hợp) | **Dùng chung / Nhóm** | Tách review riêng trước khi stage |
| `CSC10003_study_schedule.ics`, `software_design_pattern_study.ics` | File output tạm sinh ra ở root repo | Generated temp | **TUYỆT ĐỐI KHÔNG COMMIT** (nên xóa sau khi review) |
| `docs/evidence/r06_frozen_verification/` | Bộ artifact dữ liệu kiểm chứng đã được `.gitignore` ẩn | Generated evidence | **KHÔNG COMMIT** (lưu nội bộ để làm báo cáo/slide) |

### 7.3. Đề xuất chia 6 Commit chuẩn Conventional Commits (Chưa thực thi Git)

1. **`feat(r06-client): support local_ollama and kaggle_remote factory with strict TLS validation`**
   - `include/client/llm_client.h`, `include/client/ollama_client.h`, `src/client/ollama_client.cpp`, `src/client/ollama_tool_chat.cpp`
2. **`feat(r06-agent): implement Template Method hooks and canonical JSON LoopDetector`**
   - `include/agent/agent_loop.h`, `include/agent/loop_detector.h`, `src/agent/agent_loop.cpp`
3. **`feat(r06-cli): wire backend config, UTF-8 console support and agent/schedule CLI`**
   - `src/main.cpp`, `src/agent/agent_cli.cpp`, `src/agent/schedule_cli.cpp`
4. **`fix(r05-deadline): require confirmation on relative or ambiguous deadlines`**
   - `src/agent/deadline_extractor.cpp`
5. **`test(r06): add backend factory, Template Method, LoopDetector and CLI regression tests`**
   - `tests/ollama_client_smoke_test.cpp`, `tests/ollama_http_test.py`, `tests/r05/cli_test.py`, `tests/r06/cli_skill_test.py`, `tests/r06/r06_test.cpp`, `tests/r06/regression/CMakeLists.txt`, `tests/task025/agent_http_test.py`
6. **`docs(r06): add audit, remediation, Kaggle and frozen verification reports`**
   - `docs/agent_contract.md`, `docs/PROJECT_AUDIT_REPORT.md`, `docs/REMEDIATION_PLAN.md`, `docs/R06_REMEDIATION_REPORT.md`, `docs/R06_FINAL_ACCEPTANCE_REPORT.md`, `docs/R06_KAGGLE_VERIFICATION_REPORT.md`, `docs/R06_FROZEN_VERIFICATION_REPORT.md`

---

## 8. Final Decision — Trả lời trực tiếp 10 câu hỏi chốt nghiệm thu

1. **Kết quả thực tế của 36 lượt Agent E2E là gì?**  
   - **33 / 36 PASS (`91.67%` strict success rate)**, **3 / 36 PARTIAL (`8.33%`)**, **0 / 36 FAIL (`0.00%`)**, **0 BLOCKED**. Mean latency `13,864.0 ms`, Median `10,077.5 ms`, P95 `37,757.5 ms`, mean steps `2.75`, mean tokens `2,892.2` (trên 30 lượt có `StepEvent`). Kết hợp `LIVE-01..14`: **14 / 14 PASS (100.0%)**.
2. **Bao nhiêu task đạt PASS cả 3 lượt?**  
   - **11 / 12 task** đạt PASS trọn vẹn 3/3 lượt (`AGENT-01, 03, 04, 05, 06, 07, 08, 09, 10, 11, 12`). Duy nhất `AGENT-02` đạt `0/3 PASS` (`3/3 PARTIAL`). Outcome reproducibility đạt **12/12 (100%)**.
3. **`AGENT-06` có thực sự ổn định sau khi sửa?**  
   - **Có.** Trên bản frozen Release, `AGENT-06` chuyển từ `0/3 FAIL` (Config B) sang **`3/3 PASS` (100%)** với `status=needs_confirmation`, `items=1`, `confirmations=1` đồng nhất cả 3 lượt, không tự bịa ngày cụ thể và không gây regression cho `AGENT-05` (`3/3 PASS`).
4. **`AGENT-02` còn hạn chế chính xác ở đâu?**  
   - Hạn chế nằm **100% ở thuật toán tìm kiếm trong `MemorySearchTool`** (`src/tools/memory_tool.cpp:311,322` thuộc phạm vi Đỗ Hồng Ân): dùng đúng 1 mệnh đề SQL `WHERE content LIKE '%<raw_query>%'` không tách từ khóa và không loại dấu câu. Probe 10 ca chứng minh SQLite storage, persistence sau restart và R06 `AgentLoop` orchestration đều hoạt động đúng 100%, nhưng truy vấn tự nhiên của LLM (`"khung giờ học hiệu quả"`) trả `0` dòng vì không phải chuỗi con liên tiếp nguyên văn.
5. **Có regression nào mới không?**  
   - **Không (0 regression).** `tests/r06/regression` **13/13 PASS**, `tests/task013` **2/2 PASS**, `tests/core03` **7/7 PASS**, `verify_r13.py --mode mock --runs 2` **2/2 PASS**, compiler warning audit **0 warnings/errors** trên 10/10 file Nam, và 11 task Agent còn lại giữ nguyên 100% kết quả so với trước khi sửa.
6. **Có còn lỗi thuộc R06 cần sửa ngay không?**  
   - **Không có lỗi mức blocker hay bug chức năng nào còn tồn tại trong phạm vi R06.** R06 đạt mức sẵn sàng hoàn toàn cho tích hợp toàn nhóm và demo trực tiếp. (Lưu ý: Linux/WSL ASan/UBSan vẫn cần chạy bổ sung trên máy Linux/WSL vì MSYS2 GCC 16 trên Windows không cấp `libasan`, đã ghi nhận rõ.)
7. **Có thể kết thúc phiên Kaggle chưa?**  
   - **Có thể kết thúc phiên Kaggle an toàn.** Toàn bộ dữ liệu `LIVE-01..14`, `36/36` lượt `AGENT-01..12`, `LIVE-12` vision, và 15 tệp artifact (`manifest.json`, `raw_results.json`, `summary.json`, `measurements.csv`, 11 trajectory JSON) đã được trích xuất, kiểm chứng và lưu bền vững tại `docs/evidence/r06_frozen_verification/`.
8. **Có thể commit riêng phần R06 chưa?**  
   - **Có, sẵn sàng review và commit có chọn lọc theo đúng 6 nhóm ở Mục 7.3** (chỉ `git add` đúng danh sách file thuộc Nam, giữ nguyên file của thành viên khác).
9. **Những file nào tuyệt đối không nên commit?**  
   - File `.ics` tạm sinh ra ở root: `CSC10003_study_schedule.ics`, `software_design_pattern_study.ics`.
   - Thư mục artifact dữ liệu sinh tự động: `docs/evidence/` (đã nằm trong `.gitignore`).
   - Toàn bộ file uncommitted của thành viên khác (`src/scheduler/scheduler.cpp`, `src/tools/ConflictCheckerTool.cpp`, `src/tools/ScheduleSolverTool.cpp`, `tests/core03/CMakeLists.txt` của Huy; `src/tools/TaskLookupTool.cpp` của Anh; `src/models/sqlite_task_repository.cpp`, `src/tools/web_search_tool.{h,cpp}`, `tests/web_search_tool_test.cpp` của Ân; và `CMakeLists.txt` cần thống nhất chung).
   - Mọi tệp `.env`, secret/password, hoặc thư mục build tạm.
10. **Những blocker nào cần thành viên khác xử lý?**  
    - **Trần Hồng Anh (Critical — Build & Benchmark):** Bổ sung hoặc cập nhật 5 file test bị thiếu trong root `CMakeLists.txt:330-399` để build toàn repo (`-DBUILD_TESTING=ON`) thành công; đồng bộ `benchmark/run_eval.cpp` với `create_llm_client(config)` và hoàn thiện bộ benchmark chính thức 10 task (4 dễ, 4 trung bình, 2 khó) + `FunctionalEvaluator`.
    - **Đỗ Hồng Ân (High — `AGENT-02` & Web Search):** Nâng cấp `MemorySearchTool` (`src/tools/memory_tool.cpp:311,322`) sang tìm kiếm theo tách từ khóa (keyword-scored fallback) để `AGENT-02` đạt 3/3 PASS; hoàn thiện và tích hợp `web_search_tool` thật (kiểm tra CA bundle/TLS).
    - **Trương Hoàng Huy (Medium — Scheduler & C++26):** Review/commit các chỉnh sửa đang nằm trong working tree của `scheduler.cpp`, `ConflictCheckerTool.cpp`, `ScheduleSolverTool.cpp` và xác nhận biên dịch C++26 ổn định trên toàn bộ cấu hình của nhóm.
