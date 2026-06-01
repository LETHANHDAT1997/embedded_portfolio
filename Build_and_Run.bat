@echo off

:: Chạy CMake để cấu hình dự án
cmake -S . -B ./build -G "MinGW Makefiles"
if %errorlevel% neq 0 exit /b %errorlevel%
@REM cmake -S . -B ./build -G "Ninja"

:: Ép clangd tải lại cấu hình compile_commands.json vừa được CMake tạo ra
copy /b .clangd +,, >nul 2>&1


:: Build chương trình bằng make hoặc cmake --build .
mingw32-make -C build
if %errorlevel% neq 0 exit /b %errorlevel%
@REM ninja -C build

:: Chạy chương trình sau khi đã biên dịch xong
@REM .\build\MyCppProject.exe

:: Pause chương trình lại, chờ đến khi người dùng nhấn phím để thoát chương trình (Đã comment để dùng được qua tool)
@REM pause

:: Chạy chương trình trên terminal bằng câu lệnh .\Build_and_run.bat
