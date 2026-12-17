// Kiểm tra Client và std::expected, không cần cài model Ollama.
#include "client/ollama_client.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <type_traits>

using namespace edu_schedule;

void check(bool passed, const char* message) {
    if (!passed) throw std::runtime_error(message);
}

void set_env_var(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value && *value) setenv(name, value, 1);
    else unsetenv(name);
#endif
}

void check_error(const LLMResult& result, LLMErrorType type) {
    check(!result, "Expected an error, received a value");
    if (result.error().type != type) {
        throw std::runtime_error(std::string("Expected ") + std::string(to_string(type)) +
            ", received " + std::string(to_string(result.error().type)) + ": " + result.error().message);
    }
    check(!result.error().message.empty(), "Error message must not be empty");
}

int main(int argc, char* argv[]) {
    static_assert(std::is_same_v<LLMResult, std::expected<LLMResponse, LLMError>>);
    auto file = std::filesystem::temp_directory_path() /
        ("ollama_base64_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".png");
    try {
        CurlGlobalGuard guard;
        OllamaClient client;
        check_error(client.chat(std::vector<ChatMessage>{}), LLMErrorType::InvalidRequest);

        // Cấu hình sai phải bị từ chối trước khi gửi HTTP.
        for (int test = 0; test < 16; ++test) {
            LLMConfig config;
            if (test == 0) config.model_name = " ";
            if (test == 1) config.base_url = "file:///not-http";
            if (test == 2) config.temperature = -1;
            if (test == 3) config.temperature = std::numeric_limits<float>::quiet_NaN();
            if (test == 4) config.timeout_ms = 0;
            if (test == 5) config.connect_timeout_ms = -1;
            if (test == 6) config.api_username = "eduschedule"; // Thiếu password
            if (test == 7) config.api_password = "secret-value"; // Thiếu username
            if (test == 8) {
                config.backend = "kaggle_remote";
                config.base_url = "http://not-https.ngrok-free.dev";
                config.api_username = "eduschedule";
                config.api_password = "secret-value";
            }
            if (test == 9) {
                config.backend = "kaggle_remote";
                config.base_url = "https://example.ngrok-free.dev";
                config.verify_ssl = false; // Cấm --insecure cho kaggle_remote
                config.api_username = "eduschedule";
                config.api_password = "secret-value";
            }
            if (test == 10) {
                config.backend = "kaggle_remote";
                config.base_url = "https://example.ngrok-free.dev"; // Thiếu Basic Auth
            }
            if (test == 11) config.backend = ""; // Empty backend
            if (test == 12) config.backend = "unknown_backend"; // Unknown backend
            if (test == 13) config.base_url = ""; // Missing endpoint
            if (test == 14) config.base_url = "http://"; // Missing host
            if (test == 15) config.base_url = "http://local host:11434"; // Whitespace in URL
            client.set_config(config);
            auto rejected = client.chat("hello");
            check_error(rejected, LLMErrorType::InvalidRequest);
            check(rejected.error().message.find("secret-value") == std::string::npos,
                  "Password leaked in error message");
            auto checked_factory = create_llm_client(config);
            check(!checked_factory && checked_factory.error().type == LLMErrorType::InvalidRequest,
                  "create_llm_client(config) accepted invalid configuration");
            check(checked_factory.error().message.find("secret-value") == std::string::npos,
                  "Password leaked in factory error");
            check(create_llm_client(config.backend, config) == nullptr,
                  "create_llm_client(backend, config) must return nullptr on invalid config");
        }

        // Kiểm thử factory cho local_ollama, kaggle_remote, legacy ollama và moved-from safety.
        {
            LLMConfig local_cfg;
            local_cfg.backend = "local_ollama";
            local_cfg.base_url = "http://127.0.0.1:11434";
            local_cfg.model_name = "qwen3.8:27b";
            auto f_local = create_llm_client(local_cfg);
            check(f_local && *f_local != nullptr && (*f_local)->get_config().backend == "local_ollama",
                  "create_llm_client(local_ollama) failed");
            auto f_local2 = create_llm_client("local_ollama", local_cfg);
            check(f_local2 != nullptr && f_local2->get_config().backend == "local_ollama",
                  "2-arg create_llm_client(local_ollama) failed");

            auto f_legacy = create_llm_client("ollama", local_cfg);
            check(f_legacy != nullptr && f_legacy->get_config().backend == "ollama",
                  "2-arg legacy create_llm_client(ollama) failed");

            LLMConfig remote_cfg = local_cfg;
            remote_cfg.backend = "kaggle_remote";
            remote_cfg.base_url = "https://example.ngrok-free.dev";
            remote_cfg.api_username = "eduschedule";
            remote_cfg.api_password = "secret-value";
            auto f_remote = create_llm_client(remote_cfg);
            check(f_remote && *f_remote != nullptr && (*f_remote)->get_config().backend == "kaggle_remote",
                  "create_llm_client(kaggle_remote) failed");
            auto f_remote2 = create_llm_client("kaggle_remote", remote_cfg);
            check(f_remote2 != nullptr && f_remote2->get_config().backend == "kaggle_remote",
                  "2-arg create_llm_client(kaggle_remote) failed");

            check(create_llm_client("", local_cfg) == nullptr, "Empty backend accepted");
            check(create_llm_client("mock", local_cfg) == nullptr, "Mock fallback must not occur");
            check(create_llm_client("openai", local_cfg) == nullptr, "Unknown backend accepted");

            // Moved-from OllamaClient không được crash (kể cả khi set_config lại sau move).
            OllamaClient src(local_cfg);
            OllamaClient dst(std::move(src));
            auto moved_res = src.chat("after move");
            check_error(moved_res, LLMErrorType::NetworkError);
            src.set_config(local_cfg);
            check_error(src.chat("after move and set_config"), LLMErrorType::NetworkError);
        }

        // Kiểm tra cấu hình mặc định Qwen4, ánh xạ MODEL/EDUSCHEDULE_MODEL và format schema ($ref).
        {
            const LLMConfig default_cfg;
            check(default_cfg.model_name == "qwen4-35b-a3b", "Default model must be qwen4-35b-a3b");
            check(default_cfg.max_tokens == 2048, "Default max_tokens must match Strata default 2048");

            const std::string saved_edu_model = std::getenv("EDUSCHEDULE_MODEL") ? std::getenv("EDUSCHEDULE_MODEL") : "";
            const std::string saved_model = std::getenv("MODEL") ? std::getenv("MODEL") : "";
            auto restore_model_env = [&]() {
                set_env_var("EDUSCHEDULE_MODEL", saved_edu_model.c_str());
                set_env_var("MODEL", saved_model.c_str());
            };
            try {
                // 1. CLI tường minh thắng cả EDUSCHEDULE_MODEL và MODEL
                set_env_var("EDUSCHEDULE_MODEL", "qwen3.8:27b");
                set_env_var("MODEL", "qwen4-35b-a3b");
                std::string m = "cli-override";
                apply_env_model(m);
                check(m == "cli-override", "CLI model must override env");

                // 2. EDUSCHEDULE_MODEL thắng MODEL
                m.clear();
                apply_env_model(m);
                check(m == "qwen3.8:27b", "EDUSCHEDULE_MODEL must take precedence over MODEL");

                // 3. Khi EDUSCHEDULE_MODEL rỗng, đọc MODEL từ Cell 14 notebook
                set_env_var("EDUSCHEDULE_MODEL", "");
                m.clear();
                apply_env_model(m);
                check(m == "qwen4-35b-a3b", "MODEL env fallback failed");
            } catch (...) {
                restore_model_env();
                throw;
            }
            restore_model_env();

            // JSON Schema chứa $ref/$dynamicRef/$recursiveRef phải bị từ chối trước HTTP.
            for (const char* bad_schema : {
                R"({"type":"object","$ref":"#/$defs/a"})",
                R"({"type":"object","properties":{"x":{"$dynamicRef":"#a"}}})",
                R"({"type":"object","items":{"$recursiveRef":"#"}})",
                "not-valid-json"
            }) {
                LLMConfig fmt_cfg;
                fmt_cfg.base_url = "http://127.0.0.1:1";
                fmt_cfg.model_name = "qwen4-35b-a3b";
                fmt_cfg.response_format = bad_schema;
                OllamaClient fmt_client(fmt_cfg);
                check_error(fmt_client.chat("hello"), LLMErrorType::InvalidRequest);
            }
        }

        // Các byte mẫu kiểm tra Base64, không phải ảnh thật để model nhận diện.
        const std::vector<std::string> bytes = {"f", "fo", "foo"};
        const std::vector<std::string> expected = {"Zg==", "Zm8=", "Zm9v"};
        for (std::size_t i = 0; i < bytes.size(); ++i) {
            { std::ofstream output(file, std::ios::binary); output << bytes[i]; }
            check(LLMClient::load_image_as_base64(file) == expected[i], "Base64 mismatch");
        }
        std::filesystem::remove(file);
        check(!LLMClient::load_image_as_base64(file), "Missing image must fail");

        // Kiểm tra nạp CA bundle từ CURL_CA_BUNDLE / SSL_CERT_FILE và kiểm tra file tồn tại/đọc được.
        {
            const auto temp_dir = std::filesystem::temp_directory_path() /
                ("ollama_ca_test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
            std::filesystem::create_directories(temp_dir);
            const auto ca1 = temp_dir / "ca1.pem";
            const auto ca2 = temp_dir / "ca2.pem";
            const auto empty_ca = temp_dir / "empty.pem";
            const auto missing_ca = temp_dir / "missing.pem";
            { std::ofstream out(ca1); out << "-----BEGIN CERTIFICATE-----\nTEST1\n-----END CERTIFICATE-----\n"; }
            { std::ofstream out(ca2); out << "-----BEGIN CERTIFICATE-----\nTEST2\n-----END CERTIFICATE-----\n"; }
            { std::ofstream out(empty_ca); }

            const std::string saved_curl_ca = std::getenv("CURL_CA_BUNDLE") ? std::getenv("CURL_CA_BUNDLE") : "";
            const std::string saved_ssl_ca = std::getenv("SSL_CERT_FILE") ? std::getenv("SSL_CERT_FILE") : "";
            auto restore_env = [&]() {
                set_env_var("CURL_CA_BUNDLE", saved_curl_ca.c_str());
                set_env_var("SSL_CERT_FILE", saved_ssl_ca.c_str());
                std::error_code cleanup_ec;
                std::filesystem::remove_all(temp_dir, cleanup_ec);
            };
            try {
                // 1. Không có biến môi trường -> chuỗi rỗng (dùng mặc định hệ thống)
                set_env_var("CURL_CA_BUNDLE", "");
                set_env_var("SSL_CERT_FILE", "");
                auto r0 = OllamaClient::resolve_ca_bundle();
                check(r0 && r0->empty(), "Unset CA env should return empty path");

                // 2. Chỉ đặt SSL_CERT_FILE -> đọc từ SSL_CERT_FILE
                set_env_var("SSL_CERT_FILE", ca2.string().c_str());
                auto r1 = OllamaClient::resolve_ca_bundle();
                check(r1 && *r1 == ca2.string(), "SSL_CERT_FILE fallback failed");

                // 3. Đặt cả CURL_CA_BUNDLE và SSL_CERT_FILE -> ưu tiên CURL_CA_BUNDLE
                set_env_var("CURL_CA_BUNDLE", ca1.string().c_str());
                auto r2 = OllamaClient::resolve_ca_bundle();
                check(r2 && *r2 == ca1.string(), "CURL_CA_BUNDLE priority failed");

                // 4. apply_env_config() nạp đúng ca_bundle_path
                LLMConfig env_cfg;
                apply_env_config(env_cfg, false, false);
                check(env_cfg.ca_bundle_path == ca1.string(), "apply_env_config did not load CURL_CA_BUNDLE");

                // 5. Đường dẫn không tồn tại, thư mục, hoặc file rỗng -> từ chối
                check(!OllamaClient::resolve_ca_bundle(missing_ca.string()), "Missing CA file accepted");
                check(!OllamaClient::resolve_ca_bundle(temp_dir.string()), "Directory CA path accepted");
                check(!OllamaClient::resolve_ca_bundle(empty_ca.string()), "Empty CA file accepted");

                // 6. OllamaClient::chat() với HTTPS + CA không tồn tại báo lỗi trước khi gửi mạng
                LLMConfig bad_ca_cfg;
                bad_ca_cfg.base_url = "https://127.0.0.1:1";
                bad_ca_cfg.model_name = "qwen3.8:27b";
                bad_ca_cfg.ca_bundle_path = missing_ca.string();
                client.set_config(bad_ca_cfg);
                auto bad_res = client.chat("hello");
                check_error(bad_res, LLMErrorType::NetworkError);
                check(bad_res.error().message.find("CA bundle") != std::string::npos,
                      "Expected clear CA bundle error message");

                // 7. Kiểm chứng CURLOPT_CAINFO chấp nhận đường dẫn đã phân giải trên handle libcurl thật
                CurlHandle probe_curl(curl_easy_init());
                check(probe_curl != nullptr, "curl_easy_init failed");
                check(curl_easy_setopt(probe_curl.get(), CURLOPT_CAINFO, r2->c_str()) == CURLE_OK,
                      "CURLOPT_CAINFO rejected resolved CA bundle path");
            } catch (...) {
                restore_env();
                throw;
            }
            restore_env();
        }

        // Server và cổng từ chối kết nối do ollama_http_test.py cung cấp.
        if (argc == 3) {
            LLMConfig config;
            config.base_url = argv[1];
            config.model_name = "valid";
            client.set_config(config);
            auto response = client.chat("hello");
            if (!response) std::cerr << response.error().message << '\n';
            check(response && response->total_tokens == 5 && response->http_status == 200,
                  "Valid response failed");
            for (const std::string model : {"bad-json", "bad-schema", "bad-metadata",
                    "missing-field", "negative-tokens", "large-tokens", "float-tokens",
                    "overflow-tokens", "bad-duration", "array-json", "null-json"}) {
                client.switch_model(model);
                check_error(client.chat("hello"), LLMErrorType::MalformedJson);
            }
            for (const auto& model : {"http-error", "not-found"}) {
                client.switch_model(model);
                response = client.chat("hello");
                check_error(response, LLMErrorType::HttpError);
                check(response.error().http_status == (std::string(model) == "http-error" ? 500 : 404),
                      "HTTP status was lost");
            }
            client.switch_model("done-reason-null");
            response = client.chat("hello");
            check(response && !response->truncated && response->http_status == 200,
                  "done_reason:null must be handled cleanly");

            client.switch_model("empty-content");
            response = client.chat("hello");
            check(response && response->content.empty(),
                  "Empty content response should succeed at transport layer");

            client.switch_model("ok-with-error");
            check_error(client.chat("hello"), LLMErrorType::HttpError);

            client.switch_model("disconnect");
            check_error(client.chat("hello"), LLMErrorType::NetworkError);

            config.model_name = "slow";
            config.timeout_ms = 30;
            client.set_config(config);
            check_error(client.chat("hello"), LLMErrorType::Timeout);

            config.base_url = argv[2];
            // Windows có thể mất hơn 1 giây để báo cổng đóng; tránh nhầm với timeout.
            config.timeout_ms = 5000;
            config.connect_timeout_ms = 5000;
            client.set_config(config);
            check_error(client.chat("hello"), LLMErrorType::ConnectionRefused);

            // Client phải dùng được sau lỗi và không nối lặp /api/chat.
            config.base_url = std::string(argv[1]) + "/api/chat/";
            config.model_name = "reconfigured";
            config.temperature = 0.5f;
            config.max_tokens = 64;
            client.set_config(config);
            response = client.chat("after errors");
            check(response && response->model_used == "reconfigured", "Client did not recover");
        }
        std::cout << "Ollama expected results, config, HTTP, network, timeout and JSON checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::error_code ignored;
        std::filesystem::remove(file, ignored);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
