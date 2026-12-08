// Abdulkadir U. - 2026/12/07
module;

// Include
#include <cstddef>
#include <cstdint>
#include <array>
#include <format>
#include <string>
#include <string_view>

// Module
export module core.charset.utf;

// Namespace
namespace core::charset::utf
{
    //
    inline constexpr char32_t key_replacement_char = U'\uFFFD';

    // Function Prototype
    export [[nodiscard]] constexpr bool is_valid_scalar(char32_t arg_cp) noexcept;

    export [[nodiscard]] constexpr std::string to_utf8(std::u32string_view arg_text);
    export [[nodiscard]] constexpr std::u32string to_utf32(std::string_view arg_text);

    export [[nodiscard]] constexpr std::string to_lower(std::string_view arg_text);
    export [[nodiscard]] constexpr std::u32string to_lower(std::u32string_view arg_text);

    export [[nodiscard]] constexpr std::string to_upper(std::string_view arg_text);
    export [[nodiscard]] constexpr std::u32string to_upper(std::u32string_view arg_text);

    export [[nodiscard]] inline std::string to_visible(std::u32string_view arg_text);

    export template <typename StringT>
    [[nodiscard]] constexpr bool is_equal(StringT arg_first, StringT arg_second) noexcept;

    export [[nodiscard]] constexpr bool cmp_utf8(std::string_view arg_first, std::string_view arg_second) noexcept;
    export [[nodiscard]] constexpr bool cmp_utf32(std::u32string_view arg_first, std::u32string_view arg_second) noexcept;

    /**
     * @brief Is Valid Scalar
     * 
     * Verilen 32-bit kod noktasının (code point) UTF-8 ve UTF-32 standartlarına
     * uygun, geçerli bir Unicode skaler değeri olup olmadığını denetler.
     * 
     * Geçerlilik kuralları:
     * - Unicode üst sınırını aşmamalıdır (U+0000 .. U+10FFFF).
     * - Yalnızca UTF-16 çiftleri için ayrılmış surrogate aralığında (U+D800 .. U+DFFF) olmamalıdır.
     *
     * @param char32_t Cp 
     * @return bool
     */
    [[nodiscard]] constexpr bool is_valid_scalar(char32_t arg_cp) noexcept
    {
        return arg_cp <= 0x10FFFF && (arg_cp < 0xD800 || arg_cp > 0xDFFF);
    }

    /**
     * @brief To Utf8
     *
     * Verilen UTF-32 karakter görünümündeki (`std::u32string_view`) kod noktalarını
     * standart UTF-8 bayt dizisine dönüştürür. Geçerli bir Unicode skaler değeri
     * olmayan kod noktaları (`is_valid_scalar` ile denetlenir; `U+10FFFF` üzeri
     * değerler ve `U+D800..U+DFFF` surrogate aralığı) `U+FFFD` yedek karakteri
     * (`\xEF\xBF\xBD`) olarak kodlanır. `constexpr` bağlamda da çalışabilir.
     *
     * @param u32string_view Text
     * @return string
     */
    [[nodiscard]] constexpr std::string to_utf8(std::u32string_view arg_text)
    {
        std::string tmp_out;
        tmp_out.reserve(arg_text.size() * 4);

        for (char32_t tmp_raw : arg_text)
        {
            const char32_t tmp_cp = is_valid_scalar(tmp_raw) ? tmp_raw : key_replacement_char;

            if (tmp_cp <= 0x7F)
            {
                tmp_out.push_back(static_cast<char>(tmp_cp));
            }
            else if (tmp_cp <= 0x7FF)
            {
                tmp_out.push_back(static_cast<char>(0xC0 | (tmp_cp >> 6)));
                tmp_out.push_back(static_cast<char>(0x80 | (tmp_cp & 0x3F)));
            }
            else if (tmp_cp <= 0xFFFF)
            {
                tmp_out.push_back(static_cast<char>(0xE0 | (tmp_cp >> 12)));
                tmp_out.push_back(static_cast<char>(0x80 | ((tmp_cp >> 6) & 0x3F)));
                tmp_out.push_back(static_cast<char>(0x80 | (tmp_cp & 0x3F)));
            }
            else
            {
                tmp_out.push_back(static_cast<char>(0xF0 | (tmp_cp >> 18)));
                tmp_out.push_back(static_cast<char>(0x80 | ((tmp_cp >> 12) & 0x3F)));
                tmp_out.push_back(static_cast<char>(0x80 | ((tmp_cp >> 6) & 0x3F)));
                tmp_out.push_back(static_cast<char>(0x80 | (tmp_cp & 0x3F)));
            }
        }

        return tmp_out;
    }

