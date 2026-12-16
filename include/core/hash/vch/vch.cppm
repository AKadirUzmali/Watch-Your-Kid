// Abdulkadir U. - 2026/12/16
module;

// Include
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <typeinfo>

// Import
import core.hash;

// Module
export module core.hash.vch;

// Namespace
export namespace core::hash::vch
{
    // Using
    using core::hash::Hash;

    // Class
    class Vch final : public Hash
    {
        public:
            static constexpr std::size_t state_words  = 4;
            static constexpr std::size_t raw_bytes    = state_words * sizeof(std::uint32_t);
            static constexpr std::size_t hex_char_len = raw_bytes * 2;
        
        private:
            static constexpr std::array<std::uint32_t, state_words> ss_seed =
            {
                0xab23c608U,
                0xec0f2698U,
                0x3021bdfeU,
                0x8c234feeU
            };
        
            static constexpr char s_hexmap[16] =
            {
                '0', '1', '2', '3', '4', '5', '6', '7',
                '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'
            };
        
            std::array<std::uint32_t, state_words> m_hash {};
            mutable std::array<char, hex_char_len + 1> m_hexlist {};
            mutable bool m_hex_dirty { true };
        
        public:
            Vch() noexcept;
            explicit Vch(std::string_view arg_contract, std::uint32_t arg_epoch = 0) noexcept;
        
            ~Vch() override = default;
        
            Vch(const Vch&) = delete;
            Vch& operator=(const Vch&) = delete;
        
            Vch(Vch&&) noexcept = default;
            Vch& operator=(Vch&&) noexcept = default;
        
            bool clean() noexcept override;
            bool update(std::string_view arg_hash) noexcept override;
        
            [[nodiscard]] bool compare(const Hash& arg_other) const noexcept override;
            [[nodiscard]] std::string_view get() const noexcept override;
        
        protected:
            void mix(std::uint32_t arg_value) noexcept override;
        
        private:
            void rebuild_hex() const noexcept;
    };

    /**
     * @brief Vch
     *
     * Nesneyi varsayilan durumla baslatir ve clean() cagirarak
     * hash durumunu baslangic tohumlarina (ss_seed) getirir.
     */
    Vch::Vch() noexcept
    {
        this->clean();
    }

    /**
     * @brief Vch
     *
     * Verilen sozlesme metnini ve istege bagli surum/donem degerini (arg_epoch)
     * isleyerek hazir bir VCH ozeti olusturur.
     *
     * @param string_view Contract
     * @param uint32_t Epoch
     */
    Vch::Vch(std::string_view arg_contract, std::uint32_t arg_epoch) noexcept
    {
        this->clean();
        this->update(arg_contract);
        this->mix(arg_epoch);
        this->rebuild_hex();
    }

    /**
     * @brief Clean
     *
     * Hash durumunu baslangic tohumlarina (ss_seed) dondurur,
     * hexadecimal dizisini sifirlar ve onbellek kirli bayragini acar.
     *
     * @return bool
     */
    bool Vch::clean() noexcept
    {
        this->m_hash = ss_seed;
        this->m_hexlist.fill('\0');
        this->m_hex_dirty = true;
        return true;
    }

    /**
     * @brief Update
     *
     * Gelen metindeki her byte'i sirayla mix() fonksiyonuna gondererek
     * mevcut hash durumunu gunceller ve hexadecimal onbellegi kirli isaretler.
     *
     * @param string_view Hash
     * @return bool
     */
    bool Vch::update(std::string_view arg_hash) noexcept
    {
        if (arg_hash.empty())
            return false;

        for (const char tmp_ch : arg_hash)
        {
            this->mix(static_cast<std::uint32_t>(static_cast<std::uint8_t>(tmp_ch)));
        }

        this->m_hex_dirty = true;
        return true;
    }

    /**
     * @brief Compare
     *
     * Karsilastirilan nesnenin dinamik turunu kontrol eder; farkli bir Hash
     * alt sinifiysa dogrudan false dondurur, ayni sinifsa ic durumu karsilastirir.
     *
     * @param Hash& Other
     * @return bool
     */
    [[nodiscard]] bool Vch::compare(const Hash& arg_other) const noexcept
    {
        if (typeid(*this) != typeid(arg_other))
            return false;

        const auto& tmp_other = static_cast<const Vch&>(arg_other);
        return this->m_hash == tmp_other.m_hash;
    }

    /**
     * @brief Get
     *
     * Hexadecimal onbellek guncel degilse rebuild_hex() ile yeniler ve
     * 32 karakterlik hexadecimal ozeti std::string_view olarak dondurur.
     *
     * @return string_view
     */
    [[nodiscard]] std::string_view Vch::get() const noexcept
    {
        if (this->m_hex_dirty)
        {
            this->rebuild_hex();
        }

        return std::string_view { this->m_hexlist.data(), hex_char_len };
    }

    /**
     * @brief Mix
     *
     * Verilen 32-bit degeri kaydirma, toplama, XOR ve 64-bit carpim
     * adimlariyla 4 kelimelik m_hash durumuna dagitir.
     *
     * @param uint32_t Value
     */
    void Vch::mix(std::uint32_t arg_value) noexcept
    {
        this->m_hash[0] ^= arg_value + (this->m_hash[3] << 6) + (this->m_hash[1] >> 2);
        this->m_hash[1] ^= static_cast<std::uint32_t>(
            static_cast<std::uint64_t>(this->m_hash[0]) * 0x2004abd2304cedffULL
        );
        this->m_hash[2] ^= this->m_hash[1] + (this->m_hash[0] << 4);
        this->m_hash[3] ^= this->m_hash[2] ^ (arg_value >> 3);
    }

    /**
     * @brief Rebuild Hex
     *
     * m_hash icindeki her 32-bit kelimeyi 4-bit'lik parcalar halinde
     * s_hexmap tablosundan kucuk harf hexadecimal karaktere cevirir
     * ve m_hexlist dizisini sonlandirici '\0' ile tamamlar.
     */
    void Vch::rebuild_hex() const noexcept
    {
        std::size_t tmp_idx = 0;

        for (std::size_t tmp_w = 0; tmp_w < state_words; ++tmp_w)
        {
            const std::uint32_t tmp_word = this->m_hash[tmp_w];
            for (int tmp_shift = 28; tmp_shift >= 0; tmp_shift -= 4)
            {
                this->m_hexlist[tmp_idx++] = s_hexmap[(tmp_word >> tmp_shift) & 0x0FU];
            }
        }

        this->m_hexlist[hex_char_len] = '\0';
        this->m_hex_dirty = false;
    }
}