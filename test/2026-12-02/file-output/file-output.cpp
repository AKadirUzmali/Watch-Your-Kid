// Abdulkadir U. - 2026/11/29
#include <format>
#include <iostream>
#include <string_view>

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

    template <typename LoggerType>
    void run_basic_flow(LoggerType& arg_logger)
    {
        arg_logger.write(level_t::Info, "Logger testi baslatildi.");
        arg_logger.write(level_t::Succ, "Modul", "dev.levels ve dev.output.file aktif.");
        arg_logger.write(level_t::Warn, "Donanim", "Hedef mimari 64-bit olarak kontrol edildi.");
        arg_logger.write(level_t::Err, "Simulasyon", "Ornek hata sayaci artiriliyor.");

        arg_logger.write("Bilgi Notu", "Bu satir duz metindir ve log dosyasina yazdirilacak.");
        arg_logger.write("Duz konsol satir mesaji.");
    }

    template <typename LoggerType>
    void run_summary(LoggerType& arg_logger)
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

    test_logger_console::run_basic_flow<Logger<ConsoleOut, FileOut>>(logger);
    test_logger_console::run_summary<Logger<ConsoleOut, FileOut>>(logger);

    return 0;
}