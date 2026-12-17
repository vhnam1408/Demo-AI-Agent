# Khung LLM và Agent — hướng dẫn TASK-05

## Trạng thái xác minh R01

Người theo dõi xác minh nguồn: Nam (phạm vi R01). Moodle, hạn nộp chính thức,
quy định nhóm 4 và cấu trúc ZIP: **UNVERIFIED**. Chưa có nguồn giảng viên/Moodle
được xác thực trong bộ tài liệu hiện tại. Mốc kỹ thuật trong handoff và hạn nội
bộ không phải xác nhận của giảng viên. Nam cần bổ sung nguồn/ngày truy cập khi
nhận được; không dùng ngày audit làm hạn nộp.

Hai CLI `--agent` và `--schedule` dùng cùng `step_event_to_json()` trong
`agent_cli.cpp`, xuất đủ 11 trường StepEvent; trường optional vắng có JSON null.
`model_response` giữ content, model_used, truncated, total_tokens, latency_ms.
StepHook/Harness không thay kiểu hoặc lifetime.

Hai CLI bật `setStrictJsonProtocol(true)`: chỉ nhận JSON decision, từ chối
plain-text final bằng InvalidDecision. Caller AgentLoop cũ mặc định vẫn nhận
plain-text final để giữ tương thích TASK-025; TASK-013 parser không đổi.
Skill là hướng dẫn nghiệp vụ, không thay protocol, quyền tool hoặc xác nhận.
Parser/Registry là cổng thực thi; test scripted không chứng minh model miễn
nhiễm prompt injection. Thư mục runtime chuẩn là `skills/`; `skill/` là nội dung
legacy còn giữ để đối chiếu. Lỗi canonical containment của SkillLoader thuộc
R08/Anh, chưa sửa khi chưa thống nhất.

## 1. Nhiệm vụ và phạm vi

TASK-05 thiết lập CMake và thiết kế giao diện `llm_client.h`, `agent_loop.h`,
`loop_detector.h`. Mục đích là để Client, Tool và Harness có thể nối với nhau.
Đầu ra này chưa đồng nghĩa hệ thống lập lịch đã hoàn chỉnh.

Đối chiếu Sheet1, dòng TASK-05:
https://docs.google.com/spreadsheets/d/1D1W44CMZDrowgiCz07pfPnjUgCwxdoTfitrn-15sIZ8/edit?gid=0#gid=0

## 2. Đọc file theo thứ tự này

| File | Công dụng |
|---|---|
| `include/client/llm_client.h` | Giao diện LLM, cấu hình, tin nhắn và kết quả. Giữ nguyên API của TASK-01. |
| `src/client/llm_client.h` | Header chuyển tiếp theo đường dẫn đầu ra trong sheet. Không định nghĩa thêm lớp. |
| `include/agent/agent_loop.h` | Khai báo quyết định, sự kiện, callback và các hàm của Agent. |
| `src/agent/agent_loop.h` | Chuyển tiếp đến header Agent chính. |
| `src/agent/agent_loop.cpp` | Phần xử lý tách từ header cũ; nối Registry và phát sự kiện sau mỗi bước. |
| `include/agent/loop_detector.h` | Các kiểu kết quả và giao diện kiểm tra lặp. Giữ thuật toán inline có sẵn. |
| `src/agent/loop_detector.h` | Chuyển tiếp đến header kiểm tra lặp chính. |
| `tests/agent_contract_test.cpp` | MockLLMClient, DummyTool và ví dụ lớp DemoAgent. Chạy hoàn toàn offline. |
| `CMakeLists.txt` | Build thư viện `agent_core`, ứng dụng và chương trình kiểm thử. |

Mỗi lớp chỉ được định nghĩa một lần trong `include/`. Các header chuyển tiếp
trong `src/` giúp đáp ứng đường dẫn trên sheet và tương thích code đang dùng.

## 3. Trước và sau thay đổi

