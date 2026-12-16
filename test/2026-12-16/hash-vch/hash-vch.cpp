// Abdulkadir U. - 2026/12/16
// Include
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>

// Import
import core.sys.hardware.os;
import core.charset.utf;
import core.hash;
import core.hash.vch;

import dev.logger.levels;
import dev.logger.output;
import dev.logger.output.consoleout;
import dev.logger.output.fileout;
import dev.logger;

namespace test_hash_vch_logger
{
    namespace fs = std::filesystem;

    using core::hash::Hash;
    using core::hash::vch::Vch;
    using core::sys::hardware::os::get_name_os;

    using dev::logger::Logger;
    using dev::logger::levels::level_t;
    using dev::logger::output::consoleout::ConsoleOut;
    using dev::logger::output::fileout::FileOut;

    struct HashTestStats
    {
        std::size_t passed = 0;
        std::size_t failed = 0;
    };

    // Farkli bir Hash alt sinifi (typeid kontrolu icin)
    class OtherHashDummy final : public Hash
    {
    public:
        bool clean() noexcept override { return true; }
        bool update(std::string_view) noexcept override { return true; }
        [[nodiscard]] bool compare(const Hash&) const noexcept override { return false; }
        [[nodiscard]] std::string_view get() const noexcept override { return "00000000000000000000000000000000"; }

    protected:
        void mix(std::uint32_t) noexcept override {}
    };

