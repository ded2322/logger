#pragma once

#include <string>
#include <chrono>
#include <array>
#include <mutex>
#include <fstream>
#include <thread>

namespace Logger {
    static constexpr size_t CAPACITY = 256;

    enum class DebugLevel { ALL, DEBUG, INFO, WARNING, ERROR };

    struct Buffer {
        DebugLevel debug_level;
        std::chrono::system_clock::time_point timestamp;
        std::string msg_error;
    };

    class Worker {
    public:
        Worker(const char* file_path);
        ~Worker();

        void run();
        void notification( std::array<Buffer, CAPACITY> buffer_data, DebugLevel debug_level );
        void write_logs_2_files();

    private:
        std::ofstream m_output_file;
        std::jthread m_thread;
        std::mutex m_mutex;
        std::condition_variable m_cond_var;

        std::array<Buffer, CAPACITY> m_buffer;
        DebugLevel m_debug_level;
        bool m_work = false;
    };

    class LoggerFiles {
    public:
        // consturctors
        LoggerFiles(const char* file_path, DebugLevel min_debug_level);
        ~LoggerFiles();

        // methods logs
        void Warnig(const std::string& error_msg);
        void Error(const std::string& error_msg);
        void Debug(const std::string& error_msg);
        void Info(const std::string& error_msg);

    private:
        void put(const DebugLevel& debug_level, const std::string& error_msg);

    private: 
        DebugLevel m_min_debug_level;
        Worker m_woker;
        std::array<Buffer, CAPACITY> m_slots;
        size_t m_head{ 0 };
        size_t m_tail{ 0 };

        std::mutex m_mutex;
    };

};