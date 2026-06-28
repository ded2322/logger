# Logger

A header-only logger that supports multi-threading.

Example usage logger
```cpp
int main() {
    #include <vector>
    #include <logs.cpp>
    Logger::LoggerFiles log_files("test.txt", Logger::LogLevel::ALL);
    std::vector<std::thread> threads;

    auto lambda_generate_log_info = [&log_files]() {
        for (int a{ 0 }; a < 256; a++) {
            log_files.Error("error");
            log_files.Info("info");
            log_files.Debug("debug");
        }
    };

    for (int a = 0; a < 5; ++a) {
        threads.emplace_back(lambda_generate_log_info);
    }

    for (auto& t : threads) {
        t.join();
    }
}
```
