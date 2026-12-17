#include "harness/trajectory.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <print>
#include <string>
#include <string_view>
#include <vector>

using namespace edu_schedule;

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::print(stderr, "[FAILED] {}\n", message);
        std::exit(EXIT_FAILURE);
    }
}

// Hàm tiện ích tạo mốc thời gian UTC phục vụ kiểm thử độc lập
TimePoint makeUtcTime(int year, unsigned month, unsigned day, int hour, int minute, int second = 0) {
    const auto ymd = std::chrono::year{year} / std::chrono::month{month} / std::chrono::day{day};
    const auto dayPoint = std::chrono::sys_days{ymd};
    return dayPoint + std::chrono::hours{hour} + std::chrono::minutes{minute} + std::chrono::seconds{second};
}

} // namespace

int main() {
    std::print("=== BAT DAU KIEM THU TASK-16: TRAJECTORY JSON & RFC 5545 ICS EXPORTER ===\n");

    // 1. Kiểm thử Step & Trajectory xuất JSON và lưu file (trajectory.cpp)
    Trajectory traj("task_16_demo", "qwen3.5:9b");

    Step step1;
    step1.step_id = 1;
    step1.thought = "Doc danh sach cong viec va xep 3 khung gio hoc";
    step1.action_type = "tool_call";
    step1.tool_name = "schedule_solver";
    step1.tool_args = R"({"course":"OOP"})";
    step1.tool_result = "Scheduled 3 study sessions";
    step1.tool_success = true;
    step1.tokens_used = 145;
    step1.latency_ms = 230;
    traj.addStep(step1);

    Step step2;
    step2.step_id = 2;
    step2.thought = "Xuat lich hoc ra file sample.ics chuan RFC 5545";
    step2.action_type = "final_answer";
    step2.tokens_used = 65;
    step2.latency_ms = 80;
    traj.addStep(step2);

    traj.setSuccess(true);
    traj.setTotalTimeMs(310);
    traj.setFinalAnswer("Da xuat lich hoc thanh cong ra file sample.ics.");

    const auto jsonOut = traj.toJson();
    check(jsonOut["task_id"] == "task_16_demo", "Sai task_id trong Trajectory JSON");
    check(jsonOut["model"] == "qwen3.5:9b", "Sai model trong Trajectory JSON");
    check(jsonOut["success"] == true, "Sai trang thai success trong Trajectory JSON");
    check(jsonOut["total_tokens"] == 210, "Sai total_tokens trong Trajectory JSON");
    check(jsonOut["total_time_ms"] == 310, "Sai total_time_ms trong Trajectory JSON");
    check(jsonOut["steps"].size() == 2, "Sai so luong steps trong Trajectory JSON");
    check(jsonOut["steps"][0]["action"]["tool"] == "schedule_solver", "Sai ten tool trong Step 1");

    const std::filesystem::path tempJsonPath = "test_trajectory_task16.json";
    const auto jsonSaved = traj.saveToFile(tempJsonPath);
    check(jsonSaved.has_value(), "Khong the luu file JSON tam");
    check(std::filesystem::exists(tempJsonPath), "File JSON tam khong ton tai");
    std::filesystem::remove(tempJsonPath);
    std::print("[PASS] trajectory.cpp xuat JSON va luu file chinh xac.\n");

    // 2. Tạo danh sách 3 khung giờ học giả lập (Mock TimeSlot) theo đúng yêu cầu TASK-16
    // Giờ Việt Nam (UTC+7):
    // - Slot 1: 02/11/2026 08:00 - 10:00 ICT -> 01:00 - 03:00 UTC
    // - Slot 2: 02/11/2026 14:00 - 16:00 ICT -> 07:00 - 09:00 UTC
    // - Slot 3: 03/11/2026 19:00 - 21:00 ICT -> 12:00 - 14:00 UTC
    const TimeSlot slot1{
        makeUtcTime(2026, 11, 2, 1, 0),
        makeUtcTime(2026, 11, 2, 3, 0)
    };
    const TimeSlot slot2{
        makeUtcTime(2026, 11, 2, 7, 0),
        makeUtcTime(2026, 11, 2, 9, 0)
    };
    const TimeSlot slot3{
        makeUtcTime(2026, 11, 3, 12, 0),
        makeUtcTime(2026, 11, 3, 14, 0)
    };

    check(slot1.isValid() && slot2.isValid() && slot3.isValid(), "TimeSlot khong hop le");
    check(!slot1.overlaps(slot2), "Slot 1 va Slot 2 bi chong lan");

    const std::vector<IcsEvent> mockEvents = {
        {
            "session-oop-20261102@eduschedule.agent",
            "Hoc OOP - Hien thuc Trajectory & ICS",
            "On tap C++20 std::format, C++23 std::print; viet unit test.",
            slot1
        },
        {
            "session-dsa-20261102@eduschedule.agent",
            "Hoc CTDL & GT - Thuat toan Topological Sort",
            "Giai bai tap do thi DAG\nKiem tra chu trinh.",
            slot2
        },
        {
            "session-db-20261103@eduschedule.agent",
            "Hoc Co so du lieu - Thuc hanh SQLite",
            "Thiet ke bang courses, tasks, memories.",
            slot3
        }
    };

    const TimePoint fixedStamp = makeUtcTime(2026, 10, 30, 15, 0, 0);
    check(
        IcsExporter::formatUtcTimestamp(fixedStamp) == "20261030T150000Z",
        "Dinh dang UTC timestamp sai");

    const std::filesystem::path sampleIcsPath = "sample.ics";
    const bool icsSaved = IcsExporter::saveToFile(sampleIcsPath, mockEvents, fixedStamp);
    check(icsSaved, "IcsExporter::saveToFile that bai");
    check(std::filesystem::exists(sampleIcsPath), "File sample.ics khong ton tai tren o dia");

    // Đọc file ở chế độ binary để kiểm chứng chính xác CRLF (\r\n) và cấu trúc RFC 5545
    std::ifstream inFile(sampleIcsPath, std::ios::binary);
    check(inFile.is_open(), "Khong the mo file sample.ics de kiem tra");
    const std::string content(
        (std::istreambuf_iterator<char>(inFile)),
        std::istreambuf_iterator<char>());
    inFile.close();

    check(content.find("BEGIN:VCALENDAR\r\n") == 0, "Thieu BEGIN:VCALENDAR");
    check(content.find("VERSION:2.0\r\n") != std::string::npos, "Thieu VERSION:2.0");
    check(
        content.find("UID:session-oop-20261102@eduschedule.agent\r\n") != std::string::npos,
        "Thieu UID su kien 1");
    check(content.find("DTSTAMP:20261030T150000Z\r\n") != std::string::npos, "Thieu DTSTAMP");
    check(content.find("DTSTART:20261102T010000Z\r\n") != std::string::npos, "Thieu DTSTART slot 1");
    check(content.find("DTEND:20261102T030000Z\r\n") != std::string::npos, "Thieu DTEND slot 1");
    check(content.find("DTSTART:20261102T070000Z\r\n") != std::string::npos, "Thieu DTSTART slot 2");
    check(content.find("DTSTART:20261103T120000Z\r\n") != std::string::npos, "Thieu DTSTART slot 3");
    // Kiểm chứng escape ký tự ',' ';' và '\n' theo RFC 5545
    check(
        content.find("On tap C++20 std::format\\, C++23 std::print\\; viet unit test.\r\n") != std::string::npos,
        "Escape dau phay va cham phay sai");
    check(
        content.find("Giai bai tap do thi DAG\\nKiem tra chu trinh.\r\n") != std::string::npos,
        "Escape ky tu xuong dong sai");
    check(content.find("\r\r\n") == std::string::npos, "Loi lap ky tu CR (\\r\\r\\n)");
    check(content.ends_with("END:VCALENDAR\r\n"), "Thieu END:VCALENDAR");

    std::print(
        "[PASS] Xuat file {} chuan RFC 5545 bang std::format & std::print thanh cong!\n",
        std::filesystem::absolute(sampleIcsPath).string());
    std::filesystem::remove(sampleIcsPath);

    // 3. REM-203: Kiểm thử RFC 5545 nâng cao (folding <= 75 octets, UTF-8 boundary, escape backslash, empty, invalid)
    {
        // 3a. Empty schedule vẫn sinh VCALENDAR hợp lệ không có VEVENT
        const std::string emptyIcs = IcsExporter::toIcsString({}, fixedStamp);
        check(emptyIcs.starts_with("BEGIN:VCALENDAR\r\n") && emptyIcs.ends_with("END:VCALENDAR\r\n"),
              "Empty schedule must still emit valid VCALENDAR");
        check(emptyIcs.find("BEGIN:VEVENT") == std::string::npos,
              "Empty schedule must contain no VEVENT");

        // 3b. Invalid TimeSlot (start >= end) và empty UID bị bỏ qua an toàn
        const std::vector<IcsEvent> badEvents = {
            {"bad-slot@test", "Invalid", "Desc", {slot1.end, slot1.start}},
            {"", "Empty UID", "Desc", slot1}
        };
        const std::string badIcs = IcsExporter::toIcsString(badEvents, fixedStamp);
        check(badIcs.find("BEGIN:VEVENT") == std::string::npos,
              "Invalid datetime range or empty UID must not emit VEVENT");

        // 3c. Escape backslash, comma, semicolon, CRLF/LF + Vietnamese long summary > 75 octets
        const std::string longVnSummary =
            "Ôn tập chuyên sâu Lập trình hướng đối tượng (OOP), Design Patterns; Smart Pointers \\ C++23 & Kiểm thử tích hợp toàn hệ thống năm học 2026";
        const std::string longDesc =
            "Đường dẫn: C:\\Study\\OOP, mục tiêu; hoàn thành 100%\r\nDòng 2: Kiểm tra gấp dòng UTF-8 tiếng Việt không cắt giữa ký tự đa byte.";
        const std::vector<IcsEvent> vnEvents = {
            {"vn-long-01@eduschedule.agent", longVnSummary, longDesc, slot1}
        };
        const std::string vnIcs = IcsExporter::toIcsString(vnEvents, fixedStamp);

        // Kiểm tra từng dòng vật lý <= 75 octets và không có dòng nào bắt đầu hoặc kết thúc với byte UTF-8 bị cắt
        std::size_t pos = 0;
        bool sawFoldedContinuation = false;
        while (pos < vnIcs.size()) {
            const std::size_t crlf = vnIcs.find("\r\n", pos);
            check(crlf != std::string::npos, "Every ICS line must terminate with CRLF");
            const std::string_view line(vnIcs.data() + pos, crlf - pos);
            check(line.size() <= 75, "RFC 5545 line exceeded 75 octets: len=" + std::to_string(line.size()));
            if (!line.empty() && line[0] == ' ') {
                sawFoldedContinuation = true;
                // Byte ngay sau dấu cách nối tiếp không được là UTF-8 continuation byte (10xxxxxx)
                if (line.size() > 1) {
                    const unsigned char firstPayload = static_cast<unsigned char>(line[1]);
                    check((firstPayload & 0xC0) != 0x80,
                          "RFC 5545 folding split a multi-byte UTF-8 code point!");
                }
            }
            pos = crlf + 2;
        }
        check(sawFoldedContinuation, "Long Vietnamese SUMMARY/DESCRIPTION must be folded with CRLF+SPACE");

        // Unfold theo RFC 5545 §3.1 (xóa mọi "\r\n ") phải khôi phục nguyên vẹn text đã escape
        std::string unfolded;
        for (std::size_t i = 0; i < vnIcs.size(); ) {
            if (i + 2 < vnIcs.size() && vnIcs[i] == '\r' && vnIcs[i + 1] == '\n' && vnIcs[i + 2] == ' ') {
                i += 3;
            } else {
                unfolded.push_back(vnIcs[i++]);
            }
        }
        check(unfolded.find("SUMMARY:" + IcsExporter::escapeText(longVnSummary) + "\r\n") != std::string::npos,
              "Unfolded SUMMARY must match escaped Vietnamese text byte-for-byte");
        check(unfolded.find("C:\\\\Study\\\\OOP\\, mục tiêu\\; hoàn thành 100%\\nDòng 2") != std::string::npos,
              "Backslash, comma, semicolon, and CRLF escaping must be preserved after unfolding");
    }
    std::print("[PASS] REM-203 RFC 5545 line folding (<=75 octets), UTF-8 boundary, escaping & edge cases!\n");
    std::print("=== TAT CA TEST TASK-16 DA VUOT QUA [100% PASS] ===\n");
    return 0;
}
