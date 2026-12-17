#include "tools/memory_tool.h"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "[FAILED] " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    using namespace edu_schedule;

    // Tạo file database nháp phục vụ kiểm thử độc lập (theo yêu cầu TASK-12)
    const std::filesystem::path testDbPath = "test_memory.db";
    std::error_code ec;
    std::filesystem::remove(testDbPath, ec);

    std::cout << "=== BAT DAU KIEM THU TASK-12: MEMORY TOOL & SQLITE ===\n";

    MemorySaveTool saveTool(testDbPath);
    MemorySearchTool searchTool(testDbPath);

    // 1. Kiểm tra đã tạo đầy đủ 5 bảng SQLite theo schema TASK-04
    check(std::filesystem::exists(testDbPath), "File test_memory.db khong ton tai");
    check(saveTool.hasTable("courses"), "Thieu bang courses");
    check(saveTool.hasTable("tasks"), "Thieu bang tasks");
    check(saveTool.hasTable("task_dependencies"), "Thieu bang task_dependencies");
    check(saveTool.hasTable("memories"), "Thieu bang memories");
    check(saveTool.hasTable("memory_embeddings"), "Thieu bang memory_embeddings");
    std::cout << "[PASS] 1. Khoi tao day du 5 bang SQLite theo schema TASK-04.\n";

    // 2. Kiểm tra lưu ký ức (memory_save) bằng văn bản thuần và bằng JSON
    const ToolResult save1 = saveTool.execute("Hạn nộp đồ án OOP là ngày 30/10/2026");
    check(save1.success, "Luu ky uc van ban thuan that bai");

    const ToolResult save2 = saveTool.execute(R"({
        "memory_id": "mem_oop_01",
        "content": "Sinh viên cần thêm 25% thời gian cho bài tập C++ có SQLite",
        "source_type": "course",
        "source_id": "OOP"
    })");
    check(save2.success, "Luu ky uc JSON that bai");
    std::cout << "[PASS] 2. Luu ky uc (memory_save) vao SQLite thanh cong.\n";

    // 3. Kiểm tra truy vấn ký ức (memory_search) theo từ khóa
    const ToolResult search1 = searchTool.execute("30/10/2026");
    check(search1.success, "Tim kiem ky uc 1 that bai");
    const auto json1 = nlohmann::json::parse(search1.message);
    check(json1["count"].get<int>() == 1, "So luong ket qua tim kiem 1 sai");
    check(
        json1["results"][0]["content"].get<std::string>().find("30/10/2026") != std::string::npos,
        "Noi dung tim kiem 1 sai");

    const ToolResult search2 = searchTool.execute(R"({"query": "SQLite", "limit": 5})");
    check(search2.success, "Tim kiem ky uc 2 that bai");
    const auto json2 = nlohmann::json::parse(search2.message);
    check(json2["count"].get<int>() == 1, "So luong ket qua tim kiem 2 sai");
    check(json2["results"][0]["memory_id"] == "mem_oop_01", "Ma memory_id tim kiem 2 sai");
    std::cout << "[PASS] 3. Truy van ky uc (memory_search) chinh xac.\n";

    // 4. Kiểm tra chống SQL Injection và xử lý đầu vào rỗng
    const ToolResult sqlInjection = searchTool.execute("' OR '1'='1'; DROP TABLE memories; --");
    check(sqlInjection.success, "Truy van SQL injection test that bai");
    check(saveTool.hasTable("memories"), "Bang memories bi xoa do SQL injection");
    const ToolResult emptySave = saveTool.execute("   ");
    check(!emptySave.success, "Khong bat loi dau vao rong cho memory_save");
    const ToolResult emptySearch = searchTool.execute("");
    check(!emptySearch.success, "Khong bat loi dau vao rong cho memory_search");
    std::cout << "[PASS] 4. Kiem tra Prepared Statement chong SQL Injection va bat loi dau vao.\n";

    // 5. REM-204: Kiểm thử ranked keyword retrieval & tái hiện AGENT-02
    check(saveTool.execute(R"({
        "memory_id": "mem_study_time",
        "content": "Tôi thường học hiệu quả nhất từ 19 giờ đến 21 giờ.",
        "source_type": "preference",
        "source_id": "study_habit"
    })").success, "Luu memory AGENT-02 that bai");

    check(saveTool.execute(R"({
        "memory_id": "mem_study_other",
        "content": "Lịch học môn Cấu trúc dữ liệu vào sáng thứ Ba.",
        "source_type": "note",
        "source_id": "CSC10004"
    })").success, "Luu memory phu that bai");

    // 5a. Non-contiguous Vietnamese keywords (AGENT-02 reproduction!)
    const auto agent02Res = searchTool.execute(R"({"query": "khung giờ học hiệu quả", "limit": 5})");
    check(agent02Res.success, "Tim kiem AGENT-02 that bai");
    const auto agent02Json = nlohmann::json::parse(agent02Res.message);
    check(agent02Json["count"].get<int>() >= 1, "AGENT-02 phai tim thay ban ghi khung gio hoc");
    check(agent02Json["results"][0]["memory_id"] == "mem_study_time",
          "AGENT-02 ban ghi top-1 phai la mem_study_time");
    check(agent02Json["results"][0]["content"].get<std::string>().find("19 giờ đến 21 giờ") != std::string::npos,
          "AGENT-02 phai tra ve dung noi dung 19 gio den 21 gio");

    // 5b. Vietnamese capitalization & punctuation
    const auto capRes = searchTool.execute(R"({"query": "HỌC HIỆU QUẢ?!", "limit": 5})");
    check(capRes.success, "Tim kiem chu hoa tieng Viet + dau cau that bai");
    const auto capJson = nlohmann::json::parse(capRes.message);
    check(capJson["count"].get<int>() >= 1 && capJson["results"][0]["memory_id"] == "mem_study_time",
          "Chu hoa tieng Viet va dau cau phai khop mem_study_time");

    // 5c. Contiguous keywords outrank scattered matches & exact substring ranks highest
    const auto singleKw = searchTool.execute("SQLite");
    check(singleKw.success && nlohmann::json::parse(singleKw.message)["count"].get<int>() == 1,
          "Single keyword match failed");

    const auto multiContig = searchTool.execute("Cấu trúc dữ liệu");
    check(multiContig.success &&
          nlohmann::json::parse(multiContig.message)["results"][0]["memory_id"] == "mem_study_other",
          "Multiple contiguous Vietnamese keywords failed");

    // 5d. Unrelated query & no result
    const auto unrelated = searchTool.execute("thời tiết Đà Lạt cuối tuần");
    check(unrelated.success && nlohmann::json::parse(unrelated.message)["count"].get<int>() == 0,
          "Unrelated query must return 0 results");

    // 5e. Duplicate entries (same content with auto IDs) & limit enforcement
    check(saveTool.execute("Ghi chú ôn thi Toán rời rạc").success, "Duplicate entry 1");
    check(saveTool.execute("Ghi chú ôn thi Toán rời rạc").success, "Duplicate entry 2");
    const auto dupSearch = searchTool.execute(R"({"query": "Toán rời rạc", "limit": 1})");
    check(dupSearch.success && nlohmann::json::parse(dupSearch.message)["count"].get<int>() == 1,
          "Limit=1 must cap duplicate results to 1");
    const auto dupSearchAll = searchTool.execute(R"({"query": "Toán rời rạc", "limit": 5})");
    check(dupSearchAll.success && nlohmann::json::parse(dupSearchAll.message)["count"].get<int>() == 2,
          "Auto-generated memory IDs must not collide on rapid duplicate saves");

    // 5f. Persistence after restart (new MemorySearchTool instance on same SQLite file)
    {
        MemorySearchTool restartedSearch(testDbPath);
        const auto persistRes = restartedSearch.execute("giờ học hiệu quả nhất");
        check(persistRes.success, "Persistence search after restart failed");
        const auto persistJson = nlohmann::json::parse(persistRes.message);
        check(persistJson["count"].get<int>() >= 1 &&
              persistJson["results"][0]["memory_id"] == "mem_study_time",
              "Persisted memory must be retrieved after restart");
    }
    std::cout << "[PASS] 5. REM-204 ranked keyword retrieval, Vietnamese UTF-8, AGENT-02 & persistence.\n";

    // Dọn dẹp file database nháp sau khi test xong
    std::filesystem::remove(testDbPath, ec);
    std::cout << "=== TAT CA TEST TASK-12 DA VUOT QUA [100% PASS] ===\n";
    return 0;
}
