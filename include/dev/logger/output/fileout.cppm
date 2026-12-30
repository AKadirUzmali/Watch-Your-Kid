// Abdulkadir U. - 2026/12/02
module;

// Include
#include <cstddef>
#include <cstdint>
#include <format>
#include <fstream>
#include <filesystem>
#include <ios>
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

    namespace fmodes
    {
        // Enum
        enum class OpenMode : std::uint8_t
        {
            Over,       // Üstüne ekleyerek devam (varsayılan)
            New,        // Sıfırla ve baştan yaz
            Read,       // Yalnızca okuma
            BinOver,    // İkili - üstüne ekleyerek devam
            BinNew,     // İkili - sıfırla ve baştan yaz
            BinRead     // İkili - yalnızca okuma
        };

        // Metin (text) açılış modları
        inline constexpr std::ios::openmode open_over = std::ios::out | std::ios::app;
        inline constexpr std::ios::openmode open_new  = std::ios::out | std::ios::trunc;
        inline constexpr std::ios::openmode open_read = std::ios::in;

        // İkili (binary) açılış modları
        inline constexpr std::ios::openmode open_bin_over = std::ios::binary | std::ios::out | std::ios::app;
        inline constexpr std::ios::openmode open_bin_new  = std::ios::binary | std::ios::out | std::ios::trunc;
        inline constexpr std::ios::openmode open_bin_read = std::ios::binary | std::ios::in;

        // Varsayılan modlar
        inline constexpr std::ios::openmode default_open_mode = open_over;
        inline constexpr OpenMode default_open_enum = OpenMode::Over;

        /**
         * @brief To Open Mode
         *
         * Belirtilen dosya açma türünü ayarlanan dosya açma türüne çevirerek
         * okunması ve yazılması daha kolay bir dosya açma yöntemi sağlar.
         *
         * @param OpenMode Mode
         * @return ios::openmode
         */
        [[nodiscard]] constexpr std::ios::openmode to_openmode(OpenMode arg_mode) noexcept
        {
            switch (arg_mode)
            {
                case OpenMode::Over:    return open_over;
                case OpenMode::New:     return open_new;
                case OpenMode::Read:    return open_read;
                case OpenMode::BinOver: return open_bin_over;
                case OpenMode::BinNew:  return open_bin_new;
                case OpenMode::BinRead: return open_bin_read;
            }
            return default_open_mode;
        }

        /**
         * @brief To Open Mode Enum
         *
         * Standart `std::ios::openmode` değerini en yakın `OpenMode` sabitine çevirir.
         *
         * @param ios::openmode Mode
         * @return OpenMode
         */
        [[nodiscard]] constexpr OpenMode to_open_mode_enum(std::ios::openmode arg_mode) noexcept
        {
            if (arg_mode == open_new)     return OpenMode::New;
            if (arg_mode == open_read)    return OpenMode::Read;
            if (arg_mode == open_bin_over) return OpenMode::BinOver;
            if (arg_mode == open_bin_new)  return OpenMode::BinNew;
            if (arg_mode == open_bin_read) return OpenMode::BinRead;
            return default_open_enum;
        }
    }

    // Class
    template <fmodes::OpenMode FMode = fmodes::default_open_enum>
    class FileOut final : public virtual Output, protected virtual CrashHandler
    {
        public:
            static constexpr fmodes::OpenMode open_mode_enum = FMode;
            static constexpr std::ios::openmode open_mode_flags = fmodes::to_openmode(FMode);

        private:
            std::mutex m_mtx {};
            std::filesystem::path m_path {};
            bool m_first_open { true };
            std::ofstream m_file {};

        private:
            [[nodiscard]] std::filesystem::path build_filepath(std::string_view arg_outname) const;
            [[nodiscard]] bool ensure_open_locked();

        public:
            explicit FileOut(std::string_view arg_outname);

            ~FileOut() override;

            FileOut(const FileOut&) = delete;
            FileOut& operator=(const FileOut&) = delete;
            FileOut(FileOut&&) noexcept = delete;
            FileOut& operator=(FileOut&&) noexcept = delete;

            [[nodiscard]] constexpr fmodes::OpenMode get_open_mode() const noexcept { return open_mode_enum; }
            [[nodiscard]] constexpr std::ios::openmode get_open_flags() const noexcept { return open_mode_flags; }

            bool resume() override;

            void write(level_t arg_lvl, std::string_view arg_msg) override;
            void write(std::string_view arg_title, std::string_view arg_msg) override;
            void write(std::string_view arg_msg) override;

            void print() override;

        protected:
            void crashed() noexcept override;
    };

    /**
     * @brief File Out
     *
     * Belirtilen isimle ve şablon parametresindeki dosya açma türü ile dosya
     * kayıt yapısını oluşturur.
     *
     * @param string_view Outname
     */
    template <fmodes::OpenMode FMode>
    FileOut<FMode>::FileOut(std::string_view arg_outname)
        : Output(arg_outname)
        , m_path(build_filepath(arg_outname))
    {}

    /**
     * @brief ~File Out
     *
     * Dosya çıktısı nesnesi yok edilirken mutex koruması altında açık dosya
     * akışının tamponunu boşaltır (flush) ve dosyayı güvenli şekilde kapatır.
     */
    template <fmodes::OpenMode FMode>
    FileOut<FMode>::~FileOut()
    {
        std::scoped_lock tmp_lock(this->m_mtx);
        if (this->m_file.is_open())
        {
            this->m_file.flush();
            this->m_file.close();
        }
    }

    /**
     * @brief Build Filepath
     *
     * Verilen çıktı ismine göre geçerli bir dosya yolu oluşturur.
     * Dosya yolu, geçerli bir dosya adı ve uzantısı ile sınırlıdır.
     * Eğer verilen isim çok uzunsa, kesilir ve ".log" uzantısı eklenir.
     *
     * @param string_view Outname
     * @return std::filesystem::path
     */
    template <fmodes::OpenMode FMode>
    std::filesystem::path FileOut<FMode>::build_filepath(std::string_view arg_outname) const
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
    template <fmodes::OpenMode FMode>
    bool FileOut<FMode>::ensure_open_locked()
    {
        if (this->m_file.is_open())
            return true;
        else if (this->m_path.empty())
            return false;

        if constexpr ((open_mode_flags & std::ios::out) == 0)
            return false;

        std::error_code tmp_errc;
        const auto tmp_parent = this->m_path.parent_path();
        if (!tmp_parent.empty() && !std::filesystem::exists(tmp_parent, tmp_errc))
        {
            if (!std::filesystem::create_directories(tmp_parent, tmp_errc))
                return false;
        }

        std::ios::openmode tmp_mode = open_mode_flags;
        if (!this->m_first_open && (tmp_mode & std::ios::trunc) != 0)
        {
            tmp_mode = (tmp_mode & ~std::ios::trunc) | std::ios::app;
        }

        this->m_file.open(this->m_path, tmp_mode);
        if (this->m_file.is_open())
            this->m_first_open = false;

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
    template <fmodes::OpenMode FMode>
    bool FileOut<FMode>::resume()
    {
        if (!Output::resume())
            return false;

        std::scoped_lock tmp_lock(this->m_mtx);
        return this->ensure_open_locked();
    }

    /**
     * @brief Write
     *
     * Dosya çıktısı için verilen seviye ve mesajı birleştirip dosyaya iletir.
     *
     * @param level_t Level
     * @param string_view Message
     */
    template <fmodes::OpenMode FMode>
    void FileOut<FMode>::write(level_t arg_lvl, std::string_view arg_msg)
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
    template <fmodes::OpenMode FMode>
    void FileOut<FMode>::write(std::string_view arg_title, std::string_view arg_msg)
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
    template <fmodes::OpenMode FMode>
    void FileOut<FMode>::write(std::string_view arg_msg)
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
    template <fmodes::OpenMode FMode>
    void FileOut<FMode>::print()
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
    template <fmodes::OpenMode FMode>
    void FileOut<FMode>::crashed() noexcept
    {
        std::scoped_lock tmp_lock(this->m_mtx);
        if (this->is_stopped() || !this->ensure_open_locked())
            return;

        this->m_file.flush();
        this->m_file.close();
    }
}