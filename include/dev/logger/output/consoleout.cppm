// Abdulkadir U. - 2026/11/29
module;

// Include
#include <cstddef>
#include <format>
#include <iostream>
#include <mutex>
#include <string>
#include <string_view>

// Module
export module dev.logger.output.consoleout;

// Import
import dev.logger.levels;
import dev.logger.output;

import core.crash;
import core.time;
import core.sys.hardware.os;

export namespace dev::logger::output::consoleout
{
    using namespace dev::logger::levels;
    using core::crash::CrashHandler;
    using dev::logger::output::Output;

    class ConsoleOut final : public virtual Output, protected virtual CrashHandler
    {
    private:
        inline static std::mutex s_mtx{};

    public:
        explicit ConsoleOut(std::string_view arg_outname)
            : Output(arg_outname)
        {}

        ~ConsoleOut() override = default;

        ConsoleOut(const ConsoleOut&) = delete;
        ConsoleOut& operator=(const ConsoleOut&) = delete;
        ConsoleOut(ConsoleOut&&) noexcept = default;
        ConsoleOut& operator=(ConsoleOut&&) noexcept = default;

        void write(level_t arg_lvl, std::string_view arg_msg) override
        {
            const std::string tm_line = std::format("{} {}", Output::format_title(to_string(arg_lvl)), arg_msg);

            std::scoped_lock tm_lock(s_mtx);
            std::cout << tm_line << '\n';
        }

        void write(std::string_view arg_title, std::string_view arg_msg) override
        {
            const std::string tm_line = std::format("{} {}", Output::format_title(arg_title), arg_msg);

            std::scoped_lock tm_lock(s_mtx);
            std::cout << tm_line << '\n';
        }

        void write(std::string_view arg_msg) override
        {
            std::scoped_lock tm_lock(s_mtx);
            std::cout << arg_msg << '\n';
        }

        void print() override
        {
            constexpr std::size_t tm_label_width = 20;
            const std::string tm_sep(112, '=');

            const std::string tm_header = std::format(
                "{}\n"
                "{:<{}}: {}\n"
                "{:<{}}: {}\n"
                "{:<{}}: {}\n"
                "{:<{}}: {}\n"
                "{}\n",
                tm_sep,
                "Name", tm_label_width, this->get_name(),
                "Platform", tm_label_width, core::sys::hardware::os::get_name_platform(),
                "Operating System", tm_label_width, core::sys::hardware::os::get_name_os(),
                "Timestamp", tm_label_width, core::time::get_timestamp(),
                tm_sep
            );

            std::scoped_lock tm_lock(s_mtx);
            std::cout << tm_header;
        }

    protected:
        void crashed() noexcept override
        {
            const std::string tm_crash_msg = std::format("Crash Code: {}", CrashHandler::get_signal());
            this->write(level_t::Err, tm_crash_msg);
        }
    };
}