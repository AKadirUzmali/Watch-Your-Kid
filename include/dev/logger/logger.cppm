// Abdulkadir U. - 2026/12/03
module;

// Include
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <format>
#include <mutex>
#include <optional>
#include <source_location>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

// Module
export module dev.logger;

// Import
import dev.logger.levels;
import dev.logger.output;

import core.time;

// Namespace
export namespace dev::logger
{
    // Using
    using dev::logger::levels::level_t;
    using dev::logger::levels::to_index;
    using dev::logger::levels::to_string;
    using dev::logger::levels::get_valid_index;
    using dev::logger::levels::size_tests;
    using dev::logger::output::Output;
    using core::time::get_timestamp;

    // Class
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    class Logger final
    {
        private:
            std::tuple<std::optional<OutputC>...> m_outputs {};
            std::array<std::atomic<std::size_t>, size_tests> m_tests {};

            mutable std::mutex m_mtx {};

            template <std::size_t N, std::size_t... Is>
            void init_outputs(
                std::index_sequence<Is...>,
                const std::array<std::string_view, N>& arg_names
            );

            [[nodiscard]] static std::string build_message(
                std::string_view arg_title,
                std::string_view arg_msg,
                const std::source_location* arg_loc
            );

            void emit(
                level_t arg_lvl,
                std::string_view arg_formatted,
                bool arg_count_level
            );

        public:
            template <typename... NameT> requires (sizeof...(NameT) >= 0)
            explicit Logger(std::string_view arg_firstname, NameT&&... arg_rest);

            Logger(const Logger&) = delete;
            Logger& operator=(const Logger&) = delete;

            Logger(Logger&&) noexcept = delete;
            Logger& operator=(Logger&&) noexcept = delete;

            template <class OutputT>
            bool stop();

            template <class OutputT>
            bool resume();

            template <class OutputT>
            [[nodiscard]] bool is_stopped() const;

            [[nodiscard]] std::size_t get_count(level_t arg_lvl) const;

            void write(level_t arg_lvl, std::string_view arg_msg, const std::source_location& arg_loc = std::source_location::current());
            void write(level_t arg_lvl, std::string_view arg_title, std::string_view arg_msg, const std::source_location& arg_loc = std::source_location::current());
            void write(std::string_view arg_title, std::string_view arg_msg);
            void write(std::string_view arg_msg);

            void print();
    };

