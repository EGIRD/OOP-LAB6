#include "registry_cleaner.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <random>
#include <cstdio>

RegistryCleaner::RegistryCleaner(int studentId, const std::wstring& runId, Logger& logger)
    : studentId(studentId), runId(runId), logger(logger) {
    // Формула из методички: SEED = 1000 + STUDENT_ID * 97
    seed = 1000 + static_cast<unsigned int>(studentId) * 97;
    baseSubKey = L"Software\\OSiSP\\Lab06\\Student_" + std::to_wstring(studentId) + L"\\Run_" + runId;
}

RegistryCleaner::~RegistryCleaner() {}

bool RegistryCleaner::ValidateSandboxPath() const {
    std::wstring requiredPrefix = L"Software\\OSiSP\\Lab06\\Student_";
    if (baseSubKey.find(requiredPrefix) != 0) {
        logger.Log(L"SECURITY_CHECK", baseSubKey, L"DENIED_OUTSIDE_SANDBOX", ERROR_ACCESS_DENIED);
        return false;
    }
    return true;
}

std::wstring RegistryCleaner::FileTimeToIsoUtc(const FILETIME& ft) const {
    SYSTEMTIME st;
    FileTimeToSystemTime(&ft, &st);
    wchar_t buf[32];
    swprintf_s(buf, L"%04d-%02d-%02dT%02d:%02d:%02dZ",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return std::wstring(buf);
}

bool RegistryCleaner::ParseIsoUtcToFileTime(const std::wstring& utcStr, FILETIME& ftOut) const {
    int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
    if (swscanf_s(utcStr.c_str(), L"%4d-%2d-%2dT%2d:%2d:%2dZ",
        &year, &month, &day, &hour, &minute, &second) != 6) {
        return false;
    }
    SYSTEMTIME st = {};
    st.wYear = static_cast<WORD>(year);
    st.wMonth = static_cast<WORD>(month);
    st.wDay = static_cast<WORD>(day);
    st.wHour = static_cast<WORD>(hour);
    st.wMinute = static_cast<WORD>(minute);
    st.wSecond = static_cast<WORD>(second);

    return SystemTimeToFileTime(&st, &ftOut) != FALSE;
}

FILETIME RegistryCleaner::AddDaysToFileTime(const FILETIME& ft, int days) const {
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;

    // 1 день = 86400 секунд * 10,000,000 (100-наносекундных интервалов)
    const LONGLONG ticksPerDay = 86400LL * 10000000LL;
    uli.QuadPart += static_cast<LONGLONG>(days) * ticksPerDay;

    FILETIME res;
    res.dwLowDateTime = uli.LowPart;
    res.dwHighDateTime = uli.HighPart;
    return res;
}

bool RegistryCleaner::IsRecordExpired(const FILETIME& createdFt, DWORD ttlDays, const FILETIME& nowFt) const {
    FILETIME expireFt = AddDaysToFileTime(createdFt, static_cast<int>(ttlDays));
    return CompareFileTime(&nowFt, &expireFt) > 0;
}

bool RegistryCleaner::GenerateTestData(size_t count, DWORD defaultTtlDays, int expiredRatioPercent) {
    if (!ValidateSandboxPath()) return false;

    HKEY hRunKey = nullptr;
    DWORD disposition = 0;
    LONG status = RegCreateKeyExW(
        HKEY_CURRENT_USER, baseSubKey.c_str(), 0, NULL,
        REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hRunKey, &disposition);

    if (status != ERROR_SUCCESS) {
        logger.Log(L"REG_CREATE_KEY", baseSubKey, L"ERROR", status);
        return false;
    }
    logger.Log(L"REG_CREATE_KEY", baseSubKey, L"OK");

    SYSTEMTIME nowSt;
    GetSystemTime(&nowSt);
    FILETIME nowFt;
    SystemTimeToFileTime(&nowSt, &nowFt);

    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> percentDist(1, 100);
    std::uniform_int_distribution<int> ageDaysDist(0, 45); // Разброс возраста записей от 0 до 45 дней

    for (size_t i = 0; i < count; ++i) {
        wchar_t recName[32];
        swprintf_s(recName, L"Record_%04zu", i + 1);

        HKEY hRecKey = nullptr;
        status = RegCreateKeyExW(
            hRunKey, recName, 0, NULL,
            REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hRecKey, NULL);

        if (status != ERROR_SUCCESS) {
            logger.Log(L"REG_CREATE_SUBKEY", recName, L"ERROR", status);
            continue;
        }

        // Генерируем дату создания в прошлом (от 0 до 45 дней назад)
        int ageDays = ageDaysDist(rng);
        FILETIME createdFt = AddDaysToFileTime(nowFt, -ageDays);
        std::wstring createdStr = FileTimeToIsoUtc(createdFt);
        std::wstring valStr = L"ConfigPayload_Seed" + std::to_wstring(seed) + L"_" + std::to_wstring(i + 1);

        status = RegSetValueExW(hRecKey, L"Value", 0, REG_SZ,
            reinterpret_cast<const BYTE*>(valStr.c_str()),
            static_cast<DWORD>((valStr.size() + 1) * sizeof(wchar_t)));
        if (status != ERROR_SUCCESS) logger.Log(L"REG_SET_VALUE", L"Value", L"ERROR", status);

        status = RegSetValueExW(hRecKey, L"CreatedUTC", 0, REG_SZ,
            reinterpret_cast<const BYTE*>(createdStr.c_str()),
            static_cast<DWORD>((createdStr.size() + 1) * sizeof(wchar_t)));
        if (status != ERROR_SUCCESS) logger.Log(L"REG_SET_VALUE", L"CreatedUTC", L"ERROR", status);

        status = RegSetValueExW(hRecKey, L"TTL_Days", 0, REG_DWORD,
            reinterpret_cast<const BYTE*>(&defaultTtlDays), sizeof(DWORD));
        if (status != ERROR_SUCCESS) logger.Log(L"REG_SET_VALUE", L"TTL_Days", L"ERROR", status);

        RegCloseKey(hRecKey);
    }

    RegCloseKey(hRunKey);
    logger.Log(L"GENERATE_DATA", L"count=" + std::to_wstring(count) + L" seed=" + std::to_wstring(seed), L"OK");
    return true;
}

std::vector<ConfigRecord> RegistryCleaner::AnalyzeRecords(ExperimentMetrics& metrics) {
    std::vector<ConfigRecord> records;
    if (!ValidateSandboxPath()) {
        metrics.errorCount++;
        return records;
    }

    LARGE_INTEGER freq, tStart, tEnd;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&tStart);

    HKEY hRunKey = nullptr;
    LONG status = RegOpenKeyExW(HKEY_CURRENT_USER, baseSubKey.c_str(), 0, KEY_READ, &hRunKey);
    if (status != ERROR_SUCCESS) {
        logger.Log(L"REG_OPEN_KEY", baseSubKey, L"ERROR", status);
        metrics.errorCount++;
        return records;
    }
    logger.Log(L"REG_OPEN_KEY", baseSubKey, L"OK");

    SYSTEMTIME nowSt;
    GetSystemTime(&nowSt);
    FILETIME nowFt;
    SystemTimeToFileTime(&nowSt, &nowFt);

    DWORD index = 0;
    wchar_t subKeyName[256];
    DWORD subKeyLen = 256;

    while (true) {
        subKeyLen = 256;
        status = RegEnumKeyExW(hRunKey, index, subKeyName, &subKeyLen, NULL, NULL, NULL, NULL);
        if (status == ERROR_NO_MORE_ITEMS) break;
        if (status != ERROR_SUCCESS) {
            logger.Log(L"REG_ENUM_KEY", baseSubKey, L"ERROR", status);
            metrics.errorCount++;
            break;
        }
        index++;

        ConfigRecord rec;
        rec.id = subKeyName;
        rec.isValid = true;
        rec.isExpired = false;
        rec.ttlDays = 0;

        HKEY hRecKey = nullptr;
        LONG openSubStatus = RegOpenKeyExW(hRunKey, subKeyName, 0, KEY_READ, &hRecKey);
        if (openSubStatus != ERROR_SUCCESS) {
            logger.Log(L"REG_OPEN_SUBKEY", rec.id, L"ERROR", openSubStatus);
            rec.isValid = false;
            rec.errorReason = L"Cannot open subkey";
            metrics.errorCount++;
            records.push_back(rec);
            continue;
        }

        // Чтение Value (REG_SZ)
        DWORD type = 0;
        wchar_t valBuf[512] = {};
        DWORD valSize = sizeof(valBuf);
        LONG qValStatus = RegQueryValueExW(hRecKey, L"Value", NULL, &type, reinterpret_cast<BYTE*>(valBuf), &valSize);
        if (qValStatus != ERROR_SUCCESS || type != REG_SZ) {
            logger.Log(L"REG_QUERY_VALUE", rec.id + L"\\Value", L"ERROR", qValStatus != ERROR_SUCCESS ? qValStatus : ERROR_INVALID_DATATYPE);
            rec.isValid = false;
            rec.errorReason = L"Invalid or missing Value";
            metrics.errorCount++;
        } else {
            rec.value = valBuf;
        }

        // Чтение CreatedUTC (REG_SZ)
        wchar_t dateBuf[128] = {};
        DWORD dateSize = sizeof(dateBuf);
        LONG qDateStatus = RegQueryValueExW(hRecKey, L"CreatedUTC", NULL, &type, reinterpret_cast<BYTE*>(dateBuf), &dateSize);
        if (qDateStatus != ERROR_SUCCESS || type != REG_SZ) {
            logger.Log(L"REG_QUERY_VALUE", rec.id + L"\\CreatedUTC", L"ERROR", qDateStatus != ERROR_SUCCESS ? qDateStatus : ERROR_INVALID_DATATYPE);
            rec.isValid = false;
            rec.errorReason = L"Invalid or missing CreatedUTC";
            metrics.errorCount++;
        } else {
            rec.createdUtcStr = dateBuf;
        }

        // Чтение TTL_Days (REG_DWORD)
        DWORD ttlVal = 0;
        DWORD ttlSize = sizeof(DWORD);
        LONG qTtlStatus = RegQueryValueExW(hRecKey, L"TTL_Days", NULL, &type, reinterpret_cast<BYTE*>(&ttlVal), &ttlSize);
        if (qTtlStatus != ERROR_SUCCESS || type != REG_DWORD) {
            logger.Log(L"REG_QUERY_VALUE", rec.id + L"\\TTL_Days", L"ERROR", qTtlStatus != ERROR_SUCCESS ? qTtlStatus : ERROR_INVALID_DATATYPE);
            rec.isValid = false;
            rec.errorReason = L"Invalid or missing TTL_Days";
            metrics.errorCount++;
        } else {
            rec.ttlDays = ttlVal;
        }

        RegCloseKey(hRecKey);

        if (rec.isValid) {
            FILETIME createdFt;
            if (!ParseIsoUtcToFileTime(rec.createdUtcStr, createdFt)) {
                rec.isValid = false;
                rec.errorReason = L"Malformed UTC timestamp";
                logger.Log(L"PARSE_UTC", rec.id + L" (" + rec.createdUtcStr + L")", L"ERROR", ERROR_BAD_FORMAT);
                metrics.errorCount++;
            } else {
                rec.isExpired = IsRecordExpired(createdFt, rec.ttlDays, nowFt);
                if (rec.isExpired) metrics.expiredCount++;
                else metrics.activeCount++;
            }
        }

        records.push_back(rec);
    }

    RegCloseKey(hRunKey);
    QueryPerformanceCounter(&tEnd);
    metrics.totalScanned = records.size();
    metrics.scanTimeMs = static_cast<double>(tEnd.QuadPart - tStart.QuadPart) * 1000.0 / freq.QuadPart;

    logger.Log(L"ANALYZE_COMPLETE", L"total=" + std::to_wstring(metrics.totalScanned) +
        L" expired=" + std::to_wstring(metrics.expiredCount), L"OK");
    return records;
}

