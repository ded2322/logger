#include <iostream>
#include <array>
#include <fstream>
#include <chrono>
#include <format>

static constexpr size_t CAPACITY = 256;

enum class DebugLevel { ALL, DEBUG, INFO, WARNING, ERROR };

struct Buffer {
    DebugLevel debug_level;
    std::chrono::system_clock::time_point timestamp;
    std::string msg_error;
};

class LoggerFiles {
public:
    LoggerFiles(const char* file_path, DebugLevel min_debug_level = DebugLevel::ALL)
        : m_output_file(file_path), m_min_debug_level(min_debug_level)
    {
        if (!m_output_file.is_open()) throw std::runtime_error("Failed opening file");
    }

    ~LoggerFiles() {
        m_output_file.close();
    }

    void Warnig(const std::string& error_msg) {
        put(DebugLevel::WARNING, error_msg);
    }

    void Error(const std::string& error_msg) {
        put(DebugLevel::ERROR, error_msg);
    }

    void Debug(const std::string& error_msg) {
        put(DebugLevel::DEBUG, error_msg);
    }

    void Info(const std::string& error_msg) {
        put(DebugLevel::INFO, error_msg);
    }

private:
    void put(DebugLevel debug_level, const std::string& error_msg) {
        bool is_full = ((m_tail + 1) % CAPACITY) == m_head;
        if (is_full) flush();

        m_slots[m_tail] = { debug_level, std::chrono::system_clock::now(), error_msg };
        m_tail = (m_tail + 1) % CAPACITY;
    }

    void flush() {
        while (m_head != m_tail) {
           Buffer& buffer = m_slots[m_head];
           if (buffer.debug_level >= m_min_debug_level ) {
               // [Log level][msg][time]
               m_output_file << "[" << level_2_string(buffer.debug_level) << "] " << buffer.msg_error
                   << std::format(" {:%Y-%m-%d %H:%M:%S}", buffer.timestamp) << "\n";
           }
           m_head = (m_head + 1) % CAPACITY;
        }
        m_head = 0;
        m_tail = 0;
        m_output_file.flush();
    }
    std::string level_2_string(DebugLevel debug_level) {
        switch (debug_level) {
        case DebugLevel::DEBUG: return "DEBUG";
        case DebugLevel::INFO: return "INFO";
        case DebugLevel::WARNING: return "WARNING";
        case DebugLevel::ERROR: return "ERROR";
        default: return "Unknown debug level";
        }
    }
private:

    std::ofstream m_output_file;
    std::array<Buffer, CAPACITY> m_slots;
    size_t m_head{ 0 };
    size_t m_tail{ 0 };
    DebugLevel m_min_debug_level;
};


int main() {
    LoggerFiles log_files("test.txt", DebugLevel::INFO);
    for (int a{ 0 }; a < 257; a++) {
        log_files.Error("error");
        log_files.Info("info");
        log_files.Debug("debug");
    }
}
