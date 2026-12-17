# Hướng dẫn Thiết lập & Demo Backend Kaggle Qwen4-35B-A3B (Strata Bridge)

Tài liệu này hướng dẫn cấu hình và chạy demo `ai_agent.exe` trên **Windows PowerShell 5.1** với backend inference chính thức **Qwen4-35B-A3B Compact** chạy bằng **Strata** trên Kaggle (`2 × NVIDIA Tesla T4`) qua notebook `ai-agent (1).ipynb` (15 code cell).

> **Quy tắc bảo mật:** Tuyệt đối không lưu mật khẩu, `NGROK_AUTHTOKEN`, thông tin Basic Auth đã mã hóa hoặc URL ngrok của phiên chạy vào mã nguồn, README, test fixture hay Git. Không gõ mật khẩu trực tiếp vào lịch sử lệnh PowerShell — hãy dùng `Read-Host -AsSecureString` như hướng dẫn bên dưới.

---

## 1. Khởi chạy Backend trên Kaggle

1. Mở notebook `ai-agent (1).ipynb` trên Kaggle với **GPU T4 × 2** và bật **Internet**.
2. Cấu hình hai Kaggle Secrets: `NGROK_AUTHTOKEN` và `EDUSCHEDULE_API_PASSWORD` (8–128 ký tự).
3. Chạy tuần tự **Cell 01 → Cell 14**:
   - **Cell 04–05:** Strata nạp `qwen4-35b-a3b-compact` (`context=32768`, `kv=int8`, `vision=off`) tại `127.0.0.1:8080`.
   - **Cell 06–08:** Bridge mở trên `127.0.0.1:11434`, xác nhận `capabilities: ["completion", "tools"]`, JSON Schema và native tool calling.
   - **Cell 12–14:** Mở ngrok HTTPS tunnel kèm Basic Auth + Traffic Policy và in cấu hình tại Cell 14.
4. Giữ nguyên phiên Kaggle (chưa chạy Cell 15 `stop_demo()`) cho đến khi hoàn tất demo C++.

---

## 2. Cấu hình Phiên PowerShell trên Windows (An toàn, Không lộ Mật khẩu)

Chạy các lệnh sau từ thư mục gốc repository `AI-Agent` (thay giá trị biến `$NgrokUrl` bằng URL HTTPS gốc in ở Cell 14 — **không** thêm `/v1` hoặc `/api/chat`):

```powershell
# 1. Thiết lập URL, backend và model (xóa EDUSCHEDULE_MODEL cũ nếu có để tránh ghi đè MODEL)
$NgrokUrl = "https://your-session-host.ngrok-free.dev"
Remove-Item Env:EDUSCHEDULE_MODEL -ErrorAction SilentlyContinue

$env:EDUSCHEDULE_BACKEND      = "kaggle_remote"
$env:EDUSCHEDULE_API_BASE_URL = $NgrokUrl
$env:EDUSCHEDULE_API_USERNAME = "eduschedule"
$env:MODEL                    = "qwen4-35b-a3b"

# 2. Nhập mật khẩu ẩn (không lưu vào lịch sử lệnh PowerShell)
$sec = Read-Host "Nhap EDUSCHEDULE_API_PASSWORD (tu Kaggle Secret)" -AsSecureString
$env:EDUSCHEDULE_API_PASSWORD = [System.Net.NetworkCredential]::new("", $sec).Password
Remove-Variable sec

# 3. Trỏ CURL_CA_BUNDLE tới tệp CA bundle không rỗng (cần cho MSYS2 UCRT64 libcurl)
$CaCandidates = @(
    "C:\msys64\usr\ssl\certs\ca-bundle.crt",
    "C:\Program Files\Git\mingw64\etc\ssl\certs\ca-bundle.crt"
)
$env:CURL_CA_BUNDLE = ($CaCandidates | Where-Object { (Test-Path $_) -and ((Get-Item $_).Length -gt 0) } | Select-Object -First 1)
if (-not $env:CURL_CA_BUNDLE) { throw "Khong tim thay tep ca-bundle.crt hop le." }

# 4. Tạo thư mục đầu ra & trỏ tới executable (ví dụ bản build hiện tại)
$AgentExe = ".\build\ai_agent.exe"
$DemoOutDir = ".\output\demo_qwen4"
$DemoWsDir  = ".\output\demo_qwen4\workspace"
New-Item -ItemType Directory -Force -Path $DemoOutDir, $DemoWsDir | Out-Null
```

### Thứ tự ưu tiên cấu hình (Precedence) & Quy tắc `--allow-tool`