void RegistryCleaner::PrintChangePlan(const std::vector<ConfigRecord>& records) const {
    std::wcout << L"\n=== ПРЕДВАРИТЕЛЬНЫЙ ПЛАН ИЗМЕНЕНИЙ ===" << std::endl;
    std::wcout << std::left << std::setw(14) << L"ID записи"
               << std::setw(24) << L"Создана (UTC)"
               << std::setw(10) << L"TTL (дн)"
               << std::setw(16) << L"Действие"
               << L"Значение / Примечание" << std::endl;
    std::wcout << std::wstring(85, L'-') << std::endl;

    size_t shown = 0;
    for (const auto& rec : records) {
        if (shown >= 20 && records.size() > 25) {
            std::wcout << L"... и еще " << (records.size() - shown) << L" записей ..." << std::endl;
            break;
        }
        std::wstring action = !rec.isValid ? L"[ОШИБКА]" : (rec.isExpired ? L"[УДАЛИТЬ]" : L"[ОСТАВИТЬ]");
        std::wstring info = !rec.isValid ? rec.errorReason : rec.value;

        std::wcout << std::left << std::setw(14) << rec.id
                   << std::setw(24) << (rec.createdUtcStr.empty() ? L"N/A" : rec.createdUtcStr)
                   << std::setw(10) << rec.ttlDays
                   << std::setw(16) << action
                   << info << std::endl;
        shown++;
    }
    std::wcout << std::wstring(85, L'-') << L"\n" << std::endl;
}

