// Abdulkadir U. - 2026/12/16
// Not: Test kodları Google Gemini tarafından hazırlanmıştır.
// Geliştirici tarafından ise sadece belirli başlı hatalar, düzeltmeler ve yenilikler yapılmıştır.

// Include
#include <cassert>
#include <cstddef>
#include <filesystem>
#include <format>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

// Import
import core.sys.hardware.os;
import core.charset.utf;
import core.cipher;
import core.cipher.xorc;

import dev.logger.levels;
import dev.logger.output;
import dev.logger.output.consoleout;
import dev.logger.output.fileout;
import dev.logger;

namespace test_cipher_xor_logger
{
    namespace fs = std::filesystem;

    using core::cipher::Cipher;
    using core::cipher::limits::max_len_key;
    using core::cipher::limits::max_len_name;
    using core::cipher::xorc::Xor;
    using core::sys::hardware::os::get_name_os;

    using dev::logger::Logger;
    using dev::logger::levels::level_t;
    using dev::logger::output::consoleout::ConsoleOut;
    using dev::logger::output::fileout::FileOut;

    struct CipherTestStats
    {
        std::size_t passed = 0;
        std::size_t failed = 0;
    };

    template <typename LoggerT>
    void record_case(
        LoggerT& arg_logger,
        CipherTestStats& arg_stats,
        std::string_view arg_name,
        bool arg_ok,
        std::string_view arg_detail = {}
    )
    {
        if (arg_ok)
        {
            ++arg_stats.passed;
            if (arg_detail.empty())
                arg_logger.write(level_t::Succ, "Cipher-XOR", std::format("{}", arg_name));
            else
                arg_logger.write(level_t::Succ, "Cipher-XOR", std::format("{} ({})", arg_name, arg_detail));
        }
        else
        {
            ++arg_stats.failed;
            if (arg_detail.empty())
                arg_logger.write(level_t::Err, "Cipher-XOR", std::format("{}", arg_name));
            else
                arg_logger.write(level_t::Err, "Cipher-XOR", std::format("{} -> {}", arg_name, arg_detail));
        }
    }

    [[nodiscard]] std::string to_hex_bytes(std::string_view arg_bytes)
    {
        std::ostringstream tmp_oss;
        tmp_oss << std::hex << std::setfill('0');

        for (unsigned char tmp_b : arg_bytes)
            tmp_oss << std::setw(2) << static_cast<unsigned int>(tmp_b) << ' ';

        return tmp_oss.str();
    }

    [[nodiscard]] std::string to_hex_u32(const std::u32string& arg_u32)
    {
        std::ostringstream tmp_oss;
        tmp_oss << std::hex << std::setfill('0');

        for (char32_t tmp_cp : arg_u32)
            tmp_oss << "U+" << std::setw(4) << static_cast<unsigned int>(tmp_cp) << ' ';

        return tmp_oss.str();
    }

    [[nodiscard]] bool process_u32_bytes(Xor& arg_cipher, std::u32string& arg_u32)
    {
        if (arg_cipher.has_error())
            return false;

        if (arg_u32.empty())
            return true;

        const std::size_t tmp_byte_len = arg_u32.size() * sizeof(char32_t);
        std::string tmp_bytes(
            reinterpret_cast<const char*>(arg_u32.data()),
            tmp_byte_len
        );

        if (!arg_cipher.encrypt(tmp_bytes))
            return false;

        std::char_traits<char>::copy(
            reinterpret_cast<char*>(arg_u32.data()),
            tmp_bytes.data(),
            tmp_byte_len
        );

        return true;
    }

