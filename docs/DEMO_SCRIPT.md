# Kịch bản demo EduSchedule-Agent

**Video khoảng 3 phút · Quay màn hình Web UI · Dành cho người xem lần đầu**

**Tiêu đề video** — EduSchedule-Agent | Lập lịch học và xếp lại buổi đã bỏ lỡ

## Chuẩn bị trước khi quay

- Mở Web UI bằng `START.bat`. Nếu máy chưa có bản build, chạy `SETUP.bat` trước. Mở `http://127.0.0.1:8765` trên máy quay.
- Trong **Tổng quan**, mở lần lượt **Mẫu lập lịch** và **Mẫu phục hồi**. Nếu đã diễn tập và muốn quay lại từ đầu, dùng **Khôi phục dữ liệu mẫu** để đưa từng bộ mẫu về trạng thái ban đầu. Quay về **Mẫu lập lịch** trước khi bấm ghi hình.
- Đóng trang cấu hình, terminal và thông báo cá nhân trước khi quay. Nếu quay thêm cảnh AI, kiểm tra kết nối trước và chỉ ghi phần nhập thông báo cùng kết quả.

## Lời thoại và thao tác

| Thời gian | Thao tác trên màn hình | Lời thoại |
| --- | --- | --- |
| 0:00–0:20 | Mở **Tổng quan**, chỉ vào **Mẫu lập lịch**, rồi chuyển sang **Nhiệm vụ & Trích xuất**. | “Tuần này mình có đồ án OOP, bài tập DSA và một buổi ôn Toán rời rạc. Mình còn có giờ lên lớp cố định. Vậy nên học việc nào trước và xếp vào giờ nào? Đây là cách EduSchedule-Agent giúp mình trả lời.” |
| 0:20–1:10 | Chỉ vào bài tập DSA và mục ôn Toán rời rạc. Mở **Lịch học & Xuất ICS**, đặt **08:00–22:00**, tối đa **180 phút/ngày**, kế hoạch **14 ngày**. Bấm **Tạo lịch đề xuất**. Dừng vài giây trên lịch tuần, chuyển sang tuần kế tiếp nếu cần để thấy đủ các buổi. | “Mình có thể tự học từ 8 giờ sáng đến 10 giờ tối, tối đa 3 tiếng mỗi ngày. Hệ thống lấy hạn nộp và các giờ lên lớp để tìm những khoảng còn trống. Trong bộ mẫu này, bài DSA cần làm trước khi ôn Toán rời rạc. Đây là lịch đề xuất để mình xem lại trước khi lưu.” |
| 1:10–1:35 | Bấm **Xác nhận & Lưu lịch**. Chọn **Toàn bộ lịch đã lưu**, bấm **Xuất & Tải tệp lịch (.ics)** và để tên `eduschedule_all.ics` hiện trên màn hình. | “Mình thấy lịch phù hợp nên xác nhận. Sau đó mình tải tệp lịch `.ics` để có thể nhập vào Google Calendar hoặc ứng dụng lịch mình đang dùng.” |
| 1:35–2:35 | Vào **Tổng quan → Mẫu phục hồi**, rồi mở **Phục hồi & Giả định**. Ở mục **Chọn buổi bỏ lỡ để tìm lịch bù**, chọn buổi **Cài đặt Scheduler & Unit Tests C++** đã được đánh dấu sẵn. Bấm **Tạo lịch bù đề xuất**. Chỉ vào hai cột **Lịch hiện tại** và **Lịch đề xuất mới**, số phút học bù và buổi UML đã khóa. Bấm **Xác nhận & Lưu lịch bù**. | “Giờ mình chuyển sang một tình huống khác. Mình đã lỡ 90 phút làm phần C++ và đã khóa lịch học UML. Hệ thống tìm chỗ cho 90 phút học bù, giữ nguyên buổi UML và tránh giờ lên lớp. Mình xem phương án mới ở bên phải rồi xác nhận để lưu.” |
| 2:35–2:50 | Giữ màn hình ở kết quả lưu lịch bù, hoặc mở lịch tuần để chỉ lại buổi vừa được xếp. | “Vậy là mình có thể lên lịch từ danh sách việc cần làm, tải lịch về, rồi xếp lại khi lỡ một buổi. Đó là EduSchedule-Agent.” |

## Cảnh AI tùy chọn · Khoảng 25 giây

Chèn ngay sau phần mở đầu nếu kết nối AI hoạt động ổn định. Tại **Nhiệm vụ & Trích xuất**, nhập câu dưới đây, thay `[ngày/tháng/năm]` bằng ngày cụ thể trong tương lai rồi bấm **Trích xuất thông tin**.

> Môn CSC10003 yêu cầu nộp báo cáo OOP trước 17:00 ngày [ngày/tháng/năm]. Dự kiến cần 2 giờ để hoàn thành.

Khi bảng kết quả hiện ra, chỉ vào tên bài và hạn nộp nếu cả hai được trích xuất đúng. Lời thoại gợi ý “Mình dán thông báo của môn học và hệ thống trích tên bài cùng hạn nộp để mình kiểm tra.” Sau đó chuyển sang các nhiệm vụ của **Mẫu lập lịch**. Cảnh này minh họa bước đọc thông báo, còn phần xếp lịch dùng bộ nhiệm vụ đã chuẩn bị sẵn. Khi AI không kết nối được, quay thẳng kịch bản chính vì lập lịch, phục hồi và xuất `.ics` chạy được ở chế độ ngoại tuyến.

## Tin nhắn gửi kèm video

> Mọi người ơi, mình gửi demo EduSchedule-Agent, đồ án hỗ trợ sinh viên xếp lịch học theo deadline và lịch lên lớp. Clip khoảng 3 phút, có cảnh tạo lịch, tải tệp `.ics` và xếp lại một buổi học đã lỡ. Xem xong cho mình xin góp ý xem đoạn nào dễ hiểu, đoạn nào cần giải thích thêm nha 😄
>
> 🎬 [Dán link video ở đây]

Thay chỗ giữ link bằng video hoặc đính kèm clip trực tiếp để người xem mở trên máy của họ.
