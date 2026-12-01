// Abdulkadir U. - 2026/11/29
module;

// Include
#include <format>
#include <string>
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
}