// Abdulkadir U. - 2026/11/29
// 2026-11-29 21:10: Yanlışıkla main branch'i ile paylaşılan dosyalar geri silindi, test branch'in de yer alıyor şuan da sadece
#include <format>
#include <iostream>
#include <string_view>

import dev.logger.levels;
import dev.logger.output;
import dev.logger.output.consoleout;
import dev.logger;

namespace test_logger_console
{
    using dev::logger::levels::level_t;
    using dev::logger::Logger;
    using dev::logger::output::consoleout::ConsoleOut;

    void run_basic_flow(Logger<ConsoleOut>& arg_logger)
    {
        arg_logger.write(level_t::Info, "Logger<ConsoleOut> testi baslatildi.");
        arg_logger.write(level_t::Succ, "Modul", "dev.levels ve dev.output.console aktif.");
        arg_logger.write(level_t::Warn, "Donanim", "Hedef mimari 64-bit olarak kontrol edildi.");
        arg_logger.write(level_t::Err, "Simulasyon", "Ornek hata sayaci artiriliyor.");

        arg_logger.write("Bilgi Notu", "Bu satir seviye sayacini artirmaz.");
        arg_logger.write("Duz konsol satir mesaji.");
    }

    void run_summary(Logger<ConsoleOut>& arg_logger)
    {
        arg_logger.write(level_t::Info, "Ozet tablosu yazdiriliyor...");
        arg_logger.print();
    }
}

int main()
{
    using test_logger_console::ConsoleOut;
    using test_logger_console::Logger;

    Logger<ConsoleOut> logger("console-test");

    test_logger_console::run_basic_flow(logger);
    test_logger_console::run_summary(logger);

    return 0;
}