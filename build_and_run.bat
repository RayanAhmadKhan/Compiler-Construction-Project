@echo off
setlocal
cd /d "%~dp0"

g++ -std=c++11 -Wall -Wextra -pedantic main.cpp -o parser.exe
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)

for %%I in (InputA InputB InputC) do (
    echo.
    echo === %%I.txt ===
    .\parser.exe %%I.txt
    if errorlevel 1 exit /b 1
    if not exist outputs\%%I mkdir outputs\%%I
    for %%F in (Token.txt TokenPos.txt Error.txt ParsingTable.txt ParseTrace.txt SyntaxErrors.txt ParseResult.txt ThreeAddressCode.txt BackpatchLog.txt TACResult.txt) do copy /Y %%F outputs\%%I\%%F >nul
)

echo.
echo === Sourcecode.txt (Input A) ===
.\parser.exe Sourcecode.txt
if errorlevel 1 exit /b 1

echo.
echo Outputs of the last run are in the project folder.
echo Outputs of every input are saved in outputs\InputA, outputs\InputB and outputs\InputC.
endlocal
