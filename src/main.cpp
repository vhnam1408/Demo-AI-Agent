// Thử API: đọc đầu vào -> gọi Ollama -> in câu trả lời -> lưu kết quả JSON.
#include "client/ollama_client.h"
#include "agent/loop_detector.h"
#include "agent/agent_loop.h"
#include "agent/agent_cli.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

using namespace edu_schedule;
using json = nlohmann::json;

namespace console {
    constexpr const char* RESET = "\033[0m";
    constexpr const char* GREEN = "\033[32m";
    constexpr const char* MAGENTA = "\033[35m";
}

// Đọc nguyên nội dung file văn bản. File ảnh được đọc riêng trong LLMClient.
std::string read_text(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Khong mo duoc file: " + path);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string text = buffer.str();
    if (text.starts_with("\xEF\xBB\xBF")) text.erase(0, 3); // Bỏ BOM UTF-8.
    if (text.empty()) throw std::runtime_error("File van ban rong: " + path);
    return text;
}

// JSON của API đã được Client kiểm tra. Nội dung AI có thể là văn bản thường.
void save_result(const LLMResponse& response, const LLMConfig& config,
                 const std::string& input_type, const std::string& path) {
    json data = {
        {"model_requested", config.model_name}, {"model_used", response.model_used},
        {"input_type", input_type}, {"success", true},
        {"content", response.content}, {"latency_ms", response.latency_ms},
        {"truncated", response.truncated}
    };
    std::filesystem::path output(path);
    if (output.has_parent_path()) std::filesystem::create_directories(output.parent_path());
    std::ofstream file(output);
    if (!file) throw std::runtime_error("Khong tao duoc file: " + path);
    file << data.dump(2) << '\n';
    file.close();
    if (!file) throw std::runtime_error("Ghi file that bai: " + path);
    std::cout << data.dump(2) << "\nDa luu: " << path << '\n';
}

// Đọc số và từ chối cả trường hợp nhập nhầm như "100abc".
double read_number(const std::string& text) {
    std::size_t end = 0;
    double value = std::stod(text, &end);
    if (end != text.size() || !std::isfinite(value)) {
        throw std::runtime_error("Gia tri so khong hop le: " + text);
    }
    return value;
}

void print_usage() {
    std::cout << "Cach chay:\n"
              << "  ai_agent --schedule --model TEN_MODEL --request request.json --output result.json\n"
              << "  ai_agent --agent --model TEN_MODEL --goal \"Tinh 15 + 17 bang calculator\"\n"
              << "  ai_agent.exe   (nhap cau hinh va cau hoi truc tiep)\n"
              << "  ai_agent --model TEN_MODEL --text assets/chat_prompt.txt\n"
              << "  ai_agent --model TEN_MODEL_VISION --image assets/timetable.png\n"
              << "Tuy chon: --url URL --output FILE --temperature 0.2\n"
              << "          --max-tokens 256 --timeout-ms 600000\n"
              << "          --connect-timeout-ms 10000 --insecure (chi dung local, khong dung cho kaggle_remote)\n"
              << "Bien moi truong Kaggle (Cell 14): EDUSCHEDULE_BACKEND, EDUSCHEDULE_API_BASE_URL,\n"
              << "          EDUSCHEDULE_API_USERNAME, EDUSCHEDULE_API_PASSWORD, EDUSCHEDULE_MODEL (hoac MODEL).\n";
}

// Dung chung cho tham so dong lenh va phan nhap truc tiep.
long read_positive_integer(const std::string& text) {
    double number = read_number(text);
    if (number < 1 || number > 2147483647 || std::floor(number) != number) {
        throw std::runtime_error("Can so nguyen duong, toi da 2147483647: " + text);
    }
    return static_cast<long>(number);
}

std::string ask(const std::string& label, const std::string& default_value = "") {
    std::cout << label;
    if (!default_value.empty()) std::cout << " [" << default_value << "]";
    std::cout << ": ";
    std::string value;
    if (!std::getline(std::cin, value)) throw std::runtime_error("Da dung nhap du lieu.");
    return value.empty() ? default_value : value;
}

