#pragma once

#include <string>
#include <chrono>
#include <array>
#include <mutex>
#include <fstream>
#include <thread>
#include <atomic>

namespace Logger {
    static constexpr size_t CAPACITY = 256;

    enum class LogLevel { ALL, DEBUG, INFO, WARNING, ERROR };

    struct Buffer {
        LogLevel debug_level;
        std::chrono::system_clock::time_point timestamp;
        std::string msg_error;
    };

    class LoggerFiles {
    public:
        // consturctors
        LoggerFiles(const char* file_path, LogLevel min_debug_level = LogLevel::ALL);
        ~LoggerFiles();

        // ----- Debug level -----
        void Warnig(const std::string& error_msg) {
            put(LogLevel::WARNING, error_msg);
        }

        void Error(const std::string& error_msg) {
            put(LogLevel::ERROR, error_msg);
        }

        void Debug(const std::string& error_msg) {
            put(LogLevel::DEBUG, error_msg);
        }

        void Info(const std::string& error_msg) {
            put(LogLevel::INFO, error_msg);
        }

    private:
        void put(const LogLevel& debug_level, const std::string& error_msg);
        void processor();

    private: 
        LogLevel m_debug_level;
        std::array<Buffer, CAPACITY> m_buffer;
        std::ofstream m_output_file;

        size_t m_head{ 0 };
        size_t m_tail { 0 };
        std::string m_file_path;
        std::atomic<bool> m_stop = { false };

        std::jthread m_worker;
        std::mutex m_mutex;
        std::condition_variable m_cond_var;
        
    };

};