// Abdulkadir U. - 2026/11/29
module;

// Include
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

// Module
export module dev.logger.levels;

// Namespace
export namespace dev::logger::levels
{
    // Levels
    enum class level_t : std::uint8_t
    {
        Err = 0,
        Succ,
        Warn,
        Info,
        Debug,
        Text
    };

    // Level Arrays
    inline constexpr std::array<std::string_view, 6> levels {
        "Fail", "Pass", "Warn", "Info", "Debg", "Text"
    };

    inline constexpr std::array<std::string_view, 6> names {
        "Error", "Success", "Warning", "Information", "Debug", "Text"
    };

    // Sizes
    inline constexpr std::uint8_t size_levels = levels.size();
    inline constexpr std::uint8_t size_names = names.size();
    inline constexpr std::uint8_t size_tests = size_levels;

    // Assert
    static_assert(size_levels == size_names, "Levels and Names arrays size has to be match it");
    static_assert(size_levels == static_cast<std::uint16_t>(level_t::Text) + 1, "Levels and level_t enum size has to be match it");

    // Functions
    [[nodiscard]] constexpr std::uint8_t get_valid_index(std::uint8_t arg_index) noexcept;
    [[nodiscard]] constexpr std::uint8_t to_index(level_t arg_level) noexcept;
    [[nodiscard]] constexpr std::string_view to_string(level_t arg_level) noexcept;
    [[nodiscard]] constexpr std::string_view to_string(std::uint8_t arg_index) noexcept;

    /**
     * @brief Get Valid Index
     * 
     * Verilen indeksin geçerli olup olmadığını kontrol edip
     * geçerli ise aynı veri, değilse en üst indeks numarası döndürülür
     *
     * @param uint8_t Index 
     * @return uint8_t
     */
    [[nodiscard]] constexpr std::uint8_t get_valid_index(std::uint8_t arg_index) noexcept
    {
        return (arg_index < size_levels) ? arg_index : (size_levels - 1);
    }

    /**
     * @brief To Index
     * 
     * Farklı bir türden alınan veriyi index için uygun veri türünüe çevirir
     * 
     * @param level_t Level
     * @return uint8_t
     */
    [[nodiscard]] constexpr std::uint8_t to_index(level_t arg_level) noexcept
    {
        return static_cast<std::uint8_t>(arg_level);
    }

    /**
     * @brief To String
     * 
     * Alınan veriyi geçerli türe çevirim yaparak sonra
     * eşleştiği durum türündeki metini döndürür
     *
     * @param level_t Level
     * @return string_view
     */
    [[nodiscard]] constexpr std::string_view to_string(level_t arg_level) noexcept
    {
        return levels[get_valid_index(to_index(arg_level))];
    }

    /**
     * @brief To String
     * 
     * Verilen index numarasını geçerli türe çevirerek
     * tekabül ettiği durum adını döndürür
     *
     * @param uint8_t Index
     * @return string_view
     */
    [[nodiscard]] constexpr std::string_view to_string(std::uint8_t arg_index) noexcept
    {
        return names[get_valid_index(arg_index)];
    }
}