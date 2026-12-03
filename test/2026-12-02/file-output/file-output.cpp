// Abdulkadir U. - 2026/11/29
#include <concepts>
#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <type_traits>

import core.sys.hardware.os;

import dev.logger.levels;
import dev.logger.output;
import dev.logger.output.consoleout;
import dev.logger.output.fileout;
import dev.logger;

namespace test_logger_console
{
    using dev::logger::levels::level_t;
    using dev::logger::Logger;
    using dev::logger::output::consoleout::ConsoleOut;
    using dev::logger::output::fileout::FileOut;

    template <typename T>
    struct is_logger : std::false_type {};

    template <typename... Out>
    struct is_logger<Logger<Out...>> : std::true_type {};

    template <typename T>
    concept LoggerLike = is_logger<std::remove_cvref_t<T>>::value;

    template <LoggerLike LoggerT>
    void run_basic_flow(LoggerT& arg_logger)
    {
        arg_logger.write(level_t::Info, "Logger testi baslatildi.");
        arg_logger.write(level_t::Succ, "Modul", "dev.levels ve dev.output.file aktif.");
        arg_logger.write(level_t::Warn, "Donanim", "Hedef mimari 64-bit olarak kontrol edildi.");
        arg_logger.write(level_t::Err, "Simulasyon", "Ornek hata sayaci artiriliyor.");

        arg_logger.write("Bilgi Notu", "Bu satir duz metindir ve log dosyasina yazdirilacak.");
        arg_logger.write("Duz konsol satir mesaji.");
    }

    template <LoggerLike LoggerT>
    void run_summary(LoggerT& arg_logger)
    {
        arg_logger.write(level_t::Info, "Ozet tablosu yazdiriliyor...");
        arg_logger.print();
    }
}

int main()
{
    using test_logger_console::ConsoleOut;
    using test_logger_console::FileOut;
    using test_logger_console::Logger;

    using core::sys::hardware::os::get_name_os;

    const std::string tmp_outname = "log/file-test-" + std::string(get_name_os());
    Logger<ConsoleOut, FileOut> logger(tmp_outname);

    test_logger_console::run_basic_flow(logger);
    test_logger_console::run_summary(logger);

    logger.stop<ConsoleOut>();
    std::string tmp_msg = "Logger<ConsoleOut> durduruldu? " + std::string(logger.is_stopped<ConsoleOut>() ? "Evet" : "Hayir");
    logger.write(test_logger_console::level_t::Info, tmp_msg);

    test_logger_console::run_basic_flow(logger);
    test_logger_console::run_summary(logger);

    logger.resume<ConsoleOut>();
    tmp_msg = "Logger<ConsoleOut> tekrar baslatildi? " + std::string(!logger.is_stopped<ConsoleOut>() ? "Evet" : "Hayir");
    logger.write(test_logger_console::level_t::Info, tmp_msg);

    logger.stop<FileOut>();
    tmp_msg = "Logger<FileOut> durduruldu? " + std::string(logger.is_stopped<FileOut>() ? "Evet" : "Hayir");
    logger.write(test_logger_console::level_t::Info, tmp_msg);

    test_logger_console::run_basic_flow(logger);
    test_logger_console::run_summary(logger);

    return 0;
}