// Abdulkadir U. - 2026/11/27
#pragma once

// Include
#if defined (__DEBUGGER_T_DEV__)
    #include <algorithm>
    #include <cstdint>
    #include <set>
    #include <span>
#endif

// Debugger Not Defined
#if !defined (__DEBUGGER_T_DEV__)
    #define DEBUGGER(code, function)
    #define DEBUGGER_ADD_CODE(...)
    #define DEBUGGER_DEL_CODE(...)
#else
    // Namespace
    namespace dev::debugger
    {
        inline std::set<std::size_t> debug_codes;

        /**
         * @brief Add Debug Codes (Span)
         *
         * Hata ayıklama için aktif edilmek istenen kodları span üzerinden kümeye ekler.
         *
         * @param arg_codes std::span<const std::size_t>
         */
        inline void add_debug_codes(std::span<const std::size_t> arg_codes)
        {
            std::ranges::for_each(arg_codes, [](std::size_t tmp_code) noexcept {
                debug_codes.insert(tmp_code);
            });
        }

        /**
         * @brief Add Debug Codes (Variadic)
         *
         * Tek veya virgülle ayrılmış birden fazla kodu {} gerektirmeden kümeye ekler.
         *
         * @param arg_codes Codes...
         */
        template <typename... Codes>
            requires(sizeof...(Codes) > 0)
        inline void add_debug_codes(Codes... arg_codes)
        {
            (debug_codes.insert(static_cast<std::size_t>(arg_codes)), ...);
        }

        /**
         * @brief Del Debug Codes (Span)
         *
         * Devre dışı bırakılmak istenen kodları span üzerinden aktif listede varsa siler.
         *
         * @param arg_codes std::span<const std::size_t>
         */
        inline void del_debug_codes(std::span<const std::size_t> arg_codes)
        {
            std::ranges::for_each(arg_codes, [](std::size_t tmp_code) {
                debug_codes.erase(tmp_code);
            });
        }

        /**
         * @brief Del Debug Codes (Variadic)
         *
         * Tek veya virgülle ayrılmış birden fazla kodu {} gerektirmeden kümeden siler.
         *
         * @param arg_codes Codes...
         */
        template <typename... Codes>
            requires(sizeof...(Codes) > 0)
        inline void del_debug_codes(Codes... arg_codes)
        {
            (debug_codes.erase(static_cast<std::size_t>(arg_codes)), ...);
        }
    }

    #define DEBUGGER(code, function) \
        do \
        { \
            const auto tmp_target_code = static_cast<std::size_t>(code); \
            if (dev::debugger::debug_codes.contains(tmp_target_code)) \
            { \
                function; \
            } \
        } while (0)

    #define DEBUGGER_ADD_CODE(...) dev::debugger::add_debug_codes(__VA_ARGS__)
    #define DEBUGGER_DEL_CODE(...) dev::debugger::del_debug_codes(__VA_ARGS__)
#endif