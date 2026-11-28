#include "logger.h"
#include <iostream>
#include <iomanip>
#include <sstream>

Logger::Logger(const std::wstring& logFilePath) : fileEnabled(false) {
    if (!logFilePath.empty()) {
        fileStream.open(logFilePath.c_str(), std::ios::out | std::ios::app);
        if (fileStream.is_open()) {
            fileEnabled = true;
        }
    }
}

Logger::~Logger() {
    if (fileStream.is_open()) {
        fileStream.close();
    }
}

std::wstring Logger::GetCurrentTimestamp() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    std::wostringstream oss;
    oss << L"["
        << std::setfill(L'0') << std::setw(2) << st.wHour << L":"
        << std::setfill(L'0') << std::setw(2) << st.wMinute << L":"
        << std::setfill(L'0') << std::setw(2) << st.wSecond << L"."
        << std::setfill(L'0') << std::setw(3) << st.wMilliseconds << L"]";
    return oss.str();
}

std::wstring Logger::GetWin32ErrorMessage(LONG errorCode) {
    if (errorCode == ERROR_SUCCESS) return L"Success";
    LPWSTR messageBuffer = nullptr;
    size_t size = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, errorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPWSTR)&messageBuffer, 0, NULL);

    std::wstring message = (size > 0 && messageBuffer) ? messageBuffer : L"Unknown error";
    if (messageBuffer) LocalFree(messageBuffer);

    while (!message.empty() && (message.back() == L'\r' || message.back() == L'\n')) {
        message.pop_back();
    }
    return message;
}

void Logger::Log(const std::wstring& operation, const std::wstring& target, const std::wstring& status, LONG errorCode) {
    std::wostringstream oss;
    oss << GetCurrentTimestamp() << L" " << operation;
    if (!target.empty()) {
        oss << L" obj=" << target;
    }
    oss << L" status=" << status;
    if (errorCode != ERROR_SUCCESS) {
        oss << L" err=" << errorCode << L" (\"" << GetWin32ErrorMessage(errorCode) << L"\")";
    }

    std::wstring line = oss.str();
    std::wcout << line << std::endl;
    if (fileEnabled) {
        fileStream << line << std::endl;
    }
}