    /**
     * @brief To Utf32
     *
     * Verilen UTF-8 bayt görünümündeki (`std::string_view`) kod noktalarını
     * 32-bit Unicode kod noktalarına (`std::u32string`) çözümler. Eksik baytlı,
     * geçersiz devam baytlı, fazla baytlı (`overlong`) veya geçerli Unicode
     * skaler değeri olmayan (`is_valid_scalar` dışı) diziler `U+FFFD`
     * yedek karakterine dönüştürülerek metnin geri kalanı işlenmeye devam
     * edilir. `constexpr` bağlamda da çalışabilir.
     *
     * @param string_view Text
     * @return u32string
     */
    [[nodiscard]] constexpr std::u32string to_utf32(std::string_view arg_text)
    {
        std::u32string tmp_out;
        tmp_out.reserve(arg_text.size());

        std::size_t tmp_count = 0;
        const std::size_t tmp_size = arg_text.size();

        auto tmp_emit_replacement = [&tmp_out, &tmp_count]() noexcept {
            tmp_out.push_back(key_replacement_char);
            ++tmp_count;
        };

        while (tmp_count < tmp_size)
        {
            const auto tmp_b0 = static_cast<unsigned char>(arg_text[tmp_count]);

            if (tmp_b0 < 0x80)
            {
                tmp_out.push_back(static_cast<char32_t>(tmp_b0));
                ++tmp_count;
            }
            else if ((tmp_b0 & 0xE0) == 0xC0)
            {
                if (tmp_count + 1 >= tmp_size) { tmp_emit_replacement(); continue; }
                const auto tmp_b1 = static_cast<unsigned char>(arg_text[tmp_count + 1]);
                if ((tmp_b1 & 0xC0) != 0x80) { tmp_emit_replacement(); continue; }

                const char32_t tmp_cp = ((static_cast<char32_t>(tmp_b0 & 0x1F)) << 6) |
                    static_cast<char32_t>(tmp_b1 & 0x3F);

                if (tmp_cp < 0x80 || !is_valid_scalar(tmp_cp))
                {
                    tmp_emit_replacement();
                    continue;
                }

                tmp_out.push_back(tmp_cp);
                tmp_count += 2;
            }
            else if ((tmp_b0 & 0xF0) == 0xE0)
            {
                if (tmp_count + 2 >= tmp_size) { tmp_emit_replacement(); continue; }
                const auto tmp_b1 = static_cast<unsigned char>(arg_text[tmp_count + 1]);
                const auto tmp_b2 = static_cast<unsigned char>(arg_text[tmp_count + 2]);
                if ((tmp_b1 & 0xC0) != 0x80 || (tmp_b2 & 0xC0) != 0x80) { tmp_emit_replacement(); continue; }

                const char32_t tmp_cp = ((static_cast<char32_t>(tmp_b0 & 0x0F)) << 12) |
                    ((static_cast<char32_t>(tmp_b1 & 0x3F)) << 6) |
                    static_cast<char32_t>(tmp_b2 & 0x3F);

                if (tmp_cp < 0x800 || !is_valid_scalar(tmp_cp))
                {
                    tmp_emit_replacement();
                    continue;
                }

                tmp_out.push_back(tmp_cp);
                tmp_count += 3;
            }
            else if ((tmp_b0 & 0xF8) == 0xF0)
            {
                if (tmp_count + 3 >= tmp_size) { tmp_emit_replacement(); continue; }
                const auto tmp_b1 = static_cast<unsigned char>(arg_text[tmp_count + 1]);
                const auto tmp_b2 = static_cast<unsigned char>(arg_text[tmp_count + 2]);
                const auto tmp_b3 = static_cast<unsigned char>(arg_text[tmp_count + 3]);
                if ((tmp_b1 & 0xC0) != 0x80 || (tmp_b2 & 0xC0) != 0x80 || (tmp_b3 & 0xC0) != 0x80)
                {
                    tmp_emit_replacement();
                    continue;
                }

                const char32_t tmp_cp = ((static_cast<char32_t>(tmp_b0 & 0x07)) << 18) |
                    ((static_cast<char32_t>(tmp_b1 & 0x3F)) << 12) |
                    ((static_cast<char32_t>(tmp_b2 & 0x3F)) << 6) |
                    static_cast<char32_t>(tmp_b3 & 0x3F);

                if (tmp_cp < 0x10000 || !is_valid_scalar(tmp_cp))
                {
                    tmp_emit_replacement();
                    continue;
                }

                tmp_out.push_back(tmp_cp);
                tmp_count += 4;
            }
            else
            {
                tmp_emit_replacement();
            }
        }

        return tmp_out;
    }