bool RegistryCleaner::ExecuteCleanup(const std::vector<ConfigRecord>& records, ExperimentMetrics& metrics) {
    if (!ValidateSandboxPath()) return false;

    LARGE_INTEGER freq, tStart, tEnd;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&tStart);

    HKEY hRunKey = nullptr;
    LONG status = RegOpenKeyExW(HKEY_CURRENT_USER, baseSubKey.c_str(), 0, KEY_READ | KEY_WRITE, &hRunKey);
    if (status != ERROR_SUCCESS) {
        logger.Log(L"REG_OPEN_FOR_DELETE", baseSubKey, L"ERROR", status);
        metrics.errorCount++;
        return false;
    }

    for (const auto& rec : records) {
        if (!rec.isValid || !rec.isExpired) continue;

        HKEY hRecKey = nullptr;
        status = RegOpenKeyExW(hRunKey, rec.id.c_str(), 0, KEY_SET_VALUE | DELETE, &hRecKey);
        if (status != ERROR_SUCCESS) {
            logger.Log(L"REG_OPEN_SUBKEY_DEL", rec.id, L"ERROR", status);
            metrics.errorCount++;
            continue;
        }

        const wchar_t* valueNames[] = { L"Value", L"CreatedUTC", L"TTL_Days" };
        for (const wchar_t* valName : valueNames) {
            LONG delValStatus = RegDeleteValueW(hRecKey, valName);
            if (delValStatus != ERROR_SUCCESS && delValStatus != ERROR_FILE_NOT_FOUND) {
                logger.Log(L"REG_DELETE_VALUE", rec.id + L"\\" + valName, L"ERROR", delValStatus);
                metrics.errorCount++;
            }
        }
        RegCloseKey(hRecKey);

        LONG delKeyStatus = RegDeleteKeyExW(hRunKey, rec.id.c_str(), KEY_WOW64_64KEY, 0);
        if (delKeyStatus != ERROR_SUCCESS) {
            logger.Log(L"REG_DELETE_KEY", rec.id, L"ERROR", delKeyStatus);
            metrics.errorCount++;
        } else {
            metrics.deletedCount++;
        }
    }

    RegCloseKey(hRunKey);
    QueryPerformanceCounter(&tEnd);
    metrics.deleteTimeMs = static_cast<double>(tEnd.QuadPart - tStart.QuadPart) * 1000.0 / freq.QuadPart;

    logger.Log(L"CLEANUP_COMPLETE", L"deleted=" + std::to_wstring(metrics.deletedCount) +
        L" time_ms=" + std::to_wstring(metrics.deleteTimeMs), L"OK");
    return true;
}

bool RegistryCleaner::CleanupRunKey() {
    if (!ValidateSandboxPath()) return false;
    LONG status = RegDeleteTreeW(HKEY_CURRENT_USER, baseSubKey.c_str());
    if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND) {
        logger.Log(L"REG_DELETE_TREE", baseSubKey, L"ERROR", status);
        return false;
    }
    logger.Log(L"REG_DELETE_TREE", baseSubKey, L"OK");
    return true;
}