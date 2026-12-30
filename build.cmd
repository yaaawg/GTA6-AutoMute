@echo off
cl /nologo /O2 /MT /EHsc /W4 /LD AutoMute.cpp ole32.lib user32.lib || exit /b 1
if /I "%1"=="test" (
 cl /nologo /O2 /MT /EHsc /DTEST AutoMute.cpp ole32.lib user32.lib /Fe:CheckAudio.exe || exit /b 1
 CheckAudio.exe
)
