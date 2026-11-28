#include <windows.h>
#include <iostream>
#include <string>
#include <fcntl.h>
#include <io.h>
#include "logger.h"
#include "registry_cleaner.h"

void PrintUsage() {
    std::wcout << L"Использование:\n"
               << L"  reg_cleaner.exe --student <ID> --run <RUN_ID> --mode <gen|scan|clean|full> [опции]\n\n"
               << L"Опции:\n"
               << L"  --student <1..999>  Номер студента/варианта (обязательно)\n"
               << L"  --run <строка>      Идентификатор запуска (по умолчанию: Exp1)\n"
               << L"  --mode <режим>      gen   - сгенерировать тестовые записи\n"
               << L"                      scan  - только анализ и вывод плана изменений\n"
               << L"                      clean - анализ, план и удаление просроченных\n"
               << L"                      full  - очистка старого Run, генерация, анализ и удаление\n"
               << L"  --count <N>         Количество записей при генерации (по умолчанию: 100)\n"
               << L"  --ttl <дни>         Срок действия TTL в днях: 1, 7, 30 (по умолчанию: 7)\n"
               << L"  --yes               Подтвердить удаление без интерактивного запроса\n"
               << L"  --log <путь>        Путь к файлу журнала\n";
}

int wmain(int argc, wchar_t* argv[]) {
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stdin), _O_U16TEXT);

    int studentId = -1;
    std::wstring runId = L"Exp1";
    std::wstring mode = L"full";
    size_t count = 100;
    DWORD ttlDays = 7;
    bool autoConfirm = false;
    std::wstring logFile = L"";

    for (int i = 1; i < argc; ++i) {
        std::wstring arg = argv[i];
        if (arg == L"--student" && i + 1 < argc) studentId = std::stoi(argv[++i]);
        else if (arg == L"--run" && i + 1 < argc) runId = argv[++i];
        else if (arg == L"--mode" && i + 1 < argc) mode = argv[++i];
        else if (arg == L"--count" && i + 1 < argc) count = std::stoul(argv[++i]);
        else if (arg == L"--ttl" && i + 1 < argc) ttlDays = std::stoul(argv[++i]);
        else if (arg == L"--yes") autoConfirm = true;
        else if (arg == L"--log" && i + 1 < argc) logFile = argv[++i];
        else if (arg == L"--help" || arg == L"-h") {
            PrintUsage();
            return 0;
        }
    }

    if (studentId < 1 || studentId > 999) {
        std::wcerr << L"Ошибка: укажите корректный --student <ID> (например, --student 10).\n\n";
        PrintUsage();
        return 1;
    }

    Logger logger(logFile);
    RegistryCleaner cleaner(studentId, runId, logger);

    std::wcout << L"Рабочий раздел реестра: HKCU\\" << cleaner.GetBaseSubKey() << L"\n";

    if (mode == L"gen") {
        cleaner.GenerateTestData(count, ttlDays);
        return 0;
    }

    if (mode == L"full") {
        cleaner.CleanupRunKey();
        if (!cleaner.GenerateTestData(count, ttlDays)) return 1;
    }

    ExperimentMetrics metrics;
    auto records = cleaner.AnalyzeRecords(metrics);
    cleaner.PrintChangePlan(records);

    std::wcout << L"Итоги анализа: Всего=" << metrics.totalScanned
               << L", Просрочено=" << metrics.expiredCount
               << L", Действующих=" << metrics.activeCount
               << L", Ошибок=" << metrics.errorCount
               << L", Время анализа=" << metrics.scanTimeMs << L" мс\n";

    if (mode == L"scan") {
        return 0;
    }

    if (metrics.expiredCount == 0) {
        std::wcout << L"Просроченных записей не найдено. Удаление не требуется.\n";
        return 0;
    }

    if (!autoConfirm) {
        std::wcout << L"Подтвердите удаление " << metrics.expiredCount << L" просроченных записей (y/n): ";
        std::wstring answer;
        std::wcin >> answer;
        if (answer != L"y" && answer != L"Y" && answer != L"д" && answer != L"Д") {
            logger.Log(L"USER_ABORT", L"Cleanup cancelled by user", L"CANCELLED");
            return 0;
        }
    }

    cleaner.ExecuteCleanup(records, metrics);

    std::wcout << L"\n=== РЕЗУЛЬТАТЫ ВЫПОЛНЕНИЯ ===\n"
               << L"Удалено записей: " << metrics.deletedCount << L"\n"
               << L"Время сканирования (мс): " << metrics.scanTimeMs << L"\n"
               << L"Время удаления (мс): " << metrics.deleteTimeMs << L"\n"
               << L"Суммарное время (мс): " << (metrics.scanTimeMs + metrics.deleteTimeMs) << L"\n";

    return 0;
}