    /**
     * @brief Init Outputs
     *
     * `m_outputs` içindeki her `std::optional<OutputC>` elemanını, taşınamayan (`std::mutex` içeren)
     * tiplerde bile move/copy kurucusu gerektirmeden doğrudan yerinde (`emplace`) başlatır.
     *
     * @param std::index_sequence<Is...> Indices
     * @param std::array<std::string_view, N> Names
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    template <std::size_t N, std::size_t... Is>
    void Logger<OutputC...>::init_outputs
    (
        std::index_sequence<Is...>,
        const std::array<std::string_view, N>& arg_names
    )
    {
        const auto tmp_name_for = [&arg_names](std::size_t tmp_idx) constexpr -> std::string_view {
            return (tmp_idx < arg_names.size()) ? arg_names[tmp_idx] : arg_names.back();
        };

        (std::get<Is>(this->m_outputs).emplace(tmp_name_for(Is)), ...);
    }

    /**
     * @brief Logger
     *
     * Verilen çıktı tipleri (`OutputC...`) ve isimler ile `Logger` nesnesini başlatır.
     *
     * @param string_view FirstName
     * @param NameT... RestNames
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    template <typename... NameT> requires (sizeof...(NameT) >= 0)
    Logger<OutputC...>::Logger
    (
        std::string_view arg_firstname,
        NameT&&... arg_rest
    )
    {
        const std::array<std::string_view, 1 + sizeof...(NameT)> tmp_names{
            arg_firstname,
            std::forward<NameT>(arg_rest)...
        };

        this->init_outputs(std::index_sequence_for<OutputC...>{}, tmp_names);
    }

    /**
     * @brief Build Message
     *
     * Başlık, zaman damgası, kaynak konum ve mesajı birleştirerek formatlı satır üretir.
     * Kaynak konum isteğe bağlıdır ve sağlanmazsa yalnızca başlık ve zaman damgası kullanılır.
     *
     * @param string_view Title
     * @param string_view Message
     * @param source_location* Location
     * @return string
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    [[nodiscard]] std::string Logger<OutputC...>::build_message
    (
        std::string_view arg_title,
        std::string_view arg_msg,
        const std::source_location* arg_loc
    )
    {
        const auto tmp_ts = core::time::get_timestamp();
        const bool tmp_has_title = !arg_title.empty();

        std::string tmp_out;
        tmp_out.reserve(64 + arg_title.size() + arg_msg.size());

        auto tmp_it = std::back_inserter(tmp_out);
        tmp_it = std::format_to(tmp_it, "[");

        if (tmp_has_title)
        {
            tmp_it = std::format_to(tmp_it, "{}|", arg_title);
        }

        tmp_it = std::format_to(tmp_it, "{}", tmp_ts);

        if (arg_loc != nullptr)
        {
            const char* tmp_raw_path = arg_loc->file_name();
            if (tmp_raw_path != nullptr)
            {
                const std::string_view tmp_path(tmp_raw_path);
                const std::size_t tmp_pos = tmp_path.find_last_of("/\\");
                const std::string_view tmp_file = (tmp_pos == std::string_view::npos)
                    ? tmp_path
                    : tmp_path.substr(tmp_pos + 1);

                tmp_it = std::format_to(tmp_it, "|{}:{}", tmp_file, arg_loc->line());
            }
        }

        std::format_to(tmp_it, "] {}", arg_msg);
        return tmp_out;
    }

    /**
     * @brief Emit
     *
     * Biçimlendirilmiş mesajı durdurulmamış tüm çıkışlara iletir ve istenirse seviye sayacını artırır.
     * Bu işlev, `m_outputs` içindeki her `std::optional<OutputC>` elemanını kontrol eder ve
     * durdurulmamış olanlara mesajı iletir. Ayrıca, `arg_count_level` bayrağı true ise, ilgili seviye sayacını atomik olarak artırır.
     *
     * @param level_t Level
     * @param string_view FormattedMessage
     * @param bool CountLevel
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::emit
    (
        level_t arg_lvl,
        std::string_view arg_formatted,
        bool arg_count_level
    )
    {
        std::scoped_lock tmp_lock(this->m_mtx);

        std::apply([&](auto&... tmp_out) {
            (([&] {
                if (tmp_out.has_value() && !tmp_out->is_stopped())
                    tmp_out->write(arg_lvl, arg_formatted);
            }()), ...);
        }, this->m_outputs);

        if (arg_count_level)
        {
            const std::size_t tmp_idx = get_valid_index(to_index(arg_lvl));
            this->m_tests[tmp_idx].fetch_add(1, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Stop
     *
     * Tüm çıkışları durdurur.
     *
     * @return bool
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    template <class OutputT>
    bool Logger<OutputC...>::stop()
    {
        std::scoped_lock tmp_lock(this->m_mtx);
        bool tmp_result = false;

        std::apply([&](auto&... tmp_out) {
            (([&] {
                using OptT = std::decay_t<decltype(tmp_out)>;
                if constexpr (std::is_same_v<OptT, std::optional<OutputT>>)
                {
                    if (tmp_out.has_value() && tmp_out->stop() )
                        tmp_result = true;
                }
            }()), ...);
        }, this->m_outputs);

        return tmp_result;
    }

    /**
     * @brief Resume
     *
     * Tüm çıkışları yeniden başlatır ve dosyaları açar.
     * Eğer çıkışlar zaten açıksa true döndürür.
     *
     * @return bool
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    template <class OutputT>
    bool Logger<OutputC...>::resume()
    {
        std::scoped_lock tmp_lock(this->m_mtx);
        bool tmp_result = false;

        std::apply([&](auto&... tmp_out) {
            (([&] {
                using OptT = std::decay_t<decltype(tmp_out)>;
                if constexpr (std::is_same_v<OptT, std::optional<OutputT>>)
                {
                    if (tmp_out.has_value() && tmp_out->resume() )
                        tmp_result = true;
                }
            }()), ...);
        }, this->m_outputs);

        return tmp_result;
    }

    /** @brief Is Stopped
    *
    * İlgili çıkışın durdurulup durdurulmadığını kontrol eder.
    *
    * @return bool
    */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    template <class OutputT>
    [[nodiscard]] bool Logger<OutputC...>::is_stopped() const
    {
        std::scoped_lock tmp_lock(this->m_mtx);
        bool tmp_stopped = false;
        bool tmp_found = false;

        std::apply([&](const auto&... tmp_out) {
            (([&] {
                using OptT = std::decay_t<decltype(tmp_out)>;
                if constexpr (std::is_same_v<OptT, std::optional<OutputT>>)
                {
                    if (tmp_out.has_value())
                    {
                        tmp_found = true;
                        tmp_stopped = tmp_out->is_stopped();
                    }
                }
            }()), ...);
        }, this->m_outputs);

        return tmp_found && tmp_stopped;
    }

