#!/bin/bash
# Build_and_Run.sh - Script build và chạy cho Linux
set -e

# Build project với CMake và Make
mkdir -p build
cd build
cmake ..
# Ép clangd tải lại cấu hình compile_commands.json vừa được CMake tạo ra
touch ../.clangd 2>/dev/null || true

make


# Chạy file thực thi nếu có
if [ -f MyCProject.elf ]; then
    echo "=== Running MyCProject.elf ==="
    # ./MyCProject.elf
else
    echo "Build thành công, nhưng không tìm thấy MyCProject.elf để chạy."
fi