    template <typename LoggerT>
    void record_case(
        LoggerT& arg_logger,
        HashTestStats& arg_stats,
        std::string_view arg_name,
        bool arg_ok,
        std::string_view arg_detail = {}
    )
    {
        if (arg_ok)
        {
            ++arg_stats.passed;
            if (arg_detail.empty())
                arg_logger.write(level_t::Succ, "Hash-VCH", std::format("{}", arg_name));
            else
                arg_logger.write(level_t::Succ, "Hash-VCH", std::format("{} ({})", arg_name, arg_detail));
        }
        else
        {
            ++arg_stats.failed;
            if (arg_detail.empty())
                arg_logger.write(level_t::Err, "Hash-VCH", std::format("{}", arg_name));
            else
                arg_logger.write(level_t::Err, "Hash-VCH", std::format("{} -> {}", arg_name, arg_detail));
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

    [[nodiscard]] std::string to_hex_u32(std::u32string_view arg_u32)
    {
        std::ostringstream tmp_oss;
        tmp_oss << std::hex << std::setfill('0');

        for (char32_t tmp_cp : arg_u32)
            tmp_oss << "U+" << std::setw(4) << static_cast<unsigned int>(tmp_cp) << ' ';

        return tmp_oss.str();
    }

    [[nodiscard]] std::string u32_to_byte_string(std::u32string_view arg_u32)
    {
        std::string tmp_bytes;
        tmp_bytes.reserve(arg_u32.size() * sizeof(char32_t));

        for (char32_t tmp_cp : arg_u32)
        {
            const auto tmp_val = static_cast<std::uint32_t>(tmp_cp);
            tmp_bytes.push_back(static_cast<char>(tmp_val & 0xFFU));
            tmp_bytes.push_back(static_cast<char>((tmp_val >> 8) & 0xFFU));
            tmp_bytes.push_back(static_cast<char>((tmp_val >> 16) & 0xFFU));
            tmp_bytes.push_back(static_cast<char>((tmp_val >> 24) & 0xFFU));
        }

        return tmp_bytes;
    }

    template <typename LoggerT>
    void test_contract_and_compare(LoggerT& arg_logger, HashTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Hash-VCH", "Sozlesme ve karsilastirma testleri baslatildi.");

        Vch tmp_a;
        Vch tmp_b;

        const bool tmp_upd_a = tmp_a.update("WYK-CONTRACT-v1.0");
        const bool tmp_upd_b = tmp_b.update("WYK-CONTRACT-v1.0");

        const Hash& tmp_ref_a = tmp_a;
        const Hash& tmp_ref_b = tmp_b;

        record_case(
            arg_logger,
            arg_stats,
            "same_vch_equal",
            tmp_upd_a && tmp_upd_b && tmp_ref_a.compare(tmp_ref_b),
            std::format("hex={}", tmp_ref_a.get())
        );

        tmp_b.update("-v2");
        record_case(
            arg_logger,
            arg_stats,
            "updated_vch_differs",
            !tmp_ref_a.compare(tmp_ref_b),
            std::format("hex={}", tmp_ref_b.get())
        );

        OtherHashDummy tmp_other;
        const Hash& tmp_ref_other = tmp_other;
        record_case(
            arg_logger,
            arg_stats,
            "different_hash_subclass_rejected",
            !tmp_ref_a.compare(tmp_ref_other)
        );

        const bool tmp_empty_rejected = !tmp_a.update("");
        const bool tmp_cleaned = tmp_a.clean();
        Vch tmp_fresh;

        record_case(
            arg_logger,
            arg_stats,
            "empty_update_and_clean_reset",
            tmp_empty_rejected && tmp_cleaned && tmp_a.compare(tmp_fresh),
            std::format("hex={}", tmp_a.get())
        );
    }

    template <typename LoggerT>
    void test_utf32_emoji_and_log(LoggerT& arg_logger, HashTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Hash-VCH", "UTF-32 + Emoji testleri baslatildi.");

        const std::u32string tmp_u32_src = U"Sozlesme 🚀😎🔥 — Turkce: ğüşıöçĞÜŞİÖÇ";
        const std::string tmp_bytes_1 = u32_to_byte_string(tmp_u32_src);
        const std::string tmp_bytes_2 = u32_to_byte_string(tmp_u32_src);

        Vch tmp_vch_1;
        Vch tmp_vch_2;

        const bool tmp_ok_1 = tmp_vch_1.update(tmp_bytes_1);
        const bool tmp_ok_2 = tmp_vch_2.update(tmp_bytes_2);

        arg_logger.write(level_t::Info, "UTF-32", std::format("Kod noktasi sayisi : {}", tmp_u32_src.size()));
        arg_logger.write(level_t::Info, "UTF-32", std::format("Kod noktalari (Hex)  : {}", to_hex_u32(tmp_u32_src)));
        arg_logger.write(level_t::Info, "UTF-32", std::format("Ham byte (Hex)       : {}", to_hex_bytes(tmp_bytes_1)));
        arg_logger.write(level_t::Info, "UTF-32", std::format("VCH-1 Hex            : {}", tmp_vch_1.get()));

        record_case(
            arg_logger,
            arg_stats,
            "utf32_emoji_deterministic_match",
            tmp_ok_1 && tmp_ok_2 && tmp_vch_1.compare(tmp_vch_2),
            std::format("cp={}", tmp_u32_src.size())
        );

        std::u32string tmp_u32_mutated = tmp_u32_src;
        for (char32_t& tmp_ch : tmp_u32_mutated)
        {
            if (tmp_ch == U'🔥')
            {
                tmp_ch = U'🚀';
                break;
            }
        }

        Vch tmp_vch_mut;
        const std::string tmp_bytes_mut = u32_to_byte_string(tmp_u32_mutated);
        const bool tmp_ok_mut = tmp_vch_mut.update(tmp_bytes_mut);

        arg_logger.write(level_t::Info, "UTF-32", std::format("Degismis U32 (Hex)   : {}", to_hex_u32(tmp_u32_mutated)));
        arg_logger.write(level_t::Info, "UTF-32", std::format("VCH-Mut Hex          : {}", tmp_vch_mut.get()));

        record_case(
            arg_logger,
            arg_stats,
            "utf32_single_emoji_mutation_changes_hash",
            tmp_ok_mut && !tmp_vch_1.compare(tmp_vch_mut)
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
} // namespace test_hash_vch_logger

int main()
{
    using namespace test_hash_vch_logger;

    fs::create_directories("log");

    const std::string tmp_os_name { core::charset::utf::to_lower(get_name_os()) };
    const std::string tmp_outname = std::format("log/hash-vch-{}", tmp_os_name);
    Logger<ConsoleOut, FileOut> tmp_logger(tmp_outname);

    HashTestStats tmp_stats {};
    test_contract_and_compare(tmp_logger, tmp_stats);
    test_utf32_emoji_and_log(tmp_logger, tmp_stats);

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