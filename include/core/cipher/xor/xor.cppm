// Abdulkadir U. - 2026/12/16
module;

// Include
#include <cstddef>
#include <string>
#include <string_view>

// Import
import core.cipher;

// Module
export module core.cipher.xorc;

// Namespace
export namespace core::cipher::xorc
{
    // Using
    using core::cipher::Cipher;

    // Class
    class Xor final : public Cipher
    {
        private:
            [[nodiscard]] inline bool process(std::string& arg_text) noexcept;

        public:
            explicit Xor(const std::string& arg_name, const std::string& arg_key);

            [[nodiscard]] bool encrypt(std::string& arg_text) noexcept override;
            [[nodiscard]] bool decrypt(std::string& arg_text) noexcept override;
    };

    /**
     * @brief Xor
     *
     * `Xor` nesnesini algoritma adı ve anahtar ile başlatır.
     *
     * @param string& Name
     * @param string& Key
     */
    Xor::Xor
    (
        const std::string& arg_name,
        const std::string& arg_key
    )
        : Cipher(arg_name, arg_key)
    {}

    /**
     * @brief Process
     *
     * Metin tamponundaki byte'ları anahtar byte'larıyla yerinde (`in-place`)
     * Xor işlemine tabi tutar.
     * Nesne hatalı durumdaysa (`has_error()`) `false` döner; metin boşsa
     * değişiklik yapmadan `true` döndürür. Anahtar indeksi `tmp_key_len`
     * sınırına ulaştığında sıfırlanarak döngüsel ilerler.
     *
     * @param string& Text
     * @return bool
     */
    inline bool Xor::process(std::string& arg_text) noexcept
    {
        if (this->has_error())
            return false;

        const std::size_t tmp_text_len = arg_text.size();
        if (tmp_text_len == 0)
            return true;

        const std::string& tmp_key = this->get_key();
        const std::size_t tmp_key_len = tmp_key.size();

        unsigned char* const tmp_dst = reinterpret_cast<unsigned char*>(arg_text.data());
        const unsigned char* const tmp_src_key = reinterpret_cast<const unsigned char*>(tmp_key.data());

        std::size_t tmp_key_idx = 0;
        for (std::size_t tmp_idx = 0; tmp_idx < tmp_text_len; ++tmp_idx)
        {
            tmp_dst[tmp_idx] ^= tmp_src_key[tmp_key_idx];

            ++tmp_key_idx;
            if (tmp_key_idx == tmp_key_len)
                tmp_key_idx = 0;
        }

        return true;
    }

    /**
     * @brief Encrypt
     *
     * Verilen metni XOR anahtarı ile şifreler.
     *
     * @param string& Text
     * @return bool
     */
    bool Xor::encrypt(std::string& arg_text) noexcept
    {
        return this->process(arg_text);
    }

    /**
     * @brief Decrypt
     *
     * Xor ile şifrelenmiş metni aynı anahtar ile çözer.
     *
     * @param string& Text
     * @return bool
     */
    bool Xor::decrypt(std::string& arg_text) noexcept
    {
        return this->process(arg_text);
    }
}