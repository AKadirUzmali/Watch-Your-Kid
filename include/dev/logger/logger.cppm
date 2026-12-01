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
            std::vector<std::unique_ptr<Output>> m_outputs;
            std::array<std::atomic<std::size_t>, size_tests> m_tests {};

            mutable std::mutex m_mtx;

            template <std::size_t Idx, std::size_t N>
            void create_outputs(const std::array<std::string_view, N>& arg_names);

            [[nodiscard]] static std::string build_message(std::string_view arg_title,std::string_view arg_msg, const std::source_location* arg_loc);

            void emit(level_t arg_lvl, std::string_view arg_formatted, bool arg_count_level);

        public:
            template <typename... NameT> requires (sizeof...(NameT) >= 0)
            explicit Logger(std::string_view arg_firstname, NameT&&... arg_rest);

            Logger(const Logger&) = delete;
            Logger& operator=(const Logger&) = delete;

            Logger(Logger&&) noexcept = default;
            Logger& operator=(Logger&&) noexcept = default;

            void write(level_t arg_lvl, std::string_view arg_msg, const std::source_location& arg_loc = std::source_location::current());
            void write(level_t arg_lvl, std::string_view arg_title, std::string_view arg_msg, const std::source_location& arg_loc = std::source_location::current());
            void write(std::string_view arg_title, std::string_view arg_msg);
            void write(std::string_view arg_msg);

            void print();
    };

    /**
     * @brief Create Outputs
     *
     * Verilen çıktı tiplerinin (`OutputC...`) her biri için ilgili isimle
     * bir çıktı nesnesi üretip `m_outputs` listesine sırayla ekler.
     * `Idx` parametresi derleme zamanında ilerleyerek paketteki tüm çıktı tiplerini
     * dolaşır; `arg_names` dizisi eksik kalırsa son adı yedek olarak kullanır.
     * Bu yaklaşım, farklı çıktı türlerini çalışma zamanı yükü olmadan ve güvenli
     * biçimde başlatmak için kullanılır.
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
     * Mesaj oluşturma işlevi, verilen başlık, mesaj ve kaynak konum bilgilerini birleştirerek
     * formatlanmış bir log mesajı üretir. Bu işlev, log çıktılarında başlıkların,
     * zaman damgalarının ve kaynak konum bilgilerinin daha anlamlı ve izlenebilir olmasını sağlar.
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
     * Logger sınıfının temel işlevlerinden biri olan `emit`, verilen log seviyesine ve biçimlendirilmiş mesaja göre
     * tüm kayıt çıktısı nesnelerine (`OutputC...`) mesajı iletir.
     * Ayrıca, `arg_count_level` parametresi true ise, ilgili log seviyesi için sayaç artırılır.
     * Bu sayaçlar, log seviyelerinin kullanım istatistiklerini tutmak için kullanılır.
     * 
     * @param level_t Level
     * @param string_view Formatted Message
     * @param bool Count Level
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

        std::ranges::for_each(this->m_outputs, [&](auto& tmp_out) {
            if (tmp_out != nullptr)
                tmp_out->write(arg_lvl, arg_formatted);
        });

        if (arg_count_level)
        {
            const std::size_t tmp_idx = get_valid_index(to_index(arg_lvl));
            this->m_tests[tmp_idx].fetch_add(1, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Logger
     * 
     * Sınıf başlatıcısı, verilen çıktı tipleri (`OutputC...`) için her biriyle ilişkili isimleri alır ve
     * `m_outputs` listesine sırayla ekler. İlk isim `arg_firstname`, geri kalan isimler ise `arg_rest` parametreleri ile sağlanır.
     * Eğer sağlanan isim sayısı çıktı tiplerinden az ise, eksik isimler için son sağlanan isim yedek olarak kullanılır.
     * Bu sayede, farklı çıktı türlerini çalışma zamanı yükü olmadan ve güvenli biçimde başlatmak mümkün olur.
     * 
     * @param string_view First Name
     * @tparam NameT... Rest Names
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
     * Mesajı belirtilen log seviyesine göre tüm kayıt çıktısı nesnelerine iletir.
     * Ayrıca, `arg_loc` parametresi ile kaynak konum bilgisi sağlar.
     * Bu sayede, log mesajları daha anlamlı ve izlenebilir hale gelir.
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
     * Diğer `write` fonksiyonunun bir varyantı olarak, bu sürüm log seviyesini, başlığı,
     * mesajı ve kodun kaynak konumunu alır.
     * Bu sayede, log mesajları daha anlamlı ve izlenebilir hale gelir.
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
     * Mesajı belirtilen başlık ile tüm kayıt çıktısı nesnelerine iletir.
     * Bu sürüm, log seviyesini saymaz ve yalnızca başlık ve mesaj iletimi yapar.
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
     * Sadece mesajı tüm kayıt çıktısı nesnelerine iletir.
     * Bu sürüm, log seviyesini ve başlığı saymaz ve yalnızca mesaj iletimi yapar.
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
     * Çıktılara ait özet bilgileri ve log seviyelerine ait sayaçları yazdırır.
     * Bu fonksiyon, her bir çıktı nesnesinin `print` metodunu çağırır ve ardından log seviyelerine ait sayaçları formatlayarak tüm çıktı nesnelerine iletir.
     * Bu sayede, log seviyelerinin kullanım istatistiklerini ve çıktı yapılandırmalarını kolayca gözlemlemek mümkün olur.
     */
    template <class... OutputC> requires (sizeof...(OutputC) > 0)
    void Logger<OutputC...>::print()
    {
        std::scoped_lock tmp_lock(this->m_mtx);

        std::ranges::for_each(this->m_outputs, [](auto& tmp_out) {
            if (tmp_out != nullptr)
                tmp_out->print();
        });

        const std::string tmp_title = Output::format_title("Logger");

        for (std::size_t tmp_count = 0; tmp_count < size_tests; ++tmp_count)
        {
            const std::size_t tmp_idx = get_valid_index(tmp_count);
            const std::size_t tmp_val = this->m_tests[tmp_idx].load(std::memory_order_relaxed);
            const std::string tmp_sum = std::format("{}: {}", to_string(tmp_count), tmp_val);

            std::ranges::for_each(this->m_outputs, [&](auto& tmp_out) {
                if (tmp_out != nullptr)
                    tmp_out->write(tmp_title, tmp_sum);
            });
        }
    }
}