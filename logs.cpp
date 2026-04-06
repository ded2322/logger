#include <iostream>
#include <format>

#include "logs.h"

using namespace Logger;

Worker::Worker(const char* file_path) : m_output_file(file_path) {
    if (!m_output_file.is_open()) throw std::runtime_error("Failed opening file");
    m_thread = std::jthread(&Worker::run, this);
}
Worker::~Worker() {
    {
        std::lock_guard lock(m_mutex);
        m_work = false;
    }
    m_cond_var.notify_one();

    if (m_thread.joinable()) m_thread.join();

    m_output_file.close();
}

void Worker::write_logs_2_files() {

    const auto lambda_2_string = [](DebugLevel& debug_level) {
        switch (debug_level) {
        case DebugLevel::DEBUG: return "DEBUG";
        case DebugLevel::INFO: return "INFO";
        case DebugLevel::WARNING: return "WARNING";
        case DebugLevel::ERROR: return "ERROR";
        default: return "Unknown debug level";
        };
        };

    for (int i{ 0 }; i < m_buffer.size(); i++) {
        auto current_buffer = m_buffer[i];
        if (current_buffer.debug_level > m_debug_level) continue;
        m_output_file << "[" << lambda_2_string(current_buffer.debug_level) << "] " << current_buffer.msg_error
            << std::format(" {:%Y-%m-%d %H:%M:%S}", current_buffer.timestamp) << "\n";
    }

    m_output_file.flush();
}

void Worker::run() {
    while (true) {
        std::unique_lock lock(m_mutex);
        m_cond_var.wait(lock,[this] {
            return m_work;
            }
        );

        if (!m_work) return;
        lock.unlock();
        write_logs_2_files();
        m_work = false;
    }
}

void Worker::notification( std::array<Buffer, CAPACITY> buffer_data, DebugLevel debug_level ) {
    {
        std::lock_guard lock(m_mutex);

        m_buffer = std::move(buffer_data);
        m_debug_level = std::move(debug_level);

        m_work = true;
    }

    m_cond_var.notify_one();
}

LoggerFiles::LoggerFiles(
    const char* file_path, DebugLevel min_debug_level = DebugLevel::ALL
) : m_min_debug_level(min_debug_level), m_woker(file_path) {}

LoggerFiles::~LoggerFiles() {
    if (m_head != m_tail) m_woker.notification(std::move(m_slots), std::move(m_min_debug_level));
}

void Logger::LoggerFiles::Warnig(const std::string& error_msg) {
    put(DebugLevel::WARNING, error_msg);
}

void Logger::LoggerFiles::Error(const std::string& error_msg) {
    put(DebugLevel::ERROR, error_msg);
}

void Logger::LoggerFiles::Debug(const std::string& error_msg) {
    put(DebugLevel::DEBUG, error_msg);
}

void Logger::LoggerFiles::Info(const std::string& error_msg) {
    put(DebugLevel::INFO, error_msg);
}

void Logger::LoggerFiles::put(const DebugLevel& debug_level, const std::string& error_msg) {
    std::lock_guard lock(m_mutex);
    m_slots[m_tail] = { debug_level, std::chrono::system_clock::now(), error_msg };
    m_tail = (m_tail + 1) % CAPACITY;


    if (((m_tail + 1) % CAPACITY) == m_head) {
        m_woker.notification(std::move(m_slots), std::move(m_min_debug_level));
        m_head = {0};
        m_tail = {0};
    }
}

int main() {
    #include <vector>
    
    Logger::LoggerFiles log_files("test.txt", Logger::DebugLevel::ALL);
    std::vector<std::thread> threads;

    auto lambda_generate_log_info = [&log_files]() {
        for (int a{ 0 }; a < 100; a++) {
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
