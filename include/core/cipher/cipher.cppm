// Abdulkadir U. - 2026/12/16
module;

// Include
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

// Module
export module core.cipher;

// Namespace
export namespace core::cipher
{
    // Namespace
    namespace detail
    {
        /**
         * @brief Secure Wipe
         *
         * Verilen metin belleğini sıfırlar ve içeriğini temizler.
         *
         * @param string& Text
         */
        inline void secure_wipe(std::string& arg_text) noexcept
        {
            for (volatile char& tmp_ch : arg_text)
                tmp_ch = '\0';

            arg_text.clear();
        }
    }

    // Namespace
    namespace limits
    {
        // Limit
        inline constexpr std::size_t min_len_name = 1;
        inline constexpr std::size_t max_len_name = 64;

        inline constexpr std::size_t min_len_key  = 1;
        inline constexpr std::size_t max_len_key  = 8192;
    }

    // Class
    class Cipher
    {
        private:
            std::string m_name {};
            std::string m_key  {};

        private:
            void clear() noexcept;

            bool set_name(std::string_view arg_name) noexcept;
            bool set_key(std::string_view arg_key) noexcept;

        public:
            explicit Cipher(std::string_view arg_name, std::string_view arg_key) noexcept;
            Cipher(Cipher&& arg_other) noexcept;
            Cipher& operator=(Cipher&& arg_other) noexcept;

            Cipher(const Cipher&) = delete;
            Cipher& operator=(const Cipher&) = delete;

            virtual ~Cipher() noexcept;

            [[nodiscard]] virtual bool has_error() const noexcept;

            [[nodiscard]] bool has_name() const noexcept;
            [[nodiscard]] bool has_key() const noexcept;

            [[nodiscard]] const std::string& get_name() const noexcept;
            [[nodiscard]] const std::string& get_key() const noexcept;

            [[nodiscard]] virtual bool encrypt(std::string& arg_text) noexcept;
            [[nodiscard]] virtual bool decrypt(std::string& arg_text) noexcept;

            [[nodiscard]] static constexpr bool is_valid_name(std::string_view arg_name) noexcept;
            [[nodiscard]] static constexpr bool is_valid_key(std::string_view arg_key) noexcept;
    };

    /**
     * @brief Cipher
     *
     * Şifreleme nesnesini isim ve anahtar ile başlatır.
     *
     * @param string_view Name
     * @param string_view Key
     */
    Cipher::Cipher
    (
        std::string_view arg_name,
        std::string_view arg_key
    ) noexcept
    {
        (void)this->set_name(arg_name);
        (void)this->set_key(arg_key);
    }

    /**
     * @brief Cipher
     *
     * Taşıma kurucusu; isim ve anahtarı doğrulanmış şekilde aktarır
     * ve aktarılan alanları kaynak nesneden temizler.
     *
     * @param Cipher&& Other
     */
    Cipher::Cipher
    (
        Cipher&& arg_other
    ) noexcept
    {
        if (this->set_name(arg_other.m_name))
            detail::secure_wipe(arg_other.m_name);

        if (this->set_key(arg_other.m_key))
            detail::secure_wipe(arg_other.m_key);
    }

    /**
     * @brief operator=
     *
     * Taşıma atama operatörü; mevcut veriyi temizler, yeni veriyi
     * doğrulayarak aktarır ve kaynak veriyi sıfırlar.
     *
     * @param Cipher&& Other
     * @return Cipher&
     */
    Cipher& Cipher::operator=
    (
        Cipher&& arg_other
    ) noexcept
    {
        if (this != &arg_other)
        {
            this->clear();

            if (this->set_name(arg_other.m_name))
                detail::secure_wipe(arg_other.m_name);

            if (this->set_key(arg_other.m_key))
                detail::secure_wipe(arg_other.m_key);
        }

        return *this;
    }

    /**
     * @brief ~Cipher
     *
     * Yıkıcı; nesne yok edilirken isim ve anahtar verisini güvenli şekilde sıfırlar.
     */
    Cipher::~Cipher() noexcept
    {
        this->clear();
    }

    /**
     * @brief Clear
     *
     * İsim ve anahtar alanlarının belleğini sıfırlayıp boşaltır.
     */
    void Cipher::clear() noexcept
    {
        detail::secure_wipe(this->m_name);
        detail::secure_wipe(this->m_key);
    }