    template <typename LoggerT>
    void test_limits_and_move(LoggerT& arg_logger, CipherTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Cipher-XOR", "Sinir ve tasima (move) testleri baslatildi.");

        const Xor tmp_valid("XOR-Main", "gizli-anahtar-2026");
        record_case(arg_logger, arg_stats, "valid_cipher_init", !tmp_valid.has_error());

        const Xor tmp_empty_key("XOR-NoKey", "");
        record_case(arg_logger, arg_stats, "empty_key_rejected", tmp_empty_key.has_error() && !tmp_empty_key.has_key());

        const std::string tmp_over_key(max_len_key + 1, 'K');
        const Xor tmp_long_key("XOR-LongKey", tmp_over_key);
        record_case(arg_logger, arg_stats, "over_max_key_rejected", tmp_long_key.has_error() && !tmp_long_key.has_key());

        const std::string tmp_over_name(max_len_name + 1, 'N');
        const Xor tmp_long_name(tmp_over_name, "valid-key");
        record_case(arg_logger, arg_stats, "over_max_name_rejected", tmp_long_name.has_error() && !tmp_long_name.has_name());

        Xor tmp_src("XOR-MoveSrc", "tasinacak-anahtar-xyz");
        Xor tmp_dst(std::move(tmp_src));

        const bool tmp_move_ok =
            !tmp_dst.has_error() &&
            tmp_dst.get_key() == "tasinacak-anahtar-xyz" &&
            tmp_src.get_key().empty() &&
            tmp_src.has_error();

        record_case(arg_logger, arg_stats, "move_ctor_wipes_source_key", tmp_move_ok);
    }

    template <typename LoggerT>
    void test_utf8_emoji_and_log(LoggerT& arg_logger, CipherTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Cipher-XOR", "UTF-8 (Emoji dahil) sifreleme/cozme testi baslatildi.");

        Xor tmp_cipher("XOR-UTF8", "anahtar-emoji-2026");
        constexpr std::u8string_view tmp_u8_view =
            u8"Merhaba 🚀✨ Dünya! Emoji: 😎🔥🇹🇷 — şğüöçıİ";

        const std::string tmp_eski(
            reinterpret_cast<const char*>(tmp_u8_view.data()),
            tmp_u8_view.size()
        );

        std::string tmp_yeni = tmp_eski;
        const bool tmp_enc_ok = tmp_cipher.encrypt(tmp_yeni);

        std::string tmp_cozulmus = tmp_yeni;
        const bool tmp_dec_ok = tmp_cipher.decrypt(tmp_cozulmus);

        const bool tmp_ok = tmp_enc_ok && tmp_dec_ok && (tmp_yeni != tmp_eski) && (tmp_cozulmus == tmp_eski);

        arg_logger.write(level_t::Info, "UTF-8", std::format("Eski (Metin)   : {}", tmp_eski));
        arg_logger.write(level_t::Info, "UTF-8", std::format("Eski (Hex)     : {}", to_hex_bytes(tmp_eski)));
        arg_logger.write(level_t::Info, "UTF-8", std::format("Yeni (Sifreli) : {}", to_hex_bytes(tmp_yeni)));
        arg_logger.write(level_t::Info, "UTF-8", std::format("Cozulmus (Metin): {}", tmp_cozulmus));

        record_case(
            arg_logger,
            arg_stats,
            "utf8_emoji_roundtrip",
            tmp_ok,
            std::format("bytes={}", tmp_eski.size())
        );
    }