    /**
     * @brief To Lower
     *
     * Verilen metin görünümündeki (`std::string_view`) temel ASCII büyük
     * harfleri (`'A'`..`'Z'`) karşılık gelen küçük harflere (`'a'`..`'z'`)
     * dönüştürür; diğer baytları değiştirmeden korur. `constexpr` bağlamda
     * çalışabilir.
     *
     * @param string_view Text
     * @return string
     */
    [[nodiscard]] constexpr std::string to_lower(std::string_view arg_text)
    {
        std::string tmp_out;
        tmp_out.reserve(arg_text.size());

        for (char tmp_ch : arg_text)
        {
            if (tmp_ch >= 'A' && tmp_ch <= 'Z')
                tmp_out.push_back(static_cast<char>(tmp_ch + ('a' - 'A')));
            else
                tmp_out.push_back(static_cast<char>(tmp_ch));
        }

        return tmp_out;
    }

    /**
     * @brief To Lower
     *
     * Verilen 32-bit karakter görünümündeki (`std::u32string_view`) temel ASCII
     * büyük harfleri (`U'A'`..`U'Z'`) küçük harflere (`U'a'`..`U'z'`) çevirir;
     * diğer Unicode kod noktalarını değiştirmeden aktarır. `constexpr` bağlamda
     * çalışabilir.
     *
     * @param u32string_view Text
     * @return u32string 
     */
    [[nodiscard]] constexpr std::u32string to_lower(std::u32string_view arg_text)
    {
        std::u32string tmp_out;
        tmp_out.reserve(arg_text.size());

        for (char32_t tmp_ch : arg_text)
        {
            if (tmp_ch >= U'A' && tmp_ch <= U'Z')
                tmp_out.push_back(tmp_ch + (U'a' - U'A'));
            else
                tmp_out.push_back(tmp_ch);
        }

        return tmp_out;
    }

    /**
     * @brief To Upper
     *
     * Verilen metin görünümündeki (`std::string_view`) temel ASCII küçük
     * harfleri (`'a'`..`'z'`) karşılık gelen büyük harflere (`'A'`..`'Z'`)
     * dönüştürür; diğer baytları değiştirmeden korur. `constexpr` bağlamda
     * çalışabilir.
     *
     * @param string_view Text 
     * @return string 
     */
    [[nodiscard]] constexpr std::string to_upper(std::string_view arg_text)
    {
        std::string tmp_out;
        tmp_out.reserve(arg_text.size());

        for (char tmp_ch : arg_text)
        {
            if (tmp_ch >= 'a' && tmp_ch <= 'z')
                tmp_out.push_back(static_cast<char>(tmp_ch - ('a' - 'A')));
            else
                tmp_out.push_back(tmp_ch);
        }

        return tmp_out;
    }

