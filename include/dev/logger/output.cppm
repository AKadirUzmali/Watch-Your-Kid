// Abdulkadir U. - 2026/11/29
module;

// Include
#include <format>
#include <string>
#include <atomic>
#include <string_view>

// Module
export module dev.logger.output;

// Import
import dev.logger.levels;

// Namespace
export namespace dev::logger::output
{
    // Using
    using dev::logger::levels::level_t;

    // Class
    class Output
    {
        private:
            std::string m_name;
            std::atomic<bool> m_stopped {false};

        public:
            [[nodiscard]] static std::string format_title(std::string_view arg_title);

        public:
            explicit Output(std::string_view arg_name)
                : m_name(arg_name)
                {}

            virtual ~Output() = default;

            Output(const Output&) = delete;
            Output& operator=(const Output&) = delete;

            Output(Output&&) noexcept = default;
            Output& operator=(Output&&) noexcept = default;

            virtual bool stop();
            virtual bool resume();
            virtual bool is_stopped() const;

            virtual void write(level_t arg_level, std::string_view arg_msg) = 0;
            virtual void write(std::string_view arg_title, std::string_view arg_msg) = 0;
            virtual void write(std::string_view arg_msg) = 0;

            virtual void print() = 0;

            [[nodiscard]] std::string_view get_name() const noexcept;
    };

    /**
     * @brief Format Title
     * 
     * Verilen başlığı formatlayarak köşeli parantez içine alır ve döndürür.
     * Bu işlev, log çıktılarında başlıkların daha belirgin ve okunabilir olmasını sağlar.
     *
     * @param string_view Title
     * @return string
     */
    [[nodiscard]] inline std::string Output::format_title(std::string_view arg_title)
    {
        return std::format("[{}]", arg_title);
    }

    /**
     * @brief Get Name
     *
     * Çıktı yapısına verilen özel isimi döndürür
     *
     * @return string_view 
     */
    [[nodiscard]] std::string_view Output::get_name() const noexcept
    {
        return this->m_name;
    }

    /**
     * @brief Stop
     * 
     * Çıktı yapısını durdurur ve log mesajlarını iletmeyi durdurur.
     * Bu işlev, log çıktılarının geçici olarak devre dışı bırakılmasını sağlar.
     *
     * @return bool 
     */
    bool Output::stop()
    {
        this->m_stopped.store(true, std::memory_order_relaxed);
        return true;
    }

    /**
     * @brief Resume
     * 
     * Çıktı yapısını yeniden başlatır ve log mesajlarını iletmeye devam eder.
     * Bu işlev, log çıktılarının yeniden etkinleştirilmesini sağlar.
     *
     * @return bool 
     */
    bool Output::resume()
    {
        this->m_stopped.store(false, std::memory_order_relaxed);
        return true;
    }

    /**
     * @brief Is Stopped
     * 
     * Çıktı yapısının durdurulup durdurulmadığını kontrol eder.
     * Bu işlev, log çıktılarının geçici olarak devre dışı bırakılıp bırakılmadığını belirlemek için kullanılır.
     *
     * @return bool
     */
    bool Output::is_stopped() const
    {
        return this->m_stopped.load(std::memory_order_relaxed);
    }
}