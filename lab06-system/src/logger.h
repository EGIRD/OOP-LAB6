#pragma once
#include <windows.h>
#include <string>
#include <fstream>

class Logger {
public:
    Logger(const std::wstring& logFilePath = L"");
    ~Logger();

    void Log(const std::wstring& operation, const std::wstring& target, const std::wstring& status, LONG errorCode = ERROR_SUCCESS);
    static std::wstring GetWin32ErrorMessage(LONG errorCode);

private:
    std::wofstream fileStream;
    bool fileEnabled;
    std::wstring GetCurrentTimestamp();
};