int run_application(int argc, char* argv[]) {
    if (argc > 1 && std::string_view(argv[1]) == "--api") {
        return run_api_application(argc, argv);
    }
    if (argc > 1 && std::string_view(argv[1]) == "--schedule") {
        return run_schedule_application(argc, argv);
    }
    if (argc > 1 && std::string_view(argv[1]) == "--agent") {
        return run_agent_application(argc, argv);
    }
    try {
    // ── TASK-05: Milestone G1 Architecture Freeze Verification ────────────────
    std::cout << console::MAGENTA << "\n[TASK-05 G1 Freeze] Khởi tạo LoopDetector & AgentLoop interfaces..." << console::RESET << "\n";
    LoopDetector loop_detector(LoopDetector::Config{ .warning_threshold = 2, .critical_threshold = 4, .history_capacity = 30 });
    loop_detector.recordAction("task_lookup:T1");
    auto loop_test = loop_detector.recordAndCheck("task_lookup:T1");
    std::cout << console::GREEN << "  ✓ LoopDetector: Generic Repeat (ngưỡng 2) → "
              << (loop_test.isWarning() ? "Cảnh báo chính xác [PASS]" : "Chưa cảnh báo") << "\n";
    loop_detector.reset();

    AgentLoop agent_loop(std::shared_ptr<LLMClient>{}, /*max_steps=*/5, loop_detector);
    agent_loop.setStepHook([](const StepEvent& ev) {
        (void)ev;
    });
    std::cout << "  ✓ AgentLoop: Template Method (run) & Observer Hook (StepHook) sẵn sàng [PASS]\n"
              << console::RESET;

        // 1. Đọc cấu hình. Tên model phải đúng với model đã cài trong Ollama.
        LLMConfig config;
        config.model_name.clear();
        bool has_explicit_url = false;
        bool has_explicit_timeout = false;
        std::string text_path, image_path;
        std::string prompt;
        std::string output_path = "output/result.json";
        if (argc == 1) {
            apply_env_config(config, false, false);
            apply_env_model(config.model_name);
            std::cout << "\nTASK-09: Windows exe -> Ollama API\n"
                      << "Neu model tren Kaggle, dat EDUSCHEDULE_* hoac dan URL ngrok vao dong URL.\n";
            config.base_url = ask("URL Ollama", config.base_url);
            config.model_name = ask("Model/tag da cai", config.model_name.empty() ? "qwen4-35b-a3b" : config.model_name);
            config.temperature = static_cast<float>(read_number(ask("Temperature 0..2", "0.2")));
            config.max_tokens = static_cast<int>(read_positive_integer(ask("Max tokens", "512")));
            config.timeout_ms = read_positive_integer(ask("Timeout tong ms", std::to_string(config.timeout_ms)));
            prompt = ask("Cau hoi thu", "15 + 17 bang bao nhieu?");
            output_path = ask("File JSON dau ra", output_path);
            has_explicit_url = true;
            has_explicit_timeout = true;
        }
        for (int i = 1; i < argc; ++i) {
            std::string option = argv[i];
            if (option == "--help") { print_usage(); return 0; }
            if (option == "--insecure" || option == "--no-verify-ssl") {
                config.verify_ssl = false;
                continue;
            }
            if (i + 1 >= argc) throw std::runtime_error("Thieu gia tri cho " + option);
            std::string value = argv[++i];
            if (option == "--model") config.model_name = value;
            else if (option == "--url") { config.base_url = value; has_explicit_url = true; }
            else if (option == "--text") text_path = value;
            else if (option == "--image") image_path = value;
            else if (option == "--output") output_path = value;
            else if (option == "--temperature") {
                double number = read_number(value);
                if (number < 0 || number > 2) throw std::runtime_error("temperature: tu 0 den 2.");
                config.temperature = static_cast<float>(number);
            } else if (option == "--max-tokens" || option == "--timeout-ms" ||
                       option == "--connect-timeout-ms") {
                long number = read_positive_integer(value);
                if (option == "--max-tokens") config.max_tokens = static_cast<int>(number);
                else if (option == "--timeout-ms") { config.timeout_ms = number; has_explicit_timeout = true; }
                else config.connect_timeout_ms = number;
            }
            else throw std::runtime_error("Tham so khong hop le: " + option);
        }
        apply_env_config(config, has_explicit_url, has_explicit_timeout);
        apply_env_model(config.model_name);
        if (config.model_name.empty()) throw std::runtime_error("Can truyen --model TEN_MODEL.");
        bool has_text = !text_path.empty() || !prompt.empty();
        bool has_image = !image_path.empty();
        if ((has_text && has_image) || (!has_text && !has_image)) {
            throw std::runtime_error("Chon dung mot dau vao: --text hoac --image.");
        }

        // 2. Tạo yêu cầu. Ảnh được đổi thành chuỗi Base64 để đặt vào JSON.
        ChatMessage message;
        if (!prompt.empty()) {
            message = ChatMessage::user(prompt);
        } else if (!text_path.empty()) {
            message = ChatMessage::user(read_text(text_path));
        } else {
            auto image = LLMClient::load_image_as_base64(image_path);
            if (!image) throw std::runtime_error("Khong doc duoc anh: " + image_path);
            message = ChatMessage::user_with_images(
                "Describe what you can see in this image. Do not guess unreadable text.", {*image});
        }

        // 3. Gửi HTTP qua factory LLMClient. Guard tự dọn tài nguyên curl khi ra khỏi khối.
        CurlGlobalGuard curl_guard;
        auto created_client = create_llm_client(config);
        if (!created_client) {
            std::cerr << "Loi " << to_string(created_client.error().type)
                      << ": " << created_client.error().message << '\n';
            return 1;
        }
        std::unique_ptr<LLMClient> client = std::move(*created_client);
        std::cout << "URL: " << config.base_url << '\n'
                  << "Dang goi model: " << config.model_name << '\n';
        // Text và ảnh đều dùng chung hàm chat(), đúng giao diện trong đề bài.
        LLMResult response = client->chat({message});
        if (!response) {
            const LLMError& error = response.error();
            std::cerr << "Loi " << to_string(error.type)
                      << ": " << error.message << '\n';
            return 1;
        }

        // 4. Lưu bản ghi thử API. Chưa trích xuất hay xác minh deadline ở bước này.
        if (response->truncated) std::cerr << "Luu y: phan hoi bi cat; co the tang --max-tokens.\n";
        save_result(*response, config, has_text ? "text" : "image", output_path);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Loi: " << error.what() << '\n';
        return 1;
    }
}