| Trước | Sau |
|---|---|
| Header Agent chứa cả khai báo lẫn toàn bộ vòng lặp. | Header ngắn hơn; đọc cách xử lý tại `.cpp`. |
| `act()` trả chuỗi giả rằng Tool đã chạy. | Agent nhận Registry bằng `setToolRegistry()` và gọi `execute()`. |
| Chưa có Registry vẫn có thể báo đã chạy Tool. | Trả `ToolResult.success = false`, có thông báo lỗi. |
| Hook chạy trước Tool, không có kết quả Tool. | Hook chạy sau Tool, có `tool_result` và thời gian cả bước. |
| Bước lỗi LLM hoặc dừng vì lặp không được báo qua hook. | Các bước này cũng phát sự kiện với `error_message`. |
| Đến bước cuối có thể bỏ qua Tool và báo hoàn thành. | Chạy Tool ở bước cuối rồi báo đạt giới hạn nếu chưa có đáp án. |

## 4. Template Method là gì trong code này?

`run()` giữ thứ tự chung:

```text
onStart()
    -> observe(): nhận thông tin hiện tại
    -> think(): gọi LLM và nhận quyết định
    -> kiểm tra lặp
    -> nếu có đáp án: báo sự kiện rồi kết thúc
    -> act(): chạy Tool qua Registry
    -> báo sự kiện
    -> dùng kết quả Tool làm thông tin cho bước tiếp theo
onFinished()
```

`run()` không khai báo `virtual`. Các bước bên trong có `virtual`, nên lớp con
có thể thay đổi một bước mà vẫn dùng thứ tự chạy chung. Trong test, `DemoAgent`
chỉ ghi đè `parseDecision()` để đọc dữ liệu giả. Đây là ví dụ dễ trình bày.

Vòng lặp chuyển từ code cũ sang `.cpp` là cơ sở cho TASK-25. Phần hoàn thiện
ngày 05/11/2026, parser JSON và trạng thái kết thúc được mô tả tại
[TASK-025.md](TASK-025.md). Tài liệu này giữ phần giải thích nguồn gốc TASK-05.

## 5. Thống nhất với Tool — TASK-06

Agent dùng đúng kiểu đã có trong `src/agent/Tool.h`:

```cpp
struct ToolResult {
    bool success;
    std::string message;
};
```

`act()` trả `ToolResult`, không còn trả `std::string`. Không tạo bản sao kiểu này.
Tool lỗi trả `success = false`; Agent chuyển thông báo lỗi sang bước tiếp theo
để LLM có cơ hội xử lý. Exception chuẩn từ Tool cũng được đổi thành kết quả lỗi.

`class ToolRegistry;` trong header là forward declaration: chỉ báo trước tên lớp.
File `.cpp` mới include đầy đủ Registry để gọi hàm của nó.

Agent mượn Registry bằng con trỏ. Registry phải còn tồn tại trong suốt `run()`.
Agent luôn gọi `registry.execute()`, không lấy Tool ra để bỏ qua kiểm tra quyền.

Registry hiện mặc định Denied: tool phải được `allowTool()` tường minh mới chạy.
`denyTool()` và allowlist rỗng đều chặn thực thi; demo kiểm tra cả hai trường hợp.
Quyền chạy Tool cũng không thay thế xác nhận ghi lịch của người dùng.

## 6. Thống nhất với Harness — TASK-08

```cpp
using StepHook = std::function<void(const StepEvent&)>;
```

Harness đăng ký lambda qua `setStepHook()`. Agent không include lớp Harness.

| Thuộc tính StepEvent | Ý nghĩa |
|---|---|
| `step_index` | Số thứ tự bước, bắt đầu từ 1. |
| `thought` | Nhãn “gọi công cụ” hoặc “đưa ra đáp án”; không phải suy luận nội bộ của model. |
| `observation` | Thông tin đầu vào bước hiện tại. |
| `decision` | Quyết định của LLM; optional rỗng nếu không lấy được quyết định. |
| `tool_result` | Optional chứa kết quả khi đã gọi `act()`; rỗng ở bước trả lời hoặc dừng trước Tool. |
| `duration_ms` | Thời gian từ đầu bước đến trước callback, bao gồm Tool nếu có. |
| `is_loop_warning`, `loop_message` | Cảnh báo và mô tả lặp. |
| `error_message` | Lỗi khiến Agent dừng, như lỗi LLM hoặc lặp nghiêm trọng. |
| `terminal_status` | Optional trạng thái kết thúc ở event cuối; không có event kết thúc riêng. |
| `model_response` | Optional response gốc, model_used, token/latency và cờ truncated nếu backend cung cấp. |

