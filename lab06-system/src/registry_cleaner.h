#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "logger.h"

struct ConfigRecord {
    std::wstring id;
    std::wstring value;
    std::wstring createdUtcStr;
    DWORD ttlDays;
    bool isExpired;
    bool isValid;
    std::wstring errorReason;
};

struct ExperimentMetrics {
    double scanTimeMs = 0.0;
    double deleteTimeMs = 0.0;
    size_t totalScanned = 0;
    size_t expiredCount = 0;
    size_t activeCount = 0;
    size_t deletedCount = 0;
    size_t errorCount = 0;
};

class RegistryCleaner {
public:
    RegistryCleaner(int studentId, const std::wstring& runId, Logger& logger);
    ~RegistryCleaner();

    bool ValidateSandboxPath() const;
    bool GenerateTestData(size_t count, DWORD defaultTtlDays, int expiredRatioPercent = 50);
    std::vector<ConfigRecord> AnalyzeRecords(ExperimentMetrics& metrics);
    void PrintChangePlan(const std::vector<ConfigRecord>& records) const;
    bool ExecuteCleanup(const std::vector<ConfigRecord>& records, ExperimentMetrics& metrics);
    bool CleanupRunKey();

    std::wstring GetBaseSubKey() const { return baseSubKey; }

private:
    int studentId;
    unsigned int seed;
    std::wstring runId;
    std::wstring baseSubKey;
    Logger& logger;

    bool ParseIsoUtcToFileTime(const std::wstring& utcStr, FILETIME& ftOut) const;
    std::wstring FileTimeToIsoUtc(const FILETIME& ft) const;
    FILETIME AddDaysToFileTime(const FILETIME& ft, int days) const;
    bool IsRecordExpired(const FILETIME& createdFt, DWORD ttlDays, const FILETIME& nowFt) const;
};