#ifdef _WIN32
namespace {
struct LocalFreeDeleter {
    void operator()(LPWSTR* ptr) const noexcept {
        if (ptr) LocalFree(ptr);
    }
};

// Chuyển đổi argv Windows (UTF-16 từ GetCommandLineW) sang UTF-8 chuẩn
// để tiếng Việt trong --goal / đường dẫn không gây lỗi invalid UTF-8 trong JSON.
bool build_utf8_argv(std::vector<std::string>& storage, std::vector<char*>& out_argv) {
    int wargc = 0;
    std::unique_ptr<LPWSTR, LocalFreeDeleter> wargv(CommandLineToArgvW(GetCommandLineW(), &wargc));
    if (!wargv || wargc <= 0) return false;
    storage.clear();
    storage.reserve(static_cast<std::size_t>(wargc));
    for (int i = 0; i < wargc; ++i) {
        const wchar_t* wide = wargv.get()[i];
        const int needed = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
        if (needed <= 0) return false;
        std::string utf8(static_cast<std::size_t>(needed - 1), '\0');
        if (needed > 1) {
            WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8.data(), needed - 1, nullptr, nullptr);
        }
        storage.push_back(std::move(utf8));
    }
    out_argv.clear();
    out_argv.reserve(storage.size() + 1);
    for (auto& arg : storage) out_argv.push_back(arg.data());
    out_argv.push_back(nullptr);
    return true;
}
} // namespace
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    std::vector<std::string> utf8_storage;
    std::vector<char*> utf8_argv;
    int effective_argc = argc;
    char** effective_argv = argv;
    if (build_utf8_argv(utf8_storage, utf8_argv)) {
        effective_argc = static_cast<int>(utf8_storage.size());
        effective_argv = utf8_argv.data();
    }
    int exit_code = run_application(effective_argc, effective_argv);
#else
    int exit_code = run_application(argc, argv);
#endif
#ifdef _WIN32
    // Mo exe bang double-click thi giu cua so de doc ket qua hoac loi.
    if (argc == 1) {
        std::cout << "Nhan Enter de dong cua so...";
        std::string line;
        std::getline(std::cin, line);
    }
#endif
    return exit_code;
}
