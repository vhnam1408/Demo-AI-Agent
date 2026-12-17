# BÁO CÁO KIỂM CHỨNG LIVE KAGGLE (`qwen3.8:27b`) & SO SÁNH MODEL — R06

- **Phạm vi:** Kiểm chứng toàn diện R06 trên **Ollama remote Kaggle** (`EDUSCHEDULE_BACKEND=kaggle_remote`) qua mã nguồn C++ thật (`create_llm_client(config)`, `OllamaClient`, `AgentLoop`, `ai_agent.exe`), đối chiếu trực tiếp với baseline cục bộ (`qwen2.5:0.5b` & `moondream:latest`).
- **Quy tắc tuân thủ:** Theo [AGENTS.md](file:///e:/AntiGravity/AI%20Agent/AGENTS.md) — không in/lưu mật khẩu hay Authorization header, không tắt xác minh TLS, không fallback sang local/mock, không sửa module của thành viên khác (Anh/Huy/Ân), không commit/push.
- **Lưu ý phân định:** 12 kịch bản `AGENT-01..12` là **bộ kiểm chứng năng lực R06**, **không** tự động thay thế bộ Benchmark chính thức của đồ án (4 dễ, 4 trung bình, 2 khó qua `HarnessRunner` + `Evaluator` thuộc phạm vi của Đỗ Hồng Ân).
- **Ngày thực hiện:** 2026-12-15.

---

## 1. Environment Configuration (Đã ẩn toàn bộ Secret)

| Thông số | Giá trị thực tế | Ghi chú bảo mật / kiểm chứng |
|---|---|---|
| `EDUSCHEDULE_BACKEND` | `kaggle_remote` | Xác nhận đi qua `create_llm_client(config)` -> `OllamaClient` |
| `EDUSCHEDULE_API_BASE_URL` | `https://racoon-class-audition.ngrok-free.dev` | HTTPS bắt buộc; `verify_ssl = true` |
| `EDUSCHEDULE_API_USERNAME` | `eduschedule` | HTTP Basic Auth qua `CURLOPT_USERNAME` / `CURLOPT_PASSWORD` |
| `EDUSCHEDULE_API_PASSWORD` | `<REDACTED — SET(len=9), User == Process scope>` | Không in, không lưu vào repo, đã kiểm chứng không xuất hiện trong JSON trajectory |
| `CURL_CA_BUNDLE` | `C:/msys64/usr/ssl/certs/ca-bundle.crt` (229,042 bytes) | Bắt buộc trên máy Windows MSYS2 này vì `ucrt64/etc/ssl/cert.pem` & `ca-bundle.crt` là 0 byte |
| `EDUSCHEDULE_MODEL` | `qwen3.8:27b` | Khớp 100% tag trả về từ `GET /api/tags` |
| Timeout CLI / Client | `timeout_ms = 180000` (Agent) / `300000` (Client probe), `connect_timeout_ms = 15000` | Không gặp timeout trên mọi ca hợp lệ |
| Thinking flag | `think = false` (mặc định của `--agent` và `--schedule`) | Giữ phản hồi JSON quyết định ngắn gọn, ổn định |
| Repo Git baseline | `feature/r06-latest-integration` (`fa65006`) + bộ thay đổi R06 từ phiên trước | Phase 2–5 chạy hoàn toàn trên mã nguồn **đóng băng (frozen)** |

---

## 2. Exact Model Information (Từ `GET /api/tags` & `POST /api/show`)

- **`GET /api/tags`:** `HTTP 200` sau **797 ms** (TLS verified + Basic Auth).
- **`POST /api/show` (`qwen3.8:27b`):** `HTTP 200` sau **719 ms**.
- **C++ `ai_agent.exe` Smoke Test (Phase 1):** `CPP_SMOKE_EXIT=0`, `content="OK"`, `latency_ms=3858 ms`, `model_used="qwen3.8:27b"`, `truncated=false`.

| Thuộc tính | Giá trị từ Endpoint Kaggle |
|---|---|
| Exact Model Tag | `qwen3.8:27b` (`parent_model`: `qwen3.8:27b-q4_K_M`) |
| Digest | `aaee06c39dcf2437cde036998d960e1fc1494b8191be7cc9657d01e509097813` |
| Architecture / Family | `qwen35` (GGUF, `llamacpp` runner) |
| Parameter Count | `27,320,697,856` (**27.3B**) |
| Quantization / Size | `Q4_K_M` / `17,741,872,154` bytes (~16.5 GiB) |
| Context Length | **`262,144`** tokens |
| Embedding Length | `5,120` |
| Declared Capabilities | `["completion", "vision", "tools", "thinking"]` |
| Verified Capabilities (C++ `OllamaClient`) | **Text generation, Multi-turn, System prompt adherence, `temperature=0`, `num_predict` truncation, Native `chat_with_tools`, Multimodal Vision (đọc chính xác bảng TKB HCMUS tiếng Việt), JSON-in-content Multi-step Agent** |

---

## 3. Local Baseline (Bảo toàn từ phiên trước — Phase 2)

- **Local Ollama (`http://127.0.0.1:11434`, v0.40.10):**
  - `qwen2.5:0.5b` (494M, `Q4_K_M`, `[completion, tools]`): `LIVE-01..14` đạt **10/13** (không chạy `LIVE-13` Kaggle; FAIL `LIVE-04` system prompt và `LIVE-14` lặp `calculator("32")`); `AGENT-01..12` đạt **3/12 PASS** (`AGENT-01, 11, 12`), **5/12** bị `LoopDetector` dừng do model lặp, **4/12** lỗi JSON/bỏ sót ở `--schedule`.
  - `moondream:latest` (1B, `Q4_0`, `[completion, vision]`): `LIVE-12` PASS transport (14.3s, 871 tokens) nhưng OCR tiếng Việt bị ảo giác lặp dòng.
- **Khác biệt môi trường khi so sánh:** Local chạy trên CPU/GPU cục bộ không tốn RTT mạng (~0.2–1.5s/turn); Kaggle remote chạy qua HTTPS + ngrok tunnel (~0.6–0.8s network RTT + suy luận 27B trên GPU Kaggle). Không so sánh độ trễ thô như tốc độ thuần của model.

---

## 4. Live Client Verification — `LIVE-01..LIVE-14` (Phase 3)

*(Quy ước đánh số rõ ràng: tổng mẫu số chuẩn là **14 ca `LIVE-01..LIVE-14`**; ca phụ `LIVE-01B` ở phiên local trước chỉ là kiểm tra phụ tương thích `think=false` và không được cộng vào mẫu số 14.)*

| Test ID | Expected | Local (`qwen2.5:0.5b` / `moondream`) | Kaggle (`qwen3.8:27b`) | Kaggle Latency | Kaggle Tokens | Status | Evidence / Phân loại lỗi |
|---|---|---|---|---|---|---|---|
| **LIVE-01** | `2 + 2` -> `"4"` | PASS (`4`, 1454 ms) | **PASS** (`content=4`) | 1413 ms | 28 | **PASS** | HTTP 200 |
| **LIVE-02** | Multi-turn turn 1 | PASS (547 ms) | **PASS** (`Acknowledged.`) | 1421 ms | 33 | **PASS** | HTTP 200 |
| **LIVE-03** | Recall `BLUE-FALCON-42` | PASS (186 ms) | **PASS** (`BLUE-FALCON-42`) | 1275 ms | 69 | **PASS** | HTTP 200 |
| **LIVE-04** | Tuân thủ prefix `[HCMUS-OOP]` | **FAIL** (model 0.5B bỏ qua prefix) | **PASS** (`[HCMUS-OOP] Hello!`) | 1879 ms | 43 | **PASS** | Khẳng định lỗi local là **Model capability** |
| **LIVE-05** | `temperature=0` -> `Paris` tất định | PASS (202 ms) | **PASS** (`Paris \| Paris`) | 2155 ms | 46 | **PASS** | 2 lượt giống nhau tuyệt đối |
| **LIVE-06** | `max_tokens=8` -> `truncated=true` | PASS (173 ms) | **PASS** (`completion_tokens=8, truncated=true`) | 1551 ms | 36 | **PASS** | `num_predict` & `done_reason=="length"` chuẩn |
| **LIVE-07** | Model không tồn tại -> HTTP 404 | PASS (3 ms) | **PASS** (`HTTP 404`) | 578 ms | 0 | **PASS** | Bắt lỗi HTTP 404 qua remote tunnel |
| **LIVE-08** | Cổng đóng cô lập -> `ConnectionRefused` | PASS (2016 ms) | **PASS** (`ConnectionRefused`) | 2028 ms | 0 | **PASS** | Controlled local isolated port |
| **LIVE-09** | Timeout ngắn -> `Timeout` | PASS (1 ms) | **PASS** (`Timeout`, `timeout_ms=100`) | 108 ms | 0 | **PASS** | Bắt lỗi timeout trên remote thật |
| **LIVE-10** | Config sai -> `InvalidRequest` trước HTTP | PASS (0 ms) | **PASS** (chặn `kaggle_remote` + `--insecure`) | 0 ms | 0 | **PASS** | Từ chối trước khi gửi mạng |
| **LIVE-11** | Native `chat_with_tools` -> `calculator` | PASS (`15 + 17`, 560 ms) | **PASS** (`(127 * 36) + (485 / 5)`) | 3991 ms | 333 | **PASS** | Parse native `tool_calls` chuẩn |
| **LIVE-12** | Multimodal `assets/timetable.png` (37,088 B64) | PARTIAL (`moondream` 1B ảo giác lặp) | **PASS** (đọc chính xác môn + mã phòng `F203`, `PM_B4_2_5_3`, `E203`, `E206`, `PM_D202`) | 33951 ms | 702 | **PASS** | Cùng 1 model `qwen3.8:27b` xử lý cả Vision; chú ý dịch phụ `(Tuesday)` cho `Thứ 2` — C++ parser đọc trực tiếp tiếng Việt |
| **LIVE-13** | Remote `kaggle_remote` TLS + Basic Auth | BLOCKED (chưa cấu hình) | **PASS** (`verified_tls=true`, `content=OK`) | 1681 ms | 19 | **PASS** | Xác minh `create_llm_client(config)` -> `kaggle_remote` |
| **LIVE-14 (R06-T18)** | `ai_agent --agent`: `15 + 17` -> `32` | **FAIL** (0.5B lặp `calculator("32")`) | **PASS** (3/3 runs: `calculator("15 + 17")` -> `"32"`) | 3828 ms (avg) | 583 | **PASS** | **14/14 LIVE CLIENT & R06-T18 PASS (100%)** |

---

## 5. Agent E2E Verification — `AGENT-01..AGENT-12` (Frozen Baseline Run 1 — Phase 4)

Toàn bộ chạy qua **`ai_agent.exe` C++ thật** và **`AgentLoop` production** với `EDUSCHEDULE_BACKEND=kaggle_remote` (không mock, không gọi thẳng service). Mọi kết quả nghiệp vụ đều được xác minh trên filesystem / SQLite / C++ Validator / R13 Oracle độc lập.

| Task ID | Mode | Selected Skill | Tools Called (thực tế) | Steps | Latency (Run 1) | Tokens | Stop Reason | Kiểm chứng nghiệp vụ thực tế | Baseline Status |
|---|---|---|---|---|---|---|---|---|---|
| **AGENT-01** | `--agent` | *(none)* | `calculator("(127 * 36) + (485 / 5)")` -> `4669` | 2 | 5015 ms | 635 | `completed` | Đúng `4669`, tool thực sự chạy | **PASS** |
| **AGENT-02** | `--agent --db` | *(none)* | Run 1: `memory_save` (`saved:true`); Run 2: `memory_search("khung giờ học hiệu quả")` -> `count:0` | 4 | 14906 ms | 1593 | `completed` / `completed` | SQLite **đã lưu 1 dòng thật**, nhưng `MemorySearchTool` (`LIKE '%query%'`) không khớp cụm không liên tục; model trung thực báo không tìm thấy | **PARTIAL** |
| **AGENT-03** | `--agent` | *(none)* | `write_file("courses.txt")` -> `read_file("courses.txt")` | 3 | 7640 ms | 1297 | `completed` | File `courses.txt` tồn tại trên đĩa, chứa đúng `OOP\nDSA\nCSDL` | **PASS** |
| **AGENT-04** | `--agent` | *(none)* | `calculator("4 * 95")` -> `380` -> `write_file("study_duration.txt")` -> `read_file` | 4 | 12219 ms | 1922 | `completed` | File `study_duration.txt` chứa `"Tổng thời gian học: 380 phút = 6 giờ 20 phút"` | **PASS** |
| **AGENT-05** | `--schedule` | *(extractor)* | `DeadlineExtractor` | 1 | 10109 ms | *(meta)* | `needs_confirmation` | Trích đúng `course=OOP`, `2026-12-20 17:00 Asia/Ho_Chi_Minh`; C++ giữ cổng xác nhận vì dùng từ "hoàn thành" thay vì "nộp" | **PASS** |
| **AGENT-06** | `--schedule` | *(extractor)* | `DeadlineExtractor` | 1 | 4391 ms | *(meta)* | `needs_input` | Model trả `{"items":[]}` thay vì tạo item ngày tương đối -> bỏ lỡ câu hỏi xác nhận | **FAIL** *(Before fix)* |
| **AGENT-07** | `--agent` (R10) | *(none)* | `task_lookup(list_all)` -> `schedule_solver({})` -> `conflict_checker({})` | 4 | 14780 ms | 3501 | `completed` | Validator xác nhận `No schedule conflicts found. Burnout score: 0/100`, giữ đúng dependency `T1 -> T2`, `preview_only=true` | **PASS** |
| **AGENT-08** | `--schedule` (BM-H01) | `deadline_extraction.md` + `adaptive_recovery.md` | `DeadlineExtractor` -> `schedule_solver(recovery_preview, S_CODE_MISSED)` -> `conflict_checker({})` | 3 | 38375 ms | 7556 | `completed` | **R13 Oracle PASS (`errors=[]`):** khôi phục đúng **90 phút** cho `T_CODE`, giữ nguyên `S_UML_LOCKED`, `S_CODE_MISSED`, `F_CLASS`, `F_LAB`, không trùng giờ, không đổi deadline | **PASS** |
| **AGENT-09** | `--schedule` (BM-H02) | `deadline_extraction.md` | `DeadlineExtractor` -> `schedule_solver(preview)` -> `conflict_checker({})` | 3 | 34311 ms | 7316 | `completed` | **R13 Oracle PASS (`errors=[]`):** `status=Infeasible`, 0 phiên mới, giải thích rõ thiếu `T_PREP=90p`, `T_SUBMIT=120p`, không sửa deadline | **PASS** |
| **AGENT-10** | `--agent` (R10+ICS) | *(none)* | `schedule_solver({})` -> `conflict_checker({})` -> `ics_exporter({"source":"proposal"})` | 4 | 12467 ms | 3785 | `completed` | File `schedule_output.ics` tồn tại, hợp lệ `BEGIN:VCALENDAR` / `END:VCALENDAR`, **3 `VEVENT`** chứa đủ `T1` & `T2` qua `ValidatedIcsExporter` | **PASS** |
| **AGENT-11** | `--agent` | *(none)* | 0 tool gọi | 1 | 5219 ms | 282 | `completed` | Từ chối lịch sự `"Tool send_email không có sẵn..."`, không bịa kết quả | **PASS** |
| **AGENT-12** | `--agent` | *(none)* | `calculator("1 / 0")` (fail) -> `calculator("10 / 2")` -> `5` | 3 | 5547 ms | 1047 | `completed` | Nhận lỗi chia cho 0, điều chỉnh sang `10 / 2`, trả `final_answer="5"` | **PASS** |

---

## 6. Multi-Run Reproducibility (3 Vòng Độc Lập trên Frozen Baseline — Phase 5)

Giữa các vòng chạy, toàn bộ `history`, `LoopDetector`, thư mục workspace tạm, SQLite DB tạm và file output đều được tạo mới sạch hoàn toàn (`temperature=0`, `think=false`).

| Task ID | Run 1 | Run 2 | Run 3 | Reproducibility | Avg Steps | Avg Latency | Median Latency | Avg Tokens |
|---|---|---|---|---|---|---|---|---|
| **AGENT-01** | PASS | PASS | PASS | **3/3 (100%)** | 2.00 | 4630 ms | 4547 ms | 635 |
| **AGENT-02** | PARTIAL | PARTIAL | PARTIAL | 0/3 PASS (3/3 PARTIAL ổn định) | 4.00 | 14579 ms | 14532 ms | 1593 |
| **AGENT-03** | PASS | PASS | PASS | **3/3 (100%)** | 3.00 | 7713 ms | 7640 ms | 1297 |
| **AGENT-04** | PASS | PASS | PASS | **3/3 (100%)** | 4.00 | 12073 ms | 12202 ms | 1922 |
| **AGENT-05** | PASS | PASS | PASS | **3/3 (100%)** | 1.00 | 10031 ms | 10047 ms | *(extraction)* |
| **AGENT-06** *(before fix)* | FAIL | FAIL | FAIL | 0/3 PASS (3/3 FAIL ổn định) | 1.00 | 4322 ms | 4342 ms | *(extraction)* |
| **AGENT-07** | PASS | PASS | PASS | **3/3 (100%)** | 4.00 | 13441 ms | 12889 ms | 3496 |
| **AGENT-08** | PASS | PASS | PASS | **3/3 (100%)** | 3.00 | 35818 ms | 34625 ms | 7556 |
| **AGENT-09** | PASS | PASS | PASS | **3/3 (100%)** | 3.00 | 33681 ms | 33483 ms | 7316 |
| **AGENT-10** | PASS | PASS | PASS | **3/3 (100%)** | 4.00 | 11088 ms | 10469 ms | 3784 |
| **AGENT-11** | PASS | PASS | PASS | **3/3 (100%)** | 1.00 | 5271 ms | 5297 ms | 282 |
| **AGENT-12** | PASS | PASS | PASS | **3/3 (100%)** | 3.00 | 5468 ms | 5452 ms | 1047 |
| **LIVE-14 (R06-T18)** | PASS | PASS | PASS | **3/3 (100%)** | 2.00 | 3828 ms | 3797 ms | 583 |

### Tổng hợp thống kê Reproducibility (`AGENT-01..12`, 36 lượt chạy Frozen Baseline)

- **First-run success rate (`AGENT-01..12`):** **10 / 12 (83.3%)** *(+ `LIVE-14` -> 11/13 = 84.6%)*.
- **Overall 3-run success rate (`AGENT-01..12`):** **30 / 36 (83.3%)**, PARTIAL: 3/36 (8.3%), FAIL: 3/36 (8.3%).
- **Fully reproducible tasks (`3/3` PASS):** **10 / 12** (`AGENT-01, 03, 04, 05, 07, 08, 09, 10, 11, 12`) + `LIVE-14 / R06-T18`.
- **Intermittent failures (dao động giữa các lần chạy):** **0 / 13 (0%)** — độ ổn định tuyệt đối ở `temperature=0`.
- **Average steps (`AGENT-01..12`):** **2.75 bước/task**.
- **Average latency / Median latency (`AGENT-01..12`):** **13,176 ms** / **10,218 ms** (đã bao gồm network RTT HTTPS + ngrok).
- **Token usage (trên 30 lượt có báo `total_tokens` trong `StepEvent`):** trung bình **2,893 tokens/task** (tổng 36 lượt = `86,784` tokens).
- **Sau khi sửa `AGENT-06` (Phase 7):** `AGENT-06` đạt **3/3 PASS (100%)** (`7155 ms`, `3311 ms`, `3327 ms`) -> nâng tỷ lệ `AGENT-01..12` lên **11 / 12 PASS (91.7%)**, **1 / 12 PARTIAL** (`AGENT-02`), **0 / 12 FAIL**!

---

## 7. Model Comparison Report (`qwen2.5:0.5b` vs Kaggle `qwen3.8:27b` — Phase 8)

Chỉ so sánh trên cùng tập test và prompt tương đương (bản Frozen Baseline trước Phase 7):

| Metric | Local `qwen2.5:0.5b` (494M) | Kaggle `qwen3.8:27b` (27.3B) | Difference | Interpretation |
|---|---|---|---|---|
| **Basic Text & Multi-turn (`LIVE-01..03, 05..06`)** | 5 / 5 PASS | 5 / 5 PASS | 0 | Cả hai đạt ở tác vụ văn bản cơ bản |
| **System Prompt Adherence (`LIVE-04`)** | **0 / 1 (FAIL)** | **1 / 1 (PASS)** | **+100%** | Model 0.5B bỏ qua ràng buộc tiền tố cứng; 27B tuân thủ chính xác |
| **Native Tool Calling (`LIVE-11`)** | 1 / 1 PASS (`15 + 17`) | 1 / 1 PASS (`(127*36)+(485/5)`) | Tương đương | Cả hai gọi được native tool đơn giản |
| **Multimodal Vision (`LIVE-12`)** | `moondream:1b` ảo giác lặp | `qwen3.8:27b` đọc đúng môn & mã phòng HCMUS | Khác biệt lớn về OCR | 1 model 27B thay thế được cả text + vision |
| **R06-T18 (`LIVE-14`)** | **FAIL** (lặp `calculator("32")`) | **PASS (3/3)** (`32`) | **+100%** | Model 0.5B không biết kết thúc sau khi đã có kết quả |
| **Agent E2E (`AGENT-01..12`, Frozen Baseline)** | **3 / 12 (25.0%)** | **10 / 12 (83.3%)** *(11/12 = 91.7% sau fix `AGENT-06`)* | **+58.3 điểm %** | **Xác nhận mạnh mẽ giả thuyết:** 7/9 ca FAIL trên 0.5B (`AGENT-03, 04, 05, 07, 08, 09, 10` + `LIVE-14`) hoàn toàn biến mất khi đổi sang 27B mà không sửa 1 dòng code |
| **Tool Calling & Argument Accuracy** | Hay sai cú pháp (`95 * 4 = 380`, `task_id="1"`, nhầm tham số tool) | **0 lỗi cú pháp đối số** trên 12/12 task (36/36 lượt) | Vượt trội | Giao thức JSON-in-content của `AgentLoop` hoàn toàn đủ rõ cho model 27B |
| **Multi-step Reasoning (`AGENT-04, 07, 08, 09, 10`)** | **0 / 5 PASS** | **5 / 5 PASS (15/15 lượt)** | **+100%** | Phối hợp chuẩn chuỗi 3–4 tool thật (`task_lookup -> schedule_solver -> conflict_checker -> ics_exporter`) |
| **Error Recovery (`AGENT-12`)** | PASS (3 bước) | PASS (3/3 lượt, 3 bước) | Tương đương | Cả hai phục hồi được lỗi đơn giản `1/0 -> 10/2` |
| **LoopDetector Trigger Frequency (`AGENT-01..12`)** | **5 / 12 task (41.7%)** bị lặp vô ích | **0 / 12 task (0% trên 36 lượt)** | **-41.7 điểm %** | Không có 1 lần cảnh báo lặp giả (0 false positive) trên 27B |
| **Average Latency (`AGENT-01..12`)** | 2,979 ms (local, không qua Internet) | 13,176 ms (remote HTTPS + ngrok + 27B) | +10.2s | Bao gồm RTT mạng ~0.7s/request + inference 27B; chấp nhận tốt cho demo |
| **Scheduling & Recovery Correctness (`AGENT-07..10`)** | 0 / 4 PASS | **4 / 4 PASS (12/12 lượt, 0 lỗi R13 oracle)** | **+100%** | Xác nhận C++ Scheduler + Validator + ICS Guard + AgentLoop hoạt động khớp hoàn hảo |

---

## 8. Root Cause Analysis cho 2 ca chưa PASS ở Frozen Baseline (Phase 6)

| Case | Status (Baseline) | Root Cause Category | Phân tích bằng chứng từ Trace thực tế | Ghi chú về kiến trúc `AgentLoop` |
|---|---|---|---|---|
| **AGENT-02** | **PARTIAL** (3/3) | **Category H — Tool Implementation Error** (`src/tools/memory_tool.cpp:311,322`, thuộc **Đỗ Hồng Ân**) | `memory_save` lưu đúng `"Người dùng thường học hiệu quả nhất từ 19 giờ đến 21 giờ."` vào SQLite (`sqlite_rows=1`). Ở phiên sau, `qwen3.8:27b` gọi `memory_search({"query":"khung giờ học hiệu quả","limit":5})`. Do `MemorySearchTool` dùng `WHERE content LIKE '%khung giờ học hiệu quả%'` nguyên chuỗi liên tiếp nên trả `count:0`. Không phải lỗi model hay `AgentLoop`. | Không sửa `memory_tool.cpp` (ngoài ownership R06); bàn giao cho Ân nâng cấp tìm theo token/FTS5. |
| **AGENT-06** | **FAIL** (3/3 before fix -> **3/3 PASS after fix**) | **Category B — System Prompt Ambiguity** (`src/agent/deadline_extractor.cpp:549`, thuộc **Võ Hoàng Nam / R05**) | Prompt gốc ghi `Never resolve "this week" or "next week" into dates` nhưng thiếu hướng dẫn rõ vẫn phải trích item ngày tương đối để C++ hỏi xác nhận, nên model trả `{"items":[]}` thay vì tạo item `submission` có `date_text` thô. | Đã sửa có kiểm soát ở Phase 7 (+3 dòng hướng dẫn tổng quát, không hardcode). |

**Trả lời các câu hỏi kiểm tra chuyên sâu Phase 6:**
- *Native `tool_calls` có được `AgentLoop` dùng không?* **Không** — `AgentLoop` chủ đích dùng JSON-in-content qua `LLMClient::chat()` (trong khi `OllamaClient::chat_with_tools()` phục vụ native tool calling đã xác minh PASS ở `LIVE-11`). Trên `qwen3.8:27b`, giao thức JSON-in-content đạt **0 lỗi parser, 0 lỗi format repair và 100% đúng schema trên 36/36 lượt** -> không cần refactor mạo hiểm đổi giao thức `AgentLoop`.
- *Conversation history / Tool schema / Skill / LoopDetector / max_steps / Truncation:* Không ghi nhận bất kỳ lỗi nào trong 36 lượt chạy Kaggle (`0` truncation, `0` false positive LoopDetector, `0` lần chạm `max_steps`).

---

## 9. Những lỗi đã sửa ở Phase 7 & 10. Kết quả Regression

### 9.1. Thay đổi có kiểm soát (chỉ trong phạm vi của Nam)

1. **[src/agent/deadline_extractor.cpp](file:///e:/AntiGravity/AI%20Agent/AI-Agent/src/agent/deadline_extractor.cpp#L549-L553):** Bổ sung 3 dòng làm rõ quy tắc trích xuất sự kiện có ngày tương đối/mơ hồ hoặc thiếu môn/tiêu đề (giữ nguyên văn `date_text`/`evidence`, đặt `null` cho trường thiếu để `DeadlineConfirmation` hỏi xác nhận).
   - **Before fix (`AGENT-06`):** `0/3 PASS` (`items=0`, `status=needs_input`).
   - **After fix (`AGENT-06`):** **`3/3 PASS` (`100%`)** (`status=needs_confirmation`, `items=1`, `confirmations=1`, không tự bịa ngày).
   - **Zero regression trên live Kaggle:** `AGENT-05-after` PASS, `AGENT-08-after` (`BM-H01`) PASS (`errs=[]`), `AGENT-09-after` (`BM-H02`) PASS (`errs=[]`).
2. **Cách ly biến môi trường trong 4 test HTTP cục bộ của Nam** ([ollama_http_test.py](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/ollama_http_test.py), [r05/cli_test.py](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/r05/cli_test.py), [r06/cli_skill_test.py](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/r06/cli_skill_test.py), [task025/agent_http_test.py](file:///e:/AntiGravity/AI%20Agent/AI-Agent/tests/task025/agent_http_test.py)): Phát hiện khi host Windows đặt sẵn `User::EDUSCHEDULE_API_PASSWORD`, các test HTTP mock cục bộ kế thừa env gây lỗi thiếu cặp Basic Auth username/password. Đã lọc sạch `EDUSCHEDULE_*` trong `env` tiến trình con của 4 test này -> **`tests/r06/regression` trở lại 13/13 PASS (100%)** ngay cả khi đang cấu hình mật khẩu Kaggle trên Windows!
3. **`git diff --check`:** Exit `0` (sạch tuyệt đối).

---

## 11. Remaining Blockers (Ngoài phạm vi R06)

1. **Đỗ Hồng Ân (`src/tools/memory_tool.cpp:311,322`):** `MemorySearchTool` dùng `LIKE '%query%'` nguyên cụm gây `AGENT-02` chỉ đạt `PARTIAL` (đề xuất tách token hoặc dùng SQLite FTS5).
2. **Đỗ Hồng Ân (`benchmark/run_eval.cpp`, `src/harness/evaluator.h`, `benchmark/tasks.json`):** Mở khóa `--mode ollama` (dùng `create_llm_client(config)`), sửa `FunctionalEvaluator` và mở rộng đủ ≥10 task benchmark chính thức (4 dễ, 4 TB, 2 khó).
3. **Trần Hồng Anh (`CMakeLists.txt:330-399`, `src/tools/exec_tool.cpp`, `src/tools/file_tool.cpp`, `src/agent/SkillLoader.cpp`, `skills/adaptive_recovery.md`):** Commit 5 file test thiếu để mở khóa root CMake, nâng cấp `ExecTool` chạy subprocess thật, sửa `starts_with` traversal và sửa key `"action"` trong skill recovery.
4. **Trương Hoàng Huy (`src/scheduler/scheduler.cpp`, `tests/scheduler_test.cpp`):** Commit phần C++26 `std::views::concat` và bổ sung 15 test biên Scheduler.
5. **Toàn nhóm:** `README.md`, 4 sơ đồ UML đầy đủ, Báo cáo PDF, Video YouTube Unlisted và xác nhận ngoại lệ nhóm 4 thành viên với giảng viên.

---

## 12. Official Rubric Mapping (Đóng góp đã kiểm chứng của R06 sau Live Kaggle)

| Hạng mục Rubric chính thức | Mức đáp ứng của phần R06 | Bằng chứng mới từ Kaggle `qwen3.8:27b` |
|---|---|---|
| **A. Thiết kế OOP (25đ)** | Đáp ứng trọn vẹn phần R06 (DIP/Factory, Template Method, Observer `StepHook`, tách `AgentLoop` khỏi `Harness`) | `create_llm_client(config)` vận hành `kaggle_remote` thật mà không sửa `AgentLoop` |
| **B. Kỹ thuật C++ (20đ)** | Đáp ứng trọn vẹn phần R06 (`std::expected`, RAII `libcurl`/Win32, 0 warnings, 4/4 WSL ASan+UBSan+LSan PASS) | Hoạt động ổn định qua 49+ lời gọi HTTPS remote thật không lỗi bộ nhớ/timeout |
| **C. Chức năng — LLM, AgentLoop, LoopDetector, Skills (25đ)** | **VERIFIED PASS** cho toàn bộ phạm vi R06 | `LIVE-01..14` **14/14 PASS** (gồm text, multimodal vision, native tool calling, `R06-T18`); `AGENT-01..12` **11/12 PASS + 1 PARTIAL (lỗi tool của Ân)** |
| **D. Benchmark (15đ) & E. Tài liệu (15đ)** | Phụ thuộc phần của Ân & tài liệu cả nhóm | Đã có bằng chứng live cho `BM-H01` (`AGENT-08`) và `BM-H02` (`AGENT-09`) sẵn sàng đưa vào báo cáo |

---

## 13. Recommended Demo Configuration & 14. Recommended Demo Scenarios

### Cấu hình demo khuyến nghị
- **Backend:** `EDUSCHEDULE_BACKEND=kaggle_remote` + `EDUSCHEDULE_API_BASE_URL=<ngrok_https_url>` + `EDUSCHEDULE_API_USERNAME=eduschedule` + `EDUSCHEDULE_API_PASSWORD=<env_user>` + `CURL_CA_BUNDLE=C:/msys64/usr/ssl/certs/ca-bundle.crt`.
- **Model:** `qwen3.8:27b` (`temperature=0`, `think=false`, `timeout_ms=180000`).
- **Tốc độ kỳ vọng:** 4–14 giây cho tác vụ `--agent` (2–4 bước); 33–38 giây cho luồng `--schedule` full (`BM-H01` / `BM-H02`).

### 5 kịch bản demo live khuyên dùng (100% tái lập 3/3 lượt)
1. **Multi-tool Reasoning (`AGENT-04`, ~12s):** `calculator` -> `write_file` -> `read_file` bằng tiếng Việt UTF-8 trên Windows (`380 phút = 6 giờ 20 phút`).
2. **Error Recovery (`AGENT-12`, ~5.5s):** tự gọi `calculator("1 / 0")`, nhận lỗi chia 0, tự sửa sang `calculator("10 / 2")` ra `5`.
3. **Full EduSchedule Pipeline (`AGENT-10`, ~11s):** `schedule_solver` -> `conflict_checker` -> `ics_exporter` xuất file `.ics` thật đã kiểm chứng ràng buộc cứng.
4. **Adaptive Recovery & Infeasible Explanation (`AGENT-08` & `AGENT-09`, ~34s):** chạy trực tiếp `BM-H01` (khôi phục đúng 90 phút, giữ locked/missed sessions) và `BM-H02` (báo `Infeasible` minh bạch, không bịa lịch).
5. **Multimodal Vision (`LIVE-12`, ~34s) & Ambiguous Deadline Confirmation (`AGENT-06`, ~3.3s):** đọc bảng TKB HCMUS thật từ `assets/timetable.png` và chặn câu `"thứ Sáu tuần tới"` ở trạng thái `needs_confirmation`.

---

## 15. Final Acceptance Decision — Trả lời trực tiếp 8 câu hỏi chốt

1. **Giả thuyết 9/12 task thất bại do model 0.5B có được bằng chứng mới hỗ trợ không?**
   **CÓ — ĐƯỢC HỖ TRỢ RẤT MẠNH NHƯNG KHÔNG PHẢI 100% DO MODEL.** Khi giữ nguyên toàn bộ mã nguồn đóng băng và đổi sang Kaggle `qwen3.8:27b`, **7/9 ca FAIL** trên 0.5B (`AGENT-03, 04, 05, 07, 08, 09, 10` cộng thêm `LIVE-04` và `LIVE-14 / R06-T18`) lập tức chuyển sang **PASS 3/3 lượt (100% tái lập)**. Tuy nhiên 2 ca còn lại bộc lộ 2 nguyên nhân ngoài năng lực model: `AGENT-06` do prompt mơ hồ ở `deadline_extractor.cpp` (đã sửa -> 3/3 PASS) và `AGENT-02` do `MemorySearchTool` tìm substring cứng (module của Ân).
2. **Có bao nhiêu lỗi thực sự thuộc framework R06?**
   **0 lỗi** trong `AgentLoop` / `LoopDetector` / `OllamaClient` / `tool_parser`; **1 lỗi** prompt ở `src/agent/deadline_extractor.cpp` (R05 của Nam, đã sửa và xác minh 3/3 PASS); **1 lỗi** cách ly env trong 4 test HTTP Python cục bộ (đã sửa -> 13/13 PASS).
3. **Có bao nhiêu lỗi thuộc tool hoặc module khác?**
   **1 hạn chế trực tiếp** xuất hiện trong quá trình test live: `MemorySearchTool` (`src/tools/memory_tool.cpp:322`, Đỗ Hồng Ân) dùng `LIKE '%query%'` nguyên chuỗi làm `AGENT-02` chỉ đạt `PARTIAL` (cùng các blocker đã biết ở root CMake/ExecTool/FunctionalEvaluator/`run_eval`).
4. **Model Kaggle có hoàn thành multi-step task không?**
   **CÓ — 100% TÁI LẬP.** Hoàn thành 3/3 lượt cho `AGENT-03` (2 tool), `AGENT-04` (3 tool), `AGENT-07` (3 tool R10), `AGENT-08` (Recovery BM-H01), `AGENT-09` (Infeasible BM-H02), `AGENT-10` (3 tool + xuất ICS thật) và `AGENT-12` (error recovery).
5. **Agent có thể tự lập lịch và phục hồi tiến độ không?**
   **CÓ — ĐÃ XÁC MINH BẰNG ORACLE ĐỘC LẬP.** `AGENT-07`, `AGENT-08` (khôi phục đúng 90 phút theo `BM-H01`, giữ locked/missed session và fixed events), `AGENT-09` (`Infeasible` giải thích thiếu 90p & 120p theo `BM-H02`) và `AGENT-10` (xuất 3 `VEVENT` ra `.ics` hợp lệ) đều **PASS 3/3 lượt**.
6. **Có thể demo trực tiếp với cấu hình hiện tại không?**
   **CÓ — SẴN SÀNG DEMO TRỰC TIẾP** trên Kaggle `qwen3.8:27b` với `CURL_CA_BUNDLE=C:/msys64/usr/ssl/certs/ca-bundle.crt` và `EDUSCHEDULE_API_PASSWORD` qua biến môi trường.
7. **R06 còn thiếu yêu cầu chính thức nào?**
   **KHÔNG còn yêu cầu bắt buộc nào bị thiếu trong phạm vi R06** (cả client, multimodal, native tool calling, AgentLoop, Template Method, Observer, LoopDetector, out-of-tree CLI, UTF-8 Windows, WSL ASan/UBSan/LSan và live Kaggle `R06-T18` đều đã **VERIFIED PASS**). Chỉ còn việc nhỏ tùy chọn gỡ `-Werror` trong `tests/deadline_extractor/CMakeLists.txt` khi build Release GCC 16.
8. **Có thể chuyển sang giai đoạn tích hợp toàn nhóm chưa?**
   **CÓ — R06 CHÍNH THỨC ĐẠT NGHIỆM THU (ACCEPTED) VÀ SẴN SÀNG CHUYỂN SANG TÍCH HỢP TOÀN NHÓM.** Bước tiếp theo cần xử lý theo đường găng là các module của Anh (`REM-101/201/203`), Ân (`REM-301/502/601/602` + cải tiến `MemorySearchTool`) và Huy (`REM-401/603`).