    /**
     * @brief To Upper
     *
     * Verilen 32-bit karakter görünümündeki (`std::u32string_view`) temel ASCII
     * küçük harfleri (`U'a'`..`U'z'`) büyük harflere (`U'A'`..`U'Z'`) çevirir;
     * diğer Unicode kod noktalarını değiştirmeden aktarır. `constexpr` bağlamda
     * çalışabilir.
     *
     * @param u32string_view Text 
     * @return u32string 
     */
    [[nodiscard]] constexpr std::u32string to_upper(std::u32string_view arg_text)
    {
        std::u32string tmp_out;
        tmp_out.reserve(arg_text.size());

        for (char32_t tmp_ch : arg_text)
        {
            if (tmp_ch >= U'a' && tmp_ch <= U'z')
                tmp_out.push_back(tmp_ch - (U'a' - U'A'));
            else
                tmp_out.push_back(tmp_ch);
        }

        return tmp_out;
    }

    /**
     * @brief To Visible
     *
     * Verilen UTF-32 karakter görünümündeki (`std::u32string_view`) yazdırılabilir
     * temel ASCII karakterleri (`0x20`..`0x7E`) doğrudan metne ekler; kontrol
     * karakterleri ve ASCII dışı kod noktalarını konsol/log çıktısında okunabilir
     * kalması için `\x<hex>` biçiminde temsil eder.
     *
     * @param u32string_view Text
     * @return string
     */
    [[nodiscard]] inline std::string to_visible(std::u32string_view arg_text)
    {
        std::string tmp_out;
        tmp_out.reserve(arg_text.size() * 2);

        std::array<char, 16> tmp_hex_buff {};

        for (char32_t tmp_ch : arg_text)
        {
            if (tmp_ch >= 0x20 && tmp_ch <= 0x7E)
            {
                tmp_out.push_back(static_cast<char>(tmp_ch));
            }
            else
            {
                const auto tmp_res = std::format_to_n(
                    tmp_hex_buff.data(),
                    tmp_hex_buff.size(),
                    "\\x{:x}",
                    static_cast<std::uint32_t>(tmp_ch)
                );

                tmp_out.append(tmp_hex_buff.data(), static_cast<std::size_t>(tmp_res.out - tmp_hex_buff.data()));
            }
        }

        return tmp_out;
    }

    /**
     * @brief Is Equal
     *
     * Aynı görünüm/metin türüne sahip iki değeri (`StringT`) önce boyutlarına
     * göre kontrol eder; boyutlar eşitse elemanları sırayla karşılaştırır ve
     * ilk uyumsuzlukta `false` döndürür. Tüm elemanlar eşleşirse `true` döner.
     *
     * @tparam StringT First 
     * @tparam StringT Second 
     * @return bool
     */
    template <typename StringT>
    [[nodiscard]] constexpr bool is_equal(StringT arg_first, StringT arg_second) noexcept
    {
        if (arg_first.size() != arg_second.size())
            return false;

        for (std::size_t tmp_count = 0; tmp_count < arg_first.size(); ++tmp_count)
        {
            if (arg_first[tmp_count] != arg_second[tmp_count])
                return false;
        }

        return true;
    }

    /**
     * @brief Compare Utf8
     *
     * İki UTF-8 bayt görünümünü (`std::string_view`) `is_equal` üzerinden
     * boyut ve bayt düzeyinde birebir eşitlik açısından karşılaştırır.
     *
     * @param string_view First
     * @param string_view Second 
     * @return bool
     */
    [[nodiscard]] constexpr bool cmp_utf8(std::string_view arg_first, std::string_view arg_second) noexcept
    {
        return is_equal(arg_first, arg_second);
    }

    /**
     * @brief Compare Utf32
     *
     * İki UTF-32 kod noktası görünümünü (`std::u32string_view`) `is_equal`
     * üzerinden boyut ve `char32_t` düzeyinde birebir eşitlik açısından
     * karşılaştırır.
     *
     * @param u32string_view First 
     * @param u32string_view Second 
     * @return bool
     */
    [[nodiscard]] constexpr bool cmp_utf32(std::u32string_view arg_first, std::u32string_view arg_second) noexcept
    {
        return is_equal(arg_first, arg_second);
    }
}