#pragma once

#include <iostream>
#include <format>
#include <source_location>
#include <chrono>
#include <string_view>
#include <cstdlib>
#include <type_traits>

#include "volt/volt_config.hpp"

namespace volt::core {

    // Log type
    enum class LogType {
        Info,      // Pale green
        Warning,   // Yellow
        Error,     // Salmon
        Critical   // Bright red    
    };

    namespace detail {
        // Internal helper struct to capture location at call site
        template <typename... Args>
        struct LogFormat {
            std::format_string<Args...> fmt;
            std::source_location loc;

            template <typename T>
                requires std::convertible_to<T, std::format_string<Args...>>
            consteval LogFormat(const T& str, std::source_location loc = std::source_location::current())
                : fmt(str), loc(loc) {}
        };
    }

    class Logger {
        public:
            
            /**
             * @brief Log a message to the terminal with color and vargs.
             *
             * @param type - LogType enum to determine log behaviour
             * @param show_location - Toggle recording of call location in log
             * @param format - The log text, formatted as "Text is equal to {}" 
             * @param args - Vargs for insertion into the log content
             *
             */
            template <typename... Args>
            static void log(LogType type, bool show_location, detail::LogFormat<std::remove_cvref_t<Args>...> format, Args&&... args) {
                #if !defined(VOLT_LOG_ENABLE) || (VOLT_LOG_ENABLE <= 0)
                    return;
                #else
                    // get current timestamp [HH:MM:SS.mmm]
                    auto now = std::chrono::system_clock::now();
                    auto time_t_now = std::chrono::system_clock::to_time_t(now);
                    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        now.time_since_epoch()) % 1000;

                    std::tm tm_buf{};

                    #if defined(_WIN32)
                        localtime_s(&tm_buf, &time_t_now);
                    #else
                        localtime_r(&time_t_now, &tm_buf);
                    #endif

                    std::string timestamp = std::format("[{:02d}:{:02d}:{:02d}.{:03d}]",
                                                        tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec,
                                                        static_cast<int>(ms.count()));

                    // set level name and color code
                    std::string_view color;
                    std::string_view level_str;

                    switch (type) {
                        case LogType::Info:
                            color = "\033[38;2;152;251;152m"; // Pale Green (RGB 152, 251, 152)
                            level_str = "INFO";
                            break;
                        case LogType::Warning:
                            color = "\033[38;2;255;235;59m";  // Yellow (RGB 255, 235, 59)
                            level_str = "WARN";
                            break;
                        case LogType::Error:
                            color = "\033[38;2;250;128;114m"; // Salmon (RGB 250, 128, 114)
                            level_str = "ERROR";
                            break;
                        case LogType::Critical:
                            color = "\033[1;91m";             // bright red + bold
                            level_str = "CRITICAL";
                            break;
                    }

                    // format message safely with clean non-reference types
                    std::string msg = std::vformat(format.fmt.get(), std::make_format_args(args...));

                    // format location info
                    std::string loc_str;
                    if (show_location) {
                        std::string_view file_path = format.loc.file_name();
                        auto pos = file_path.find_last_of("/\\");
                        if (pos != std::string_view::npos) {
                            file_path = file_path.substr(pos + 1);
                        }
                        loc_str = std::format(" - {} line {}", file_path, format.loc.line());
                    }

                    // Print output w ANSI color reset
                    std::cout << color << timestamp << " " << level_str << ": " << msg << loc_str << "\033[0m\n";
                #endif
            }
        };

} // namespace volt::core
