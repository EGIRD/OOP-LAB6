# Лабораторная работа №6. Вариант 10: Очистка устаревших конфигурационных записей

## Назначение программы
Консольная утилита для Windows, выполняющая поиск, анализ и удаление устаревших конфигурационных записей в изолированной учебной области реестра Windows на основе времени создания (UTC) и срока действия (TTL).

## Используемые Windows API
- `RegCreateKeyExW`, `RegOpenKeyExW`, `RegCloseKey` — управление дескрипторами разделов реестра.
- `RegSetValueExW`, `RegQueryValueExW` — запись и чтение параметров (`REG_SZ`, `REG_DWORD`).
- `RegEnumKeyExW` — перечисление подразделов записей.
- `RegDeleteValueW`, `RegDeleteKeyExW`, `RegDeleteTreeW` — удаление устаревших параметров и разделов.
- `GetSystemTime`, `SystemTimeToFileTime`, `FileTimeToSystemTime`, `CompareFileTime` — работа со временем в формате UTC.
- `QueryPerformanceCounter`, `QueryPerformanceFrequency` — высокоточный замер времени выполнения.
- `FormatMessageW` — получение текстового описания кодов ошибок Win32.

## Требования и сборка
- ОС: Windows 10 / 11 (x64)
- Компилятор: MinGW-w64 (`g++` с поддержкой C++17) или MSVC.

Сборка через MinGW:
```bash
g++ -std=c++17 -O2 -Wall -municode src/main.cpp src/registry_cleaner.cpp src/logger.cpp -o reg_cleaner.exe -ladvapi32