    /**
     * @brief Set Name
     *
     * İsim sınırlarını kontrol eder ve geçerliyse `m_name` alanına atar.
     *
     * @param string_view Name
     * @return bool
     */
    bool Cipher::set_name
    (
        std::string_view arg_name
    ) noexcept
    {
        if (!is_valid_name(arg_name))
            return false;

        try
        {
            this->m_name.assign(arg_name);
            return this->m_name == arg_name;
        }
        catch (...)
        {
            detail::secure_wipe(this->m_name);
            return false;
        }
    }

    /**
     * @brief Set Key
     *
     * Anahtar sınırlarını kontrol eder ve geçerliyse `m_key` alanına atar.
     *
     * @param string_view Key
     * @return bool
     */
    bool Cipher::set_key
    (
        std::string_view arg_key
    ) noexcept
    {
        if (!is_valid_key(arg_key))
            return false;

        try
        {
            this->m_key.assign(arg_key);
            return this->m_key == arg_key;
        }
        catch (...)
        {
            detail::secure_wipe(this->m_key);
            return false;
        }
    }

    /**
     * @brief Has Error
     *
     * Nesnede isim veya anahtar kaynaklı hata olup olmadığını döndürür.
     *
     * @return bool
     */
    [[nodiscard]] bool Cipher::has_error() const noexcept
    {
        return !this->has_name() || !this->has_key();
    }

    /**
     * @brief Has Name
     *
     * Geçerli bir isim tanımlanıp tanımlanmadığını kontrol eder.
     *
     * @return bool
     */
    [[nodiscard]] bool Cipher::has_name() const noexcept
    {
        return is_valid_name(this->m_name);
    }

    /**
     * @brief Has Key
     *
     * Geçerli bir anahtar tanımlanıp tanımlanmadığını kontrol eder.
     *
     * @return bool
     */
    [[nodiscard]] bool Cipher::has_key() const noexcept
    {
        return is_valid_key(this->m_key);
    }

    /**
     * @brief Get Name
     *
     * Tanımlı algoritma adını salt-okunur referans olarak döndürür.
     *
     * @return string&
     */
    [[nodiscard]] const std::string& Cipher::get_name() const noexcept
    {
        return this->m_name;
    }

    /**
     * @brief Get Key
     *
     * Tanımlı anahtarı salt-okunur referans olarak döndürür.
     *
     * @return string&
     */
    [[nodiscard]] const std::string& Cipher::get_key() const noexcept
    {
        return this->m_key;
    }

    /**
     * @brief Encrypt
     *
     * Verilen metni şifreler (türetilmiş sınıflar tarafından uygulanmalıdır).
     *
     * @param string& Text
     * @return bool
     */
    [[nodiscard]] bool Cipher::encrypt
    (
        std::string& arg_text
    ) noexcept
    {
        (void)arg_text;
        return false;
    }

    /**
     * @brief Decrypt
     *
     * Şifrelenmiş metni çözer (türetilmiş sınıflar tarafından uygulanmalıdır).
     *
     * @param string& Text
     * @return bool
     */
    [[nodiscard]] bool Cipher::decrypt
    (
        std::string& arg_text
    ) noexcept
    {
        (void)arg_text;
        return false;
    }

    /**
     * @brief Is Valid Name
     *
     * Verilen ismin uzunluk sınırlarına uygunluğunu denetler.
     *
     * @param string_view Name
     * @return bool
     */
    [[nodiscard]] constexpr bool Cipher::is_valid_name
    (
        std::string_view arg_name
    ) noexcept
    {
        const std::size_t tmp_len = arg_name.size();
        return tmp_len >= limits::min_len_name && tmp_len <= limits::max_len_name;
    }

    /**
     * @brief Is Valid Key
     *
     * Verilen anahtarın uzunluk sınırlarına uygunluğunu denetler.
     *
     * @param string_view Key
     * @return bool
     */
    [[nodiscard]] constexpr bool Cipher::is_valid_key
    (
        std::string_view arg_key
    ) noexcept
    {
        const std::size_t tmp_len = arg_key.size();
        return tmp_len >= limits::min_len_key && tmp_len <= limits::max_len_key;
    }
}