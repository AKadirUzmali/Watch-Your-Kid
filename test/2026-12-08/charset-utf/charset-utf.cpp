// Abdulkadir U. - 2026/12/08

// Include
#include <concepts>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>

// Import
import core.sys.hardware.os;
import core.charset.utf;

import dev.logger.levels;
import dev.logger.output;
import dev.logger.output.consoleout;
import dev.logger.output.fileout;
import dev.logger;

// Namespace
namespace test_utf_logger
{
    using dev::logger::levels::level_t;
    using dev::logger::Logger;
    using dev::logger::output::consoleout::ConsoleOut;
    using dev::logger::output::fileout::FileOut;

    using namespace core::charset::utf;

    template <typename T>
    struct is_logger : std::false_type {};

    template <typename... Out>
    struct is_logger<Logger<Out...>> : std::true_type {};

    template <typename T>
    concept LoggerLike = is_logger<std::remove_cvref_t<T>>::value;

    struct UtfTestStats
    {
        std::size_t passed = 0;
        std::size_t failed = 0;
    };

    template <LoggerLike LoggerT>
    void check_case(
        LoggerT& arg_logger,
        UtfTestStats& arg_stats,
        std::string_view arg_name,
        bool arg_ok,
        std::string_view arg_detail = {}
    )
    {
        if (arg_ok)
        {
            ++arg_stats.passed;
            if (arg_detail.empty())
                arg_logger.write(level_t::Succ, "UTF-Test", std::format("{}", arg_name));
            else
                arg_logger.write(level_t::Succ, "UTF-Test", std::format("{} ({})", arg_name, arg_detail));
        }
        else
        {
            ++arg_stats.failed;
            if (arg_detail.empty())
                arg_logger.write(level_t::Err, "UTF-Test", std::format("{}", arg_name));
            else
                arg_logger.write(level_t::Err, "UTF-Test", std::format("{} -> {}", arg_name, arg_detail));
        }
    }

    template <LoggerLike LoggerT>
    void run_scalar_tests(LoggerT& arg_logger, UtfTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "UTF-Test", "is_valid_scalar kontrolleri baslatildi.");

        check_case(arg_logger, arg_stats, "scalar_ascii", is_valid_scalar(U'A'));
        check_case(arg_logger, arg_stats, "scalar_max_10ffff", is_valid_scalar(U'\U0010FFFF'));
        check_case(arg_logger, arg_stats, "scalar_surrogate_low", !is_valid_scalar(0xD800));
        check_case(arg_logger, arg_stats, "scalar_surrogate_high", !is_valid_scalar(0xDFFF));
        check_case(arg_logger, arg_stats, "scalar_over_max", !is_valid_scalar(0x110000));
    }

    template <LoggerLike LoggerT>
    void run_conversion_tests(LoggerT& arg_logger, UtfTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "UTF-Test", "to_utf8 ve to_utf32 kontrolleri baslatildi.");

        const std::u32string tmp_u32_src = U"Merhaba C++20 🚀";
        const std::string tmp_utf8 = to_utf8(tmp_u32_src);
        const std::u32string tmp_u32_back = to_utf32(tmp_utf8);

        check_case(
            arg_logger,
            arg_stats,
            "roundtrip_utf32_utf8_utf32",
            cmp_utf32(tmp_u32_src, tmp_u32_back),
            std::format("visible={}", to_visible(tmp_u32_back))
        );

        const std::u32string tmp_bad_u32 = {U'X', static_cast<char32_t>(0xD800), U'Y'};
        const std::string tmp_bad_utf8 = to_utf8(tmp_bad_u32);
        const std::u32string tmp_bad_back = to_utf32(tmp_bad_utf8);
        const std::u32string tmp_expected_fffd = {U'X', U'\uFFFD', U'Y'};

        check_case(
            arg_logger,
            arg_stats,
            "invalid_scalar_replaced_with_fffd",
            cmp_utf32(tmp_bad_back, tmp_expected_fffd),
            std::format("visible={}", to_visible(tmp_bad_back))
        );

        const std::string tmp_broken_utf8 = "OK\xC3!\xFF" "END";
        const std::u32string tmp_broken_u32 = to_utf32(tmp_broken_utf8);

        check_case(
            arg_logger,
            arg_stats,
            "broken_utf8_continues_safely",
            !tmp_broken_u32.empty() && tmp_broken_u32.front() == U'O' && tmp_broken_u32.back() == U'D',
            std::format("visible={}", to_visible(tmp_broken_u32))
        );
    }

    template <LoggerLike LoggerT>
    void run_case_and_compare_tests(LoggerT& arg_logger, UtfTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "UTF-Test", "to_lower, to_upper, to_visible ve cmp kontrolleri baslatildi.");

        check_case(
            arg_logger,
            arg_stats,
            "to_lower_string",
            cmp_utf8(to_lower("TeSt_01"), "test_01")
        );

        check_case(
            arg_logger,
            arg_stats,
            "to_upper_string",
            cmp_utf8(to_upper("TeSt_01"), "TEST_01")
        );

        check_case(
            arg_logger,
            arg_stats,
            "to_lower_u32",
            cmp_utf32(to_lower(U"TeSt_01"), U"test_01")
        );

        check_case(
            arg_logger,
            arg_stats,
            "to_upper_u32",
            cmp_utf32(to_upper(U"TeSt_01"), U"TEST_01")
        );

        const std::u32string tmp_ctrl = {U'A', static_cast<char32_t>(0x07), static_cast<char32_t>(0x1B), U'Z'};
        const std::string tmp_vis = to_visible(tmp_ctrl);

        check_case(
            arg_logger,
            arg_stats,
            "to_visible_control_chars",
            tmp_vis.starts_with("A\\x") && tmp_vis.ends_with("Z"),
            std::format("vis={}", tmp_vis)
        );

        check_case(arg_logger, arg_stats, "cmp_utf8_equal", cmp_utf8("abc", "abc"));
        check_case(arg_logger, arg_stats, "cmp_utf8_not_equal", !cmp_utf8("abc", "abd"));
        check_case(arg_logger, arg_stats, "cmp_utf32_equal", cmp_utf32(U"abc", U"abc"));
        check_case(arg_logger, arg_stats, "cmp_utf32_not_equal", !cmp_utf32(U"abc", U"abd"));
    }

    template <LoggerLike LoggerT>
    void run_all_utf_tests(LoggerT& arg_logger)
    {
        UtfTestStats tmp_stats{};

        run_scalar_tests(arg_logger, tmp_stats);
        run_conversion_tests(arg_logger, tmp_stats);
        run_case_and_compare_tests(arg_logger, tmp_stats);

        arg_logger.write(
            level_t::Info,
            "UTF-Ozet",
            std::format("Basarili: {} | Hatali: {}", tmp_stats.passed, tmp_stats.failed)
        );
        arg_logger.print();
    }
}

// Main
int main()
{
    using test_utf_logger::ConsoleOut;
    using test_utf_logger::FileOut;
    using test_utf_logger::Logger;
    using test_utf_logger::level_t;

    using core::sys::hardware::os::get_name_os;

    const std::string tmp_outname = "log/charset-utf-" + test_utf_logger::to_lower(get_name_os());
    Logger<ConsoleOut, FileOut> logger(tmp_outname);

    test_utf_logger::run_all_utf_tests(logger);

    return 0;
}