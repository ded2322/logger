#include <iostream>
#include <format>
#include <deque>
#include <algorithm>

#include "logs.h"

using namespace Logger;

const char* debug_level_2string(LogLevel& debug_level) {
    switch (debug_level) {
    case LogLevel::DEBUG: return "DEBUG";
    case LogLevel::INFO: return "INFO";
    case LogLevel::WARNING: return "WARNING";
    case LogLevel::ERROR: return "ERROR";
    default: return "Unknown debug level";
    };
}

LoggerFiles::LoggerFiles(
    const char* file_path, LogLevel min_debug_level
) : m_debug_level(min_debug_level), m_file_path(file_path), m_stop(false) {

    m_worker = std::jthread(&LoggerFiles::processor, this);
    m_output_file.open(m_file_path, std::ios::app);
}

LoggerFiles::~LoggerFiles() { 
    m_stop = true;
    m_cond_var.notify_one();
}

void Logger::LoggerFiles::put(const LogLevel& debug_level, const std::string& error_msg) {
    std::lock_guard lock(m_mutex);
    m_buffer[m_tail] = { debug_level, std::chrono::system_clock::now(), error_msg };
    m_tail = (m_tail + 1) % CAPACITY;
    
    if (((m_tail + 1) % CAPACITY) == m_head) {
        m_cond_var.notify_one();
    }
}

void LoggerFiles::processor() {
    while (true) {
        std::array<Buffer, CAPACITY> local_buffer;

        std::unique_lock<std::mutex> lock(m_mutex);
        m_cond_var.wait(lock, [this] {
            return m_head != m_tail || m_stop;
        });
        std::swap(local_buffer, m_buffer);

        size_t l_head = m_head;
        size_t l_tail = m_tail;
        m_head = { 0 };
        m_tail = { 0 };

        lock.unlock();

        while (l_head != l_tail) {
            auto& current_buffer = local_buffer[l_head];
            if (current_buffer.debug_level >= m_debug_level) {
                m_output_file << "[" << debug_level_2string(current_buffer.debug_level) << "] " << current_buffer.msg_error
                    << std::format(" {:%Y-%m-%d %H:%M:%S}", current_buffer.timestamp) << "\n";
            }
            l_head = (l_head + 1) % CAPACITY;
        }

        m_output_file.flush();
        if (m_stop) break;
    }
    m_output_file.close();
}

// ----- 
