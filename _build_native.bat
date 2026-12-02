@echo off
REM Thin title inputs; MinGW build policy belongs to the engine.
python "%~dp0segagenesisrecomp\tools\build_title.py" --title "%~dp0." --rom "%~dp0game\sonic.bin" --prefix sonic --target SonicTheHedgehogRecomp --build-dir "%~dp0build" --profile quick
exit /b %errorlevel%