| Thông số | Thứ tự ưu tiên (cao → thấp) | Lưu ý quan trọng |
|---|---|---|
| Model | `--model` (CLI) → `EDUSCHEDULE_MODEL` → `MODEL` (Cell 14) → mặc định `qwen4-35b-a3b` | **Chú ý:** Nếu biến `EDUSCHEDULE_MODEL` cũ vẫn tồn tại (ví dụ `qwen3.8:27b`), nó sẽ **ghi đè** `MODEL`. Hãy xóa `Env:EDUSCHEDULE_MODEL` hoặc đặt cùng giá trị `qwen4-35b-a3b`. |
| Endpoint | `--url` (CLI) → `EDUSCHEDULE_API_BASE_URL` → mặc định `http://localhost:11434` | `kaggle_remote` bắt buộc `https://` và `verify_ssl=true` (`--insecure` bị từ chối). |
| Tool Mode | `--tool-mode` (`auto` / `native` / `json`) → `EDUSCHEDULE_TOOL_MODE` → mặc định `auto` khi `kaggle_remote`, `json` khi `local_ollama` | Ở chế độ `auto`, `AgentLoop` gọi `POST /api/show`; nếu thấy `"tools"`, tự động dùng **Native Tool Calling**. |
| Allowlist Tool | Mặc định bật `calculator`; `--allow-tool NAME` **bổ sung thêm** tool, **không** làm mất `calculator` | Dùng `--deny-tool NAME` để tắt một tool cụ thể. Khi truyền đủ bộ 3 tham số R10 (`--db`, `--schedule`, `--planning-end-utc-seconds`), các tool `task_lookup`, `schedule_solver`, `conflict_checker` được tự động bật. |

### Tham số khuyến nghị cho Demo & Benchmark

- `temperature = 0.0` (`--temperature 0`), `think = false` (mặc định của `--agent` và `--schedule`), `stream = false` (bắt buộc bởi Bridge), `max_tokens = 2048` (`--max-tokens 2048`, tối đa `4096`), `timeout_ms = 180000` (`--timeout-ms 180000`).

---

## 3. Các Lệnh Demo Thực tế (Đúng Cú pháp PowerShell 5.1)

> **Lưu ý PowerShell 5.1:** Không dùng `\"` kiểu Bash trong chuỗi PowerShell. Hãy đặt chuỗi chứa JSON trong dấu nháy đơn `'...'` (PowerShell giữ nguyên dấu ngoặc kép bên trong), hoặc gán vào biến trước khi truyền vào `--goal`.

### Demo 1 — Native Tool Calling với `calculator`

```powershell
& $AgentExe --agent `
  --goal 'Hãy sử dụng calculator để tính (127 * 36) + (485 / 5).' `
  --tool-mode auto --temperature 0 --max-tokens 2048 --max-steps 6 --timeout-ms 180000 `
  --workspace $DemoWsDir `
  --output "$DemoOutDir\demo1_calc.json"
```

### Demo 2 — Multi-Tool (`calculator` + `write_file` + `read_file`)

```powershell
& $AgentExe --agent `
  --goal 'Tính tổng thời gian học của 4 buổi, mỗi buổi 95 phút. Chuyển kết quả thành giờ và phút, sau đó lưu kết quả vào file study_duration.txt và đọc lại nội dung để xác nhận.' `
  --allow-tool write_file --allow-tool read_file `
  --tool-mode auto --temperature 0 --max-tokens 2048 --max-steps 8 --timeout-ms 180000 `
  --workspace $DemoWsDir `
  --output "$DemoOutDir\demo2_multitool.json"
```

*(Kiểm tra tệp tạo ra: `Get-Content "$DemoWsDir\study_duration.txt"`.)*

### Demo 3 — Adaptive Recovery (`BM-H01`, dùng fixture có sẵn trong repository)

```powershell
& $AgentExe --schedule `
  --request .\benchmark\r13\bm_h01_recovery.json `
  --temperature 0 --max-tokens 2048 --timeout-ms 180000 `
  --output "$DemoOutDir\demo3_recovery_bm_h01.json"
```

### Demo 4 — R10 Scheduling + ConstraintValidator + ICS Export (Native Tools)

Tạo nhanh dữ liệu SQLite & lịch bận mẫu trong thư mục tạm `$DemoOutDir` rồi chạy chuỗi `schedule_solver → conflict_checker → ics_exporter`:

```powershell
$DemoDb    = "$DemoOutDir\demo_tasks.db"
$DemoSched = "$DemoOutDir\demo_schedule.json"
$NowSec    = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
$PlanEnd   = $NowSec + (5 * 86400)

# Tạo DB mẫu bằng Python sqlite3 có sẵn
python -c "import sqlite3, sys; c=sqlite3.connect(sys.argv[1]); c.executescript('DROP TABLE IF EXISTS tasks; DROP TABLE IF EXISTS courses; CREATE TABLE courses(course_id TEXT PRIMARY KEY, course_name TEXT NOT NULL, lecturer TEXT); CREATE TABLE tasks(task_id TEXT PRIMARY KEY, course_id TEXT, title TEXT NOT NULL, description TEXT, priority INTEGER NOT NULL DEFAULT 3, status TEXT NOT NULL DEFAULT \"To-do\", estimated_duration INTEGER, actual_duration INTEGER, remaining_duration INTEGER NOT NULL DEFAULT 0, deadline_utc TEXT, dependencies_json TEXT NOT NULL DEFAULT \"[]\"); INSERT INTO courses VALUES(\"CS101\",\"OOP\",\"GV\"); INSERT INTO tasks(task_id,course_id,title,priority,status,estimated_duration,remaining_duration,deadline_utc,dependencies_json) VALUES(\"T1\",\"CS101\",\"UML Design\",1,\"To-do\",60,60,NULL,\"[]\"),(\"T2\",\"CS101\",\"Implementation\",1,\"To-do\",60,60,NULL,\"[\\\"T1\\\"]\");'); c.commit(); c.close()" $DemoDb

# Tạo current_schedule mẫu
@{
    fixed_events   = @(@{ id = "FE1"; title = "Lecture"; start_utc_seconds = ($NowSec + 3600); end_utc_seconds = ($NowSec + 7200) })
    study_sessions = @()
} | ConvertTo-Json -Depth 4 | Set-Content -Encoding UTF8 $DemoSched

# Chạy Agent (dùng chuỗi nháy đơn để giữ nguyên JSON trong --goal)
$IcsGoal = 'Run schedule_solver, then conflict_checker, then ics_exporter with {"source":"proposal"} to export the verified schedule.'
& $AgentExe --agent `
  --db $DemoDb --schedule $DemoSched --planning-end-utc-seconds $PlanEnd `
  --allow-tool ics_exporter `
  --tool-mode auto --temperature 0 --max-tokens 2048 --max-steps 8 --timeout-ms 180000 `
  --workspace $DemoWsDir `
  --goal $IcsGoal `
  --output "$DemoOutDir\demo4_ics.json"

# Xác nhận file .ics nằm gọn bên trong $DemoWsDir (không ghi ra thư mục gốc repo)
Get-ChildItem $DemoWsDir -Filter "*.ics"
```

---

## 4. Tương thích Ngược với Local Ollama & Vision (`moondream`)

Vì Qwen4 Strata hiện cấu hình `VISION_MODE="off"`, hãy dùng Local Ollama khi cần chạy kiểm thử ngoại tuyến hoặc bài demo ảnh thời khóa biểu:

```powershell
Remove-Item Env:EDUSCHEDULE_BACKEND, Env:EDUSCHEDULE_API_BASE_URL, Env:EDUSCHEDULE_API_USERNAME, Env:EDUSCHEDULE_API_PASSWORD, Env:EDUSCHEDULE_MODEL, Env:MODEL -ErrorAction SilentlyContinue

# Local text / JSON action mode:
& $AgentExe --agent --model qwen2.5:0.5b --tool-mode json `
  --goal 'Use calculator to compute 15 + 17' `
  --output "$DemoOutDir\demo_local.json"

# Local vision với ảnh mẫu trong repository (assets/timetable.png):
& $AgentExe --model moondream --image .\assets\timetable.png `
  --output "$DemoOutDir\demo_vision_moondream.json"
```

---

## 5. Khắc phục Nhanh Lỗi Thường gặp

| Triệu chứng | Nguyên nhân | Cách xử lý |
|---|---|---|
| `HTTP 401 Unauthorized` | Sai username/password Basic Auth | Kiểm tra `EDUSCHEDULE_API_USERNAME=eduschedule` và nhập lại `EDUSCHEDULE_API_PASSWORD` khớp Kaggle Secret. |
| `HTTP 403 Endpoint not allowed` | Đường dẫn ngoài allowlist của Traffic Policy | Đảm bảo `EDUSCHEDULE_API_BASE_URL` là URL gốc `https://...`, không thêm `/v1`. |
| `HTTP 404` / `503` (`ERR_NGROK_3200` / `3004`) | Phiên Kaggle hoặc ngrok đã tắt | Khởi chạy lại notebook trên Kaggle và cập nhật `$NgrokUrl`. |
| `SSL CA cert` error trên Windows | `CURL_CA_BUNDLE` chưa đặt hoặc trỏ tệp 0 byte | Đặt `$env:CURL_CA_BUNDLE` tới `ca-bundle.crt` có kích thước > 0 byte (như bước 3 ở mục 2). |
| `Capability error: ... does not support vision` | Gửi ảnh tới Qwen4 Strata (`VISION_MODE="off"`) | Hành vi bảo vệ có chủ đích; chuyển sang model hỗ trợ vision (`moondream`) hoặc bật vision trên backend trước. |