    /**
     * @brief Get Count
     *
     * İlgili seviye sayacını döndürür.
     * 
     * @param level_t Level
     * @return std::size_t
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    [[nodiscard]] std::size_t Logger<OutputC...>::get_count(level_t arg_lvl) const
    {
        const std::size_t tmp_idx = get_valid_index(to_index(arg_lvl));
        return this->m_tests[tmp_idx].load(std::memory_order_relaxed);
    }

    /**
     * @brief Write
     *
     * Başlık, zaman damgası, kaynak konum ve mesajı birleştirerek formatlı satır üretir ve durdurulmamış tüm çıkışlara iletir.
     * Ayrıca, `arg_count_level` bayrağı true ise, ilgili seviye sayacını atomik olarak artırır.
     *
     * @param level_t Level
     * @param string_view Message
     * @param source_location& Location
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::write
    (
        level_t arg_lvl,
        std::string_view arg_msg,
        const std::source_location& arg_loc
    )
    {
        const std::string tmp_line = build_message({}, arg_msg, &arg_loc);
        this->emit(arg_lvl, tmp_line, true);
    }

    /**
     * @brief Write
     *
     * Başlık, zaman damgası, kaynak konum ve mesajı birleştirerek formatlı satır üretir ve durdurulmamış tüm çıkışlara iletir.
     * Ayrıca, `arg_count_level` bayrağı true ise, ilgili seviye sayacını atomik olarak artırır.
     *
     * @param level_t Level
     * @param string_view Title
     * @param string_view Message
     * @param source_location& Location
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::write
    (
        level_t arg_lvl,
        std::string_view arg_title,
        std::string_view arg_msg,
        const std::source_location& arg_loc
    )
    {
        const std::string tmp_line = build_message(arg_title, arg_msg, &arg_loc);
        this->emit(arg_lvl, tmp_line, true);
    }

    /**
     * @brief Write
     *
     * Başlık ve mesajı birleştirerek formatlı satır üretir ve durdurulmamış tüm çıkışlara iletir.
     * Bu işlev, kaynak konum bilgisi sağlamaz ve seviye sayacını artırmaz.
     *
     * @param string_view Title
     * @param string_view Message
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::write
    (
        std::string_view arg_title,
        std::string_view arg_msg
    )
    {
        const std::string tmp_line = build_message(arg_title, arg_msg, nullptr);
        this->emit(level_t::Text, tmp_line, true);
    }

    /**
     * @brief Write
     *
     * Mesajı formatlı satır üretir ve durdurulmamış tüm çıkışlara iletir.
     * Bu işlev, başlık ve kaynak konum bilgisi sağlamaz ve seviye sayacını artırmaz.
     *
     * @param string_view Message
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::write
    (
        std::string_view arg_msg
    )
    {
        const std::string tmp_line = build_message({}, arg_msg, nullptr);
        this->emit(level_t::Text, tmp_line, true);
    }

    /**
     * @brief Print
     *
     * Durdurulmamış çıktılara özet başlıkları ve seviye istatistiklerini yazar.
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::print()
    {
        std::scoped_lock tmp_lock(this->m_mtx);

        std::apply([&](auto&... tmp_out) {
            (([&] {
                if (tmp_out.has_value() && !tmp_out->is_stopped())
                    tmp_out->print();
            }()), ...);
        }, this->m_outputs);

        const std::string tmp_title = Output::format_title("Logger");
        std::string tmp_sum;
        tmp_sum.reserve(64 + (size_tests * 16));

        for (std::size_t tmp_count = 0; tmp_count < size_tests; ++tmp_count)
        {
            const std::size_t tmp_idx = get_valid_index(tmp_count);
            if (tmp_idx >= this->m_tests.size())
            {
                continue;
            }

            const std::size_t tmp_val = get_count(static_cast<level_t>(tmp_idx));

            tmp_sum.clear();
            std::format_to(std::back_inserter(tmp_sum), "{}: {}", to_string(tmp_count), tmp_val);

            std::apply([&](auto&... tmp_out) {
                (([&] {
                    if (tmp_out.has_value() && !tmp_out->is_stopped())
                    {
                        tmp_out->write(tmp_title, tmp_sum);
                    }
                }()), ...);
            }, this->m_outputs);
        }
    }
}