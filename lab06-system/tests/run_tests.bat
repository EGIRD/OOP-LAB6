@echo off
chcp 65001 > nul

echo ========================================================
echo ТЕСТ 1: Штатный цикл (генерация - план - очистка)
echo ========================================================
..\reg_cleaner.exe --student 10 --run Test1 --mode full --count 10 --ttl 7 --yes

echo.
echo ========================================================
echo ТЕСТ 2: Ошибка - обращение к несуществующему разделу
echo ========================================================
..\reg_cleaner.exe --student 10 --run NonExistentRun --mode scan

echo.
echo ========================================================
echo ТЕСТ 3: Ошибка - некорректный тип данных (REG_SZ вместо REG_DWORD)
echo ========================================================
reg add "HKCU\Software\OSiSP\Lab06\Student_10\Run_BadType\Record_0001" /v Value /t REG_SZ /d "test_val" /f > nul
reg add "HKCU\Software\OSiSP\Lab06\Student_10\Run_BadType\Record_0001" /v CreatedUTC /t REG_SZ /d "2020-01-01T00:00:00Z" /f > nul
reg add "HKCU\Software\OSiSP\Lab06\Student_10\Run_BadType\Record_0001" /v TTL_Days /t REG_SZ /d "invalid_number" /f > nul
..\reg_cleaner.exe --student 10 --run BadType --mode clean --yes

echo.
echo ========================================================
echo ТЕСТ 4: Ошибка - поврежденный формат даты UTC
echo ========================================================
reg add "HKCU\Software\OSiSP\Lab06\Student_10\Run_BadDate\Record_0001" /v Value /t REG_SZ /d "test_val" /f > nul
reg add "HKCU\Software\OSiSP\Lab06\Student_10\Run_BadDate\Record_0001" /v CreatedUTC /t REG_SZ /d "2026/13/99_INVALID" /f > nul
reg add "HKCU\Software\OSiSP\Lab06\Student_10\Run_BadDate\Record_0001" /v TTL_Days /t REG_DWORD /d 5 /f > nul
..\reg_cleaner.exe --student 10 --run BadDate --mode clean --yes