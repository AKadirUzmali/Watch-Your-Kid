// Abdulkadir U. - 2026/12/02
module;

// Include
#include <cstddef>
#include <format>
#include <fstream>
#include <filesystem>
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

    // Namespace
    namespace limits
    {
        inline constexpr std::size_t min_len_filepath = 5;
        inline constexpr std::size_t max_len_filepath = 1024 - min_len_filepath; // .log
    }

    // Class
    class FileOut final : public virtual Output, protected virtual CrashHandler
    {
        private:
            std::mutex m_mtx {};
            std::filesystem::path m_path {};
            std::ofstream m_file {};

        private:
            [[nodiscard]] std::filesystem::path build_filepath(std::string_view arg_outname) const;
            [[nodiscard]] bool ensure_open_locked();

        public:
            explicit FileOut(std::string_view arg_outname)
                : Output(arg_outname)
                , m_path(build_filepath(arg_outname))
            {}

            ~FileOut() override = default;

            FileOut(const FileOut&) = delete;
            FileOut& operator=(const FileOut&) = delete;
            FileOut(FileOut&&) noexcept = default;
            FileOut& operator=(FileOut&&) noexcept = default;

            bool resume() override;

            void write(level_t arg_lvl, std::string_view arg_msg) override;
            void write(std::string_view arg_title, std::string_view arg_msg) override;
            void write(std::string_view arg_msg) override;

            void print() override;

        protected:
            void crashed() noexcept override;
    };

    /**
     * @brief Build Filepath
     * 
     * Verilen çıktı ismine göre geçerli bir dosya yolu oluşturur.
     * Dosya yolu, geçerli bir dosya adı ve uzantısı ile sınırlıdır.
     * Eğer verilen isim çok uzunsa, kesilir ve ".log" uzantısı eklenir.
     *
     * @param string_view Outname
     *
     * @return std::filesystem::path 
     */
    std::filesystem::path FileOut::build_filepath(std::string_view arg_outname) const
    {
        std::string_view tmp_view = arg_outname;
        if (tmp_view.size() > limits::max_len_filepath)
            tmp_view = tmp_view.substr(0, limits::max_len_filepath);

        std::string tmp_name(tmp_view);
        if (tmp_name.size() < limits::min_len_filepath)
            tmp_name += "default";

        tmp_name += ".log";
        return std::filesystem::path(tmp_name);
    }

    /**
     * @brief Ensure Open
     *
     * Dosyayı açılmış durumda olduğundan emin olur.
     * Eğer dosya zaten açıksa true döndürür.
     *
     * @return bool
     */
    bool FileOut::ensure_open_locked()
    {
        if (this->m_file.is_open())
            return true;
        else if (this->m_path.empty())
            return false;

        std::error_code tmp_errc;
        const auto tmp_parent = this->m_path.parent_path();
        if (!tmp_parent.empty() && !std::filesystem::exists(tmp_parent, tmp_errc ))
        {
            if (!std::filesystem::create_directories(tmp_parent, tmp_errc))
                return false;
        }

        this->m_file.open(this->m_path, std::ios::out | std::ios::app);
        return this->m_file.is_open();
    }

    /**
     * @brief Resume
     * 
     * Dosya çıktısını yeniden başlatır ve dosyayı açar.
     * Eğer dosya zaten açıksa true döndürür.
     *
     * @return bool 
     */
    bool FileOut::resume()
    {
        if (!Output::resume())
            return false;

        std::scoped_lock tmp_lock(this->m_mtx);
        return this->ensure_open_locked();
    }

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
        if (this->is_stopped())
            return;

        const std::string tmp_line = std::format("{} {}", Output::format_title(to_string(arg_lvl)), arg_msg);

        std::scoped_lock tmp_lock(this->m_mtx);
        if (this->is_stopped() || !this->ensure_open_locked())
            return;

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
        if (this->is_stopped())
            return;

        const std::string tmp_line = std::format("{} {}", arg_title, arg_msg);

        std::scoped_lock tmp_lock(this->m_mtx);
        if (this->is_stopped() || !this->ensure_open_locked())
            return;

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
        if (this->is_stopped())
            return;

        std::scoped_lock tmp_lock(this->m_mtx);
        if (this->is_stopped() || !this->ensure_open_locked())
            return;

        this->m_file << arg_msg << '\n';
    }

    /**
     * @brief Print
     *
     * Dosya çıktısı için tamponu temizler ve dosyaya yazdırır.
     */
    void FileOut::print()
    {
        if (this->is_stopped())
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
        if (this->is_stopped() || !this->ensure_open_locked())
            return;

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
        std::scoped_lock tmp_lock(this->m_mtx);
        if (this->is_stopped() || !this->ensure_open_locked())
            return;

        this->m_file.flush();
        this->m_file.close();
    }
}