    template <typename LoggerT>
    void test_utf32_emoji_and_log(LoggerT& arg_logger, CipherTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Cipher-XOR", "UTF-32 sifreleme/cozme testi baslatildi.");

        Xor tmp_cipher("XOR-UTF32", "u32-gizli-anahtar-2026");

        const std::u32string tmp_eski_u32 = U"Selam 🚀🎉 — UTF-32 Kod Noktaları";
        std::u32string tmp_yeni_u32 = tmp_eski_u32;
        const bool tmp_enc_ok = process_u32_bytes(tmp_cipher, tmp_yeni_u32);

        std::u32string tmp_cozulmus_u32 = tmp_yeni_u32;
        const bool tmp_dec_ok = process_u32_bytes(tmp_cipher, tmp_cozulmus_u32);

        const bool tmp_ok =
            tmp_enc_ok &&
            tmp_dec_ok &&
            (tmp_yeni_u32 != tmp_eski_u32) &&
            (tmp_cozulmus_u32 == tmp_eski_u32);

        arg_logger.write(level_t::Info, "UTF-32", std::format("Eski (U32)     : {}", to_hex_u32(tmp_eski_u32)));
        arg_logger.write(level_t::Info, "UTF-32", std::format("Yeni (Sifreli) : {}", to_hex_u32(tmp_yeni_u32)));
        arg_logger.write(
            level_t::Info,
            "UTF-32",
            std::format("Cozulen Eslesme: {}", (tmp_cozulmus_u32 == tmp_eski_u32 ? "EVET" : "HAYIR"))
        );

        record_case(
            arg_logger,
            arg_stats,
            "utf32_emoji_roundtrip",
            tmp_ok,
            std::format("codepoints={}", tmp_eski_u32.size())
        );
    }

    template <typename LoggerT>
    void test_large_payload_and_log(LoggerT& arg_logger, CipherTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Cipher-XOR", "Buyuk veri (>65535 byte) testi baslatildi.");

        Xor tmp_cipher("XOR-Large", "uzun-veri-anahtari-12345");
        constexpr std::size_t tmp_size = 70000;

        const std::string tmp_eski(tmp_size, 'A');
        std::string tmp_yeni = tmp_eski;
        const bool tmp_enc_ok = tmp_cipher.encrypt(tmp_yeni);

        std::string tmp_cozulmus = tmp_yeni;
        const bool tmp_dec_ok = tmp_cipher.decrypt(tmp_cozulmus);

        const bool tmp_ok =
            tmp_enc_ok &&
            tmp_dec_ok &&
            (tmp_yeni.size() == tmp_size) &&
            (tmp_yeni != tmp_eski) &&
            (tmp_cozulmus == tmp_eski);

        record_case(
            arg_logger,
            arg_stats,
            "large_payload_70k_roundtrip",
            tmp_ok,
            std::format("size={}", tmp_size)
        );
    }

    template <typename LoggerT>
    void report_output_status(LoggerT& arg_logger, const std::string& arg_base_path)
    {
        const fs::path tmp_log_file = fs::path(arg_base_path + ".log");
        const bool tmp_exists = fs::exists(tmp_log_file);
        const std::uintmax_t tmp_file_size = tmp_exists ? fs::file_size(tmp_log_file) : 0;

        arg_logger.write(
            tmp_exists && tmp_file_size > 0 ? level_t::Succ : level_t::Warn,
            "Output-Status",
            std::format("Dosya={} | Var={} | Boyut={}B", tmp_log_file.string(), tmp_exists, tmp_file_size)
        );
        arg_logger.print();
    }
} // namespace test_cipher_xor_logger

int main()
{
    using namespace test_cipher_xor_logger;

    fs::create_directories("log");

    std::string tmp_os_name { core::charset::utf::to_lower(get_name_os()) };
    const std::string tmp_outname = std::format("log/cipher-xor-{}", tmp_os_name);
    Logger<ConsoleOut, FileOut> tmp_logger(tmp_outname);

    CipherTestStats tmp_stats {};
    test_limits_and_move(tmp_logger, tmp_stats);
    test_utf8_emoji_and_log(tmp_logger, tmp_stats);
    test_utf32_emoji_and_log(tmp_logger, tmp_stats);
    test_large_payload_and_log(tmp_logger, tmp_stats);

    tmp_logger.write(
        tmp_stats.failed == 0 ? level_t::Succ : level_t::Err,
        "Ozet",
        std::format("Basarili: {} | Hatali: {}", tmp_stats.passed, tmp_stats.failed)
    );

    tmp_logger.print();
    report_output_status(tmp_logger, tmp_outname);

    assert(tmp_stats.failed == 0);
    return 0;
}