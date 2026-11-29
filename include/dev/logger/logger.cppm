// Abdulkadir U. - 2026/11/29
module;

// Include
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <filesystem>
#include <format>
#include <memory>
#include <mutex>
#include <source_location>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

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
    using namespace dev::logger::levels;
    using dev::logger::output::Output;
    using core::time::get_timestamp;

    // Class
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    class Logger final
    {
        private:
            std::vector<std::unique_ptr<Output>> m_outputs;
            std::array<std::atomic<std::size_t>, size_tests> m_tests {};

            mutable std::mutex m_mtx;

            template <std::size_t Idx, std::size_t N>
            void create_outputs(const std::array<std::string_view, N>& arg_names);

            [[nodiscard]] static std::string build_message(std::string_view arg_msg, const std::source_location* arg_loc);

            void emit(level_t arg_level, std::string_view arg_formatted, bool arg_count_level);

        public:
            template <typename... NameT> requires (sizeof...(NameT) >= 0)
            explicit Logger(std::string_view arg_firstname, NameT&&... arg_rest);

            Logger(const Logger&) = delete;
            Logger& operator=(const Logger&) = delete;

            Logger(Logger&&) noexcept = default;
            Logger& operator=(Logger&&) noexcept = default;

            void write(level_t arg_level, std::string_view arg_msg, const std::source_location& arg_loc = std::source_location::current());
            void write(level_t arg_level, std::string_view arg_title, std::string_view arg_msg, const std::source_location& arg_loc = std::source_location::current());
            void write(std::string_view arg_title, std::string_view arg_msg);
            void write(std::string_view arg_msg);

            void print();
    };

    /**
     * @brief Create Outputs
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    template <std::size_t Idx, std::size_t N>
    void Logger<OutputC...>::create_outputs(const std::array<std::string_view, N>& arg_names)
    {
        using OutputType = std::tuple_element_t<Idx, std::tuple<OutputC...>>;
        const std::string_view tmp_name = (Idx < arg_names.size()) ? arg_names[Idx] : arg_names.back();

        this->m_outputs.emplace_back(std::make_unique<OutputType>(tmp_name));

        if constexpr (Idx + 1 < sizeof...(OutputC))
        {
            this->create_outputs<Idx + 1>(arg_names);
        }
    }

    /**
     * @brief Build Message
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    [[nodiscard]] std::string Logger<OutputC...>::build_message
    (
        std::string_view arg_msg,
        const std::source_location* arg_loc
    )
    {
        const auto tmp_ts = core::time::get_timestamp();
    
        if (arg_loc != nullptr)
        {
            const auto tmp_file = std::filesystem::path(arg_loc->file_name()).filename().string();
            return std::format(
                "[{}|{}:{}] {}",
                tmp_ts,
                tmp_file,
                arg_loc->line(),
                arg_msg
            );
        }
    
        return std::format("[{}] {}", tmp_ts, arg_msg);
    }

    /**
     * @brief Emit
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::emit
    (
        level_t arg_level,
        std::string_view arg_formatted,
        bool arg_count_level
    )
    {
        std::scoped_lock tmp_lock(this->m_mtx);

        std::ranges::for_each(this->m_outputs, [&](auto& tmp_out) {
            tmp_out->write(arg_level, arg_formatted);
        });

        if (arg_count_level)
        {
            const std::size_t tmp_idx = get_valid_index(to_index(arg_level));
            this->m_tests[tmp_idx].fetch_add(1, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Logger
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    template <typename... NameT> requires (sizeof...(NameT) >= 0)
    Logger<OutputC...>::Logger
    (
        std::string_view arg_firstname,
        NameT&&... arg_rest
    )
    {
        this->m_outputs.reserve(sizeof...(OutputC));
        const std::array<std::string_view, 1 + sizeof...(NameT)> tmp_names {
            arg_firstname,
            std::forward<NameT>(arg_rest)...
        };
        this->create_outputs<0>(tmp_names);
    }

    /**
     * @brief Write
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::write
    (
        level_t arg_level,
        std::string_view arg_msg,
        const std::source_location& arg_loc
    )
    {
        const std::string tmp_line = build_message(arg_msg, &arg_loc);
        this->emit(arg_level, tmp_line, true);
    }

    /**
     * @brief Write
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::write
    (
        level_t arg_level,
        std::string_view arg_title,
        std::string_view arg_msg,
        const std::source_location& arg_loc
    )
    {
        const std::string tmp_line = build_message(arg_msg, &arg_loc);
        const std::string tmp_full = arg_title.empty() ? tmp_line : std::format("[{}] {}", arg_title, tmp_line);
        this->emit(arg_level, tmp_full, true);
    }

    /**
     * @brief Write
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::write
    (
        std::string_view arg_title,
        std::string_view arg_msg
    )
    {
        const std::string tmp_line = build_message(arg_msg, nullptr);
        for (auto& tmp_out : this->m_outputs)
        {
            tmp_out->write(arg_title, tmp_line);
        }
    }

    /**
     * @brief Write
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::write
    (
        std::string_view arg_msg
    )
    {
        const std::string tmp_line = std::format(
            "[{}] {}",
            get_timestamp(),
            arg_msg
        );

        std::scoped_lock tmp_lock(this->m_mtx);
        std::ranges::for_each(this->m_outputs, [&](auto& tmp_out) {
            tmp_out->write(tmp_line);
        });
    }

    /**
     * @brief Print
     * 
     * @tparam OutputC 
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::print()
    {
        std::scoped_lock tmp_lock(this->m_mtx);

        std::ranges::for_each(this->m_outputs, [](auto& tmp_out) {
            tmp_out->print();
        });

        for (std::size_t tmp_count = 0; tmp_count < size_tests; ++tmp_count)
        {
            const std::size_t tmp_idx = get_valid_index(tmp_count);
            const std::size_t tmp_val = this->m_tests[tmp_idx].load(std::memory_order_relaxed);
            const std::string tmp_sum = std::format("{}: {}", to_string(tmp_count), tmp_val);

            std::ranges::for_each(this->m_outputs, [&](auto& tmp_out) {
                tmp_out->write("Logger", tmp_sum);
            });
        }
    }
}