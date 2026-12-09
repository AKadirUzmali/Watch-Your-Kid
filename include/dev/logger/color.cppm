// Abdulkadir U. - 2026/12/09
module;

// Include
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string_view>

#include <core/system/hardware/os/macros.hpp>
#if defined(__OS_WINDOWS__)
    #include <Windows.h>
#endif

// Import
import dev.logger.levels;

// Module
export module dev.logger.color;

// Namespace
export namespace dev::logger::color
{
    // Using
    using dev::logger::levels::level_t;

    // Color
    enum class Color : std::uint8_t
    {
        Black = 0,
        Red,
        Green,
        Yellow,
        Blue,
        Purple,
        Turquoise,
        White,
        Reset
    };

    // Color Array
    inline constexpr std::array<Color, 9> console_colors {
        Color::Red,
        Color::Green,
        Color::Yellow,
        Color::Blue,
        Color::Purple,
        Color::Black,
        Color::Turquoise,
        Color::White,
        Color::Reset
    };

    // Limit
    inline constexpr std::size_t size_console_colors = console_colors.size();

    // Function Prototype
    [[nodiscard]] constexpr Color get_console_color(std::size_t arg_index) noexcept;
    [[nodiscard]] constexpr Color get_level_color(level_t arg_level) noexcept;

    #if defined(__OS_WINDOWS__)
        [[nodiscard]] constexpr WORD get_color(Color arg_c) noexcept;
    #else
        [[nodiscard]] constexpr std::string_view get_color(Color arg_c) noexcept;
    #endif

    inline void set_color(Color arg_console_color) noexcept;
    inline void set_color(level_t arg_level) noexcept;
    inline void reset_color() noexcept;

    /**
     * @brief 
     * 
     * Verilen indeks `size_console_colors` sınırının içindeyse ilgili `Color`
     * değerini, aksi durumda güvenli varsayılan olarak `Color::Reset` döndürür.
     *
     * @param size_t Index
     * @return Color
     */
    [[nodiscard]] constexpr Color get_console_color(std::size_t arg_index) noexcept
    {
        return arg_index < size_console_colors ? console_colors[arg_index] : Color::Reset;
    }

    /**
     * @brief 
     * 
     *
     *
     * `Info` için turkuaz, `Succ` için yeşil, `Warn` için sarı ve hata seviyeleri için
     * kırmızı renk seçer; diğer seviyelerde `Color::Reset` döner.
     *
     * @param level_t Level
     * @return Color
     */
    [[nodiscard]] constexpr Color get_level_color(level_t arg_level) noexcept
    {
        switch (arg_level)
        {
            case level_t::Info: return Color::Blue;
            case level_t::Succ: return Color::Green;
            case level_t::Warn: return Color::Yellow;
            case level_t::Err:  return Color::Red;
            case level_t::Text: return Color::Purple;
            default:            return Color::Reset;
        }
    }

    #if defined(__OS_WINDOWS__)
        /**
         * @brief Get Color (Windows)
         *
         * `Color` değerini Windows konsol özniteliğine (`WORD`) çevirir.
         *
         * @param Color Color
         * @return WORD
         */
        [[nodiscard]] constexpr WORD get_color(Color arg_c) noexcept
        {
            switch (arg_c)
            {
                case Color::Black:     return 0;
                case Color::Blue:      return 1;
                case Color::Green:     return 2;
                case Color::Turquoise: return 3;
                case Color::Red:       return 4;
                case Color::Purple:    return 5;
                case Color::Yellow:    return 6;
                case Color::White:
                case Color::Reset:
                default:               return 7;
            }
        }
    #else
        /**
         * @brief Get Color (Linux)
         *
         * `Color` değerini POSIX/ANSI terminal kaçış dizisine çevirir.
         *
         * @param Color
         * @param Linkedin
         */
        [[nodiscard]] constexpr std::string_view get_color(Color arg_c) noexcept
        {
            switch (arg_c)
            {
                case Color::Black:     return "\033[30m";
                case Color::Red:       return "\033[31m";
                case Color::Green:     return "\033[32m";
                case Color::Yellow:    return "\033[33m";
                case Color::Blue:      return "\033[34m";
                case Color::Purple:    return "\033[35m";
                case Color::Turquoise: return "\033[36m";
                case Color::White:     return "\033[37m";
                case Color::Reset:
                default:               return "\033[0m";
            }
        }
    #endif

    /**
     * @brief Set Color
     *
     * Konsol metin rengini doğrudan `Color` değerine göre ayarlar.
     *Windows'ta geçerli `STD_OUTPUT_HANDLE` üzerinden `SetConsoleTextAttribute`,
     *diğer sistemlerde `std::cout` üzerinden ANSI kaçış kodu uygular.
     *
     * @tparam Color ConsoleColor
     */
    inline void set_color(Color arg_console_color) noexcept
    {
        #if defined(__OS_WINDOWS__)
            const HANDLE tmp_h_out = ::GetStdHandle(STD_OUTPUT_HANDLE);
            if (tmp_h_out != nullptr && tmp_h_out != INVALID_HANDLE_VALUE)
            {
                ::SetConsoleTextAttribute(tmp_h_out, get_color(arg_console_color));
            }
        #else
            std::cout << get_color(arg_console_color);
        #endif
    }

    /**
     * @brief Set Color
     *
     * Log seviyesine (`level_t`) göre konsol rengini ayarlar.
     *
     * @param level_t Level
     */
    inline void set_color(level_t arg_level) noexcept
    {
        set_color(get_level_color(arg_level));
    }

    /**
     * @brief Reset Color
     *
     * Konsol rengini varsayılan (`Color::Reset`) durumuna sıfırlar.
     */
    inline void reset_color() noexcept
    {
        set_color(Color::Reset);
    }
}