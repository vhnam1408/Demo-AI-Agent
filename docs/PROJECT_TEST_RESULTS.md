# Kết quả kiểm thử EduSchedule-Agent

Kiểm thử ngày 16/12/2026 trên checkout `feature/r06-latest-integration`, gồm các thay đổi đang làm việc tại thời điểm chạy. Bản Debug được biên dịch mới bằng GCC 16.1.0 trên Windows. Kiểm thử Web API dùng Python adapter thật, C++ backend thật và SQLite riêng trong thư mục build.

## Kết quả

| Bộ kiểm thử | Kết quả | Nội dung |
| --- | --- | --- |
| CTest toàn dự án | **33/33 đạt** | Agent, tool calling, parser, kỹ năng, deadline transport, CLI, scheduler, phục hồi, SQLite, memory, tool registry, benchmark và ICS. |
| CORE-03 độc lập | **7/7 đạt** | Scheduler, validator, phục hồi, đề xuất, kiểm tra xung đột và tích hợp Agent. |
| Hồi quy R06 độc lập | **13/13 CTest đạt** | Báo cáo ca chi tiết của `r06_deterministic` ghi 38 ca đạt và một ca Kaggle cần môi trường live. |
| Deadline Extractor và Confirmation | **4/4 đạt** | Văn bản, ảnh và HTTP trên fixture hoặc mock, kiểm tra tiêu chí chấm kết quả live và bước xác nhận. |
| Web API | **56/58 ca đạt** | Luồng đi qua Python adapter, C++ và SQLite, gồm hai lỗi nghiệp vụ bên dưới. |
| Benchmark offline chính thức | **11/11 task đạt** | Gọi công cụ theo kịch bản cố định và chấm bằng evaluator thật. Bao gồm ca ảnh `BM-M05` với đầu ra mô hình giả lập. |
| Benchmark R13 | **4/4 lượt đạt** | Mỗi fixture chạy hai lần qua C++ CLI và HTTP mock. `BM-H01` bù đủ 90 phút. `BM-H02` báo bất khả thi và giữ lịch cố định. |
| Benchmark Ollama thật | **1/11 với Qwen 0.5B, 0/1 với Moondream** | Qwen chạy cả bộ, kể cả ca ảnh dù model không hỗ trợ vision. Moondream chạy riêng `BM-M05`. Mỗi yêu cầu có timeout 12 giây và tối đa 450 token. |

### Các tình huống nghiệp vụ đã chạy

| Chức năng | Khi có kết quả | Khi dữ liệu thiếu, sai hoặc gặp xung đột |
| --- | --- | --- |
| Bảng tổng quan và dữ liệu mẫu | Hiện nhiệm vụ còn hạn, quá hạn và danh sách skill. Dữ liệu chính vẫn đọc lại được sau khi chuyển qua hai bộ mẫu. | Mở được cơ sở dữ liệu trống và từ chối tên bộ dữ liệu lạ. |
| Nhiệm vụ và phân rã | Tạo, sửa, xóa và phân rã nhiệm vụ. | Từ chối ID trùng, thời lượng bằng 0, phụ thuộc tạo chu trình, ID xóa không tồn tại và yêu cầu phân rã thiếu ID. |
| Lịch cố định và cấu hình | Lưu khung giờ học, giới hạn theo ngày, thêm và xóa lịch cố định. | Từ chối thời gian đảo ngược, ID trùng và yêu cầu xóa sự kiện không tồn tại. |
| Lập lịch | Tạo bản xem trước, từ chối đề xuất, xác nhận rồi đọc lại lịch đã lưu. | Từ chối lưu khi chưa xác nhận, báo bất khả thi khi hết thời gian và từ chối dời buổi học trùng lịch cố định. Còn lỗi giữ đề xuất cũ. |
| Trạng thái buổi học và phục hồi | Đánh dấu hoàn thành, xếp bù 90 phút, giữ buổi UML đã khóa và lịch cố định. Sau khi lưu vẫn truy được buổi bị lỡ gốc. | Từ chối dời buổi đã khóa và cập nhật ID không tồn tại. ID buổi bị lỡ không tồn tại không sinh đề xuất dùng được. Còn lỗi xử lý trạng thái sai. |
| Giả định | Sinh phương án với nhiệm vụ giả định. Sau khi thử, nhiệm vụ, lịch và khung giờ thực tế được đọc lại và so sánh bằng nhau. | Kết quả chỉ là bản xem trước. |
| Xuất lịch | Tải đủ sự kiện theo ba phạm vi `.ics`. | Yêu cầu tải tệp chưa có trả HTTP 404. |
| Tải tệp, trợ lý và Agent Monitor | Đọc UTF-8 tiếng Việt, nhận kích thước PNG và xóa lịch sử chat. Agent Monitor ghi nhận lỗi offline. | Từ chối yêu cầu trống, JSON hỏng, Base64 sai, tệp rỗng, sai định dạng và ảnh hỏng. Chat và trích xuất văn bản/ảnh báo offline đúng. |
| Bộ nhớ và benchmark | Lưu và tìm lại bộ nhớ qua SQLite, chạy và chấm đủ benchmark offline. | Truy vấn không liên quan không trả nội dung đã lưu. Web API từ chối benchmark live khi chọn offline. |

## Lỗi tái hiện được

### Đề xuất cũ vẫn chờ xác nhận sau khi lần lập lịch mới bất khả thi

1. Chọn `demo_scheduling` và gọi `schedule_preview` với kỳ lập lịch 14 ngày để có đề xuất `Scheduled`.
2. Gọi `schedule_preview` lần nữa với `planning_end_utc_seconds` bằng thời điểm hiện tại để tạo một kỳ không còn thời gian. Kết quả là `Infeasible` và `committed=false`.
3. Đọc `GET /api/state`. `pending_proposal` vẫn chứa đề xuất thành công ở bước 1. Giao diện lấy đề xuất đang chờ từ trường này nên có thể vẫn cho xác nhận lịch cũ sau khi báo lần chạy mới thất bại. Kỳ vọng của ca kiểm thử là không để lịch cũ tiếp tục chờ xác nhận dưới kết quả mới.

Vị trí cập nhật đề xuất trong [Web adapter](../ui/server.py#L540).

### Trạng thái sai đổi buổi đã hoàn thành về chờ học

1. Đánh dấu một buổi đã lưu là `Completed`. `completed_sessions` tăng lên `1`.
2. Gọi `session_update_status` cho chính buổi đó với giá trị sai `QA_INVALID`.
3. API trả `ok=true`. Đọc lại SQLite qua `GET /api/state` cho thấy buổi quay về `Planned` và `completed_sessions` giảm về `0`. Kỳ vọng là trả lỗi và giữ nguyên trạng thái đã hoàn thành.

Vị trí nhận trạng thái trong [C++ Web API](../src/agent/api_cli.cpp#L696).

## Kiểm thử model thật và giới hạn xác minh

- **Ollama cục bộ** — Endpoint mặc định trả `ConnectionRefused`. Một tiến trình Ollama thử nghiệm trên cổng riêng nhận cả `qwen2.5:0.5b` và `moondream:latest`. Với Qwen, probe báo hỗ trợ tool calling. Ca yêu cầu tính `4669` gọi tool ba lần nhưng hết ngân sách bốn bước, và ca đọc deadline trả `EXTRACTION_FAILED`. Thử gửi ảnh cho model này trả `VISION_UNSUPPORTED` đúng như mong đợi. Với Moondream, probe báo hỗ trợ vision, còn ca đọc ảnh thời khóa biểu trả `EXTRACTION_FAILED`. Kết quả benchmark lấy theo điểm evaluator. Một số trajectory có `success=true` vì Agent kết thúc, nhưng chưa đạt tiêu chí của nhiệm vụ.
- **Kaggle Qwen4** — Probe endpoint hiện có trả `NetworkError`. Ca R06-T18 vẫn `NOT RUN` vì cần phiên Kaggle và model đã thống nhất. Notebook 5 cell `kaggle/EduSchedule-Agent.ipynb` vắng mặt trong checkout. File hiện có là `kaggle/demo-ai-agent.ipynb` với 12 code cell. Không chạy hoặc upload notebook trong lượt này.
- **Trình duyệt và dịch vụ ngoài** — Web API đã được gọi qua HTTP và tài nguyên HTML/JS tải được trong phiên kiểm thử. Trình duyệt tích hợp bị timeout khi mở localhost, và quyền dùng cửa sổ Chrome chưa được cấp, nên chưa xác nhận thao tác bằng chuột, bố cục hay giao diện kéo thả. Đã đọc nội dung `.ics` tải xuống; chưa nhập vào ứng dụng lịch ngoài. Kiểm thử web search dùng dữ liệu mock. Chưa chạy các batch cài đặt trên bản cài đặt hiện có.

## Chạy lại ở máy kiểm thử

```powershell
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
ctest --test-dir build/qa-full --output-on-failure -j 4
ctest --test-dir build/qa-deadline --output-on-failure
ctest --test-dir build/qa-core03 --output-on-failure -j 3
ctest --test-dir build/qa-r06 --output-on-failure -j 4
python build/qa-full/web_qa.py build/qa-full
python -X utf8 benchmark/r13/verify_r13.py --app build/qa-full/ai_agent.exe --mode mock --runs 2 --output-dir build/qa-full/r13-utf8
```

`web_qa.py` nằm trong thư mục build được Git bỏ qua. Hai ca Web API đang lỗi làm lệnh này trả mã thoát `1`. Lượt đầu của R13 có cảnh báo đọc stdout tiếng Việt bằng CP1258. Lượt chạy lại với `-X utf8` đạt 4/4, không còn lỗi giải mã.

Chỉ thêm báo cáo kiểm thử vào cây mã nguồn. Các test xuất lịch có sinh lại `task24_schedule.ics` ở gốc repo. Đây là output của fixture nằm trong danh sách bỏ qua của Git.