Điểm cần báo Ân: `decision` nay là `std::optional<AgentDecision>`, phải kiểm tra
có giá trị trước khi đọc. `tool_result->success == false` là lỗi Tool có thể
phục hồi; `error_message` dùng cho lỗi khiến Agent dừng.

Callback chạy đồng bộ trên thread gọi `run()`, không nên ném exception. Nếu hook
ném exception, exception truyền nguyên ra `run()`, không retry, không bắt đầu bước
sau và không gọi `onFinished()`. `lastResult().status` vẫn là `Running` do lượt chạy
bị ngắt trước `finish()`; caller phải xử lý exception, không dùng nó làm kết quả hoàn tất.
Tham chiếu sự kiện chỉ sống trong lời gọi callback; Harness muốn lưu thì copy sang
cấu trúc trajectory của mình. Contract đầy đủ, ví dụ và log bàn giao ở
[Agent nền tảng](AGENT_FOUNDATION_HANDOFF.md).

## 7. Giới hạn và những phần làm sau

- TASK-09: thống nhất việc dùng `std::expected` với API Client hiện có; lần này
  không đổi kiểu trả về Client vì sẽ ảnh hưởng TASK-01.
- TASK-13: cung cấp parser JSON và multimodal. TASK-25 hiện tái sử dụng parser
  này cho JSON trong content; không còn dùng `Action:` với arguments `"{}"`.
- TASK-25: đã hoàn thiện vòng chạy/history/max_steps và CLI demo với Calculator;
  luồng MVP đề cương → lịch học thuộc TASK-29.
- TASK-33: hoàn thiện thuật toán Generic Repeat/Ping-Pong và các trường hợp biên.

LoopDetector mặc định giữ Repeat Warning/Critical ở action 2/4 và Ping-Pong
ở action 4/6. Với Config tùy chỉnh, Repeat đếm action; Ping-Pong Warning đếm
`max(2, warning_threshold)` cặp AB, Critical đếm
`max(2, warning_threshold, critical_threshold/2+1)` cặp. Đây là cách giữ tương
thích ngưỡng Critical cũ. `count` là action với Repeat, cặp với Ping-Pong.
Constructor từ chối ngưỡng 0, warning > critical, critical > INT_MAX và capacity
nhỏ hơn cả critical Repeat lẫn hai lần số cặp Critical. Threshold 1 của Repeat
có hiệu lực ngay action đầu. `reset()` xóa history, giữ Config.
Demo dùng parser giả và Tool giả, chưa đọc dữ liệu học tập thật hoặc ghi lịch.

## 8. Build và xem demo

Chạy trong thư mục dự án với compiler C++23, CMake và libcurl đã cài:

```text
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Trên máy dùng MSYS2 UCRT64, mở terminal UCRT64 để có compiler và DLL trên PATH.
Nếu dùng generator nhiều cấu hình, thêm `--config Debug` khi build và `-C Debug`
khi chạy CTest. Test HTTP dùng Python và server giả lập cục bộ, không cần Ollama.

Để xem riêng ví dụ TASK-05, chạy target `agent_contract_test` vừa build hoặc:

```text
ctest --test-dir build -R agent_contract -V
```

Kiểm thử xác nhận: kết quả Tool đi đến LLM và hook, giới hạn bước, Tool bị chặn,
Tool lỗi/exception, thiếu Registry, lỗi LLM, dừng do lặp và reset giữa hai lượt.
Các test này kiểm tra giao diện và hành vi vòng lặp, không xác nhận mô hình thật.
