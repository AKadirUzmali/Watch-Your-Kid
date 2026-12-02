// Abdulkadir U. - 2026/12/02
module;

// Include
#include <cstddef>
#include <format>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <mutex>
#include <string>
#include <string_view>

// Module
export module dev.logger.output.fileout;

// Import
import dev.logger.levels;
import dev.logger.output;

import core.crash;
import core.time;
import core.sys.hardware.os;

// Namespace
export namespace dev::logger::output::fileout
{
    // Using
    using core::sys::hardware::os::get_name_platform;
    using core::sys::hardware::os::get_name_os;
    using core::sys::hardware::os::get_name_arch;
    using core::time::get_timestamp;

    using dev::logger::levels::level_t;
    using dev::logger::levels::names;
    using core::crash::CrashHandler;
    using dev::logger::output::Output;

    // Limit
    constexpr std::uint16_t min_len_filepath = 3;
    constexpr std::uint16_t max_len_filepath = 1024;

    // Class
    class FileOut final : public virtual Output, protected virtual CrashHandler
    {
        private:
            std::mutex m_mtx {};
            std::ofstream m_file {};

        public:
            explicit FileOut(std::string_view arg_outname)
                : Output(arg_outname)
            {
                this->m_file.open(std::string(arg_outname.data()).substr(0, max_len_filepath - 4) + ".log", std::ios::out | std::ios::app);
            }

            ~FileOut() override = default;

            FileOut(const FileOut&) = delete;
            FileOut& operator=(const FileOut&) = delete;
            FileOut(FileOut&&) noexcept = default;
            FileOut& operator=(FileOut&&) noexcept = default;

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
     * Dosya çıktısı için verilen başlık ve mesajı birleştirip dosyaya iletir.
     * 
     * @param level_t Level 
     * @param string_view Message
     */
    void FileOut::write(level_t arg_lvl, std::string_view arg_msg)
    {
        if (!this->m_file.is_open())
            return;

        const std::string tmp_line = std::format("{} {}", Output::format_title(to_string(arg_lvl)), arg_msg);

        std::scoped_lock tmp_lock(this->m_mtx);
        this->m_file << tmp_line << '\n';
    }

    /**
     * @brief Write
     *
     * Dosya çıktısı için verilen başlık ve mesajı birleştirip dosyaya iletir.
     * 
     * @param string_view Title 
     * @param string_view Message
     */
    void FileOut::write(std::string_view arg_title, std::string_view arg_msg)
    {
        if (!this->m_file.is_open())
            return;

        const std::string tmp_line = std::format("{} {}", arg_title, arg_msg);

        std::scoped_lock tmp_lock(this->m_mtx);
        this->m_file << tmp_line << '\n';
    }

    /**
     * @brief Write
     *
     * Dosya çıktısı için verilen mesajı dosyaya iletir.
     * 
     * @param string_view Message
     */
    void FileOut::write(std::string_view arg_msg)
    {
        if (!this->m_file.is_open())
            return;

        std::scoped_lock tmp_lock(this->m_mtx);
        this->m_file << arg_msg << '\n';
    }

    /**
     * @brief Print
     *
     * Dosya çıktısı için tamponu temizler ve dosyaya yazdırır.
     */
    void FileOut::print()
    {
        if (!this->m_file.is_open())
            return;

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

        this->m_file << tmp_header;
        this->m_file.flush();
    }

    /**
     * @brief Crashed
     *
     * Dosya çıktısı için program çöktüğünde tamponu temizler ve dosyaya yazdırır.
     */
    void FileOut::crashed() noexcept
    {
        if (!this->m_file.is_open())
            return;

        std::scoped_lock tmp_lock(this->m_mtx);

        this->m_file.flush();
        this->m_file.close();
    }
}