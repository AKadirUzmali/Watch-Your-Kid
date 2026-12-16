// Abdulkadir U. - 2026/11/29
module;

// Include
#include <cstddef>
#include <clocale>
#include <atomic>
#include <format>
#include <iostream>
#include <mutex>
#include <string>
#include <string_view>

#include <core/system/hardware/os/macros.hpp>

// Import
import dev.logger.levels;
import dev.logger.output;
import dev.logger.color;

import core.crash;
import core.time;
import core.sys.hardware.os;

// Module
export module dev.logger.output.consoleout;

// Namespace
export namespace dev::logger::output::consoleout
{
    // Using
    using core::sys::hardware::os::get_name_platform;
    using core::sys::hardware::os::get_name_os;
    using core::sys::hardware::os::get_name_arch;
    using core::time::get_timestamp;
    using core::crash::CrashHandler;
    
    using dev::logger::levels::level_t;
    using dev::logger::levels::names;
    using dev::logger::output::Output;
    using dev::logger::color::Color;
    using dev::logger::color::set_color;
    using dev::logger::color::reset_color;

    /**
     * @brief Enable Utf8 Console
     *
     * Windows ortamlarında konsol çıktı ve giriş kod sayfasını (`CP_UTF8`)
     * UTF-8 olarak ayarlar. İşlem `std::atomic` ile korunduğu için yalnızca
     * ilk başarılı çağrıda uygulanır ve sonraki çağrılarda doğrudan geri döner.
     * Windows dışındaki sistemlerde herhangi bir işlem yapmaz.
     */
    void enable_utf8_console() noexcept
    {
        static std::atomic<bool> tmp_is_console_utf8 { false };

        if (tmp_is_console_utf8.load(std::memory_order_acquire))
            return;

        #if defined(_WIN32) || defined(_WIN64) || defined(__OS_WINDOWS__)
            const BOOL tmp_out_ok = ::SetConsoleOutputCP(CP_UTF8);
            const BOOL tmp_in_ok  = ::SetConsoleCP(CP_UTF8);

            if (tmp_out_ok != 0 && tmp_in_ok != 0)
                tmp_is_console_utf8.store(true, std::memory_order_release);
        #else
            if (std::setlocale(LC_ALL, "") != nullptr)
                tmp_is_console_utf8.store(true, std::memory_order_release);
        #endif
    }

    // Class
    class ConsoleOut final : public virtual Output, protected virtual CrashHandler
    {
        private:
            std::mutex m_mtx {};

        public:
            explicit ConsoleOut(std::string_view arg_outname)
                : Output(arg_outname)
            { enable_utf8_console(); }

            ~ConsoleOut() override = default;

            ConsoleOut(const ConsoleOut&) = delete;
            ConsoleOut& operator=(const ConsoleOut&) = delete;
            ConsoleOut(ConsoleOut&&) noexcept = default;
            ConsoleOut& operator=(ConsoleOut&&) noexcept = default;

            void write(level_t arg_lvl, std::string_view arg_msg) override;
            void write(std::string_view arg_title, std::string_view arg_msg) override;
            void write(std::string_view arg_msg) override;

            void print() override;

        protected:
            void crashed() noexcept override;
    };

    /**
     * @brief Write
     * 
     * Konsol çıktısı için verilen log seviyesine göre başlık ve mesajı birleştirip standart çıktıya iletir.
     *
     * @param level_t Level
     * @param string_view Message
     */
    void ConsoleOut::write(level_t arg_lvl, std::string_view arg_msg)
    {
        const std::string tmp_line = std::format("{} {}", Output::format_title(to_string(arg_lvl)), arg_msg);

        std::scoped_lock tmp_lock(this->m_mtx);
        set_color(arg_lvl);

        std::cout << tmp_line << '\n';
        reset_color();
    }

    /**
     * @brief Write
     *
     * Konsol çıktısı için verilen başlık ve mesajı birleştirip standart çıktıya iletir.
     * 
     * @param string_view Title 
     * @param string_view Message
     */
    void ConsoleOut::write(std::string_view arg_title, std::string_view arg_msg)
    {
        const std::string tmp_line = std::format("{} {}", arg_title, arg_msg);

        std::scoped_lock tmp_lock(this->m_mtx);
        set_color(level_t::Text);

        std::cout << tmp_line << '\n';
        reset_color();
    }

    /**
     * @brief Write
     * 
     * Konsol çıktısı için verilen mesajı standart çıktıya iletir.
     *
     * @param string_view Message
     */
    void ConsoleOut::write(std::string_view arg_msg)
    {
        std::scoped_lock tmp_lock(this->m_mtx);
        set_color(level_t::Text);

        std::cout << arg_msg << '\n';
        reset_color();
    }

    /**
     * @brief Print
     * 
     * Konsol çıktısı için bilgileri birleştirip standart çıktıya iletir.
     */
    void ConsoleOut::print()
    {
        constexpr std::size_t tmp_label_width = 20;
        const std::string tmp_sep(112, '=');

        const std::string tmp_header = std::format(
            "{}\n"
            "{:<{}}: {}\n"
            "{:<{}}: {}\n"
            "{:<{}}: {}\n"
            "{:<{}}: {}\n"
            "{:<{}}: {}\n"
            "{}\n",
            tmp_sep,
            "Name", tmp_label_width, this->get_name(),
            "Architecture", tmp_label_width, get_name_arch(),
            "Platform", tmp_label_width, get_name_platform(),
            "Operating System", tmp_label_width, get_name_os(),
            "Timestamp", tmp_label_width, get_timestamp(),
            tmp_sep
        );

        std::scoped_lock tmp_lock(this->m_mtx);
        reset_color();

        std::cout << tmp_header;
    }

    /**
     * @brief Crashed
     * 
     * CrashHandler sınıfından devralınan `crashed` işlevi, bir çökme durumunda çağrılır ve çökme kodunu standart çıktıya iletir.
     */
    void ConsoleOut::crashed() noexcept
    {
        const std::string tmp_crash_msg = std::format("Crash Code: {}", CrashHandler::get_signal());
        this->write(level_t::Err, tmp_crash_msg);
    }
}