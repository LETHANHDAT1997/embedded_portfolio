# Định nghĩa macro in ra thông tin hợp lệ hoặc thành công
macro(print_complete_message message)
        execute_process(COMMAND ${CMAKE_COMMAND} -E env CLICOLOR_FORCE=1
                                ${CMAKE_COMMAND} -E cmake_echo_color  --green --bold "${message}")
endmacro()

# Định nghĩa macro in ra thông tin thông thường
macro(print_infor_message message)
        execute_process(COMMAND ${CMAKE_COMMAND} -E env CLICOLOR_FORCE=1
                                ${CMAKE_COMMAND} -E cmake_echo_color --blue --bold "${message}")
endmacro()

# Định nghĩa macro in ra thông tin khi bị lỗi
macro(print_error_message message)
        execute_process(COMMAND ${CMAKE_COMMAND} -E env CLICOLOR_FORCE=1
                                ${CMAKE_COMMAND} -E cmake_echo_color --red --bold "${message}")
        message(FATAL_ERROR "Stop Build!!!")
endmacro()

# Định nghĩa macro in ra thông tin cảnh báo
macro(print_warning_message message)
        execute_process(COMMAND ${CMAKE_COMMAND} -E env CLICOLOR_FORCE=1
                                ${CMAKE_COMMAND} -E cmake_echo_color --yellow --bold "${message}")
endmacro()

# Định nghĩa hàm tạo file .bin từ file .elf sau khi build xong
function(add_bin_output TARGET_NAME)
  if(NOT CMAKE_OBJCOPY)
    message(FATAL_ERROR "arm-none-eabi-objcopy not found. Set CMAKE_OBJCOPY or ensure arm-none-eabi-objcopy is in PATH.")
  endif()

  # Generate a .bin next to the target's output file:
  #  $<TARGET_FILE_DIR:...>/$<TARGET_FILE_BASE_NAME:...>.bin
  add_custom_command(   TARGET ${TARGET_NAME} POST_BUILD
                        COMMAND ${CMAKE_OBJCOPY} -O binary
                                $<TARGET_FILE:${TARGET_NAME}>
                                $<TARGET_FILE_DIR:${TARGET_NAME}>/$<TARGET_FILE_BASE_NAME:${TARGET_NAME}>.bin
                        COMMENT "Generating $<TARGET_FILE_BASE_NAME:${TARGET_NAME}>.bin from ELF"
                    )
endfunction()

# Định nghĩa hàm tạo file .bin từ file .elf sau khi build xong
function(print_size_infor_of_target TARGET_NAME)
  if(NOT DEFINED CMAKE_SIZE OR CMAKE_SIZE STREQUAL "")
    find_program(CMAKE_SIZE arm-none-eabi-size)
  endif()

  if(NOT CMAKE_SIZE)
    message(FATAL_ERROR "arm-none-eabi-size not found. Set CMAKE_SIZE or ensure arm-none-eabi-size is in PATH.")
  endif()

  add_custom_command(
                        TARGET ${TARGET_NAME} POST_BUILD
                        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${TARGET_NAME}>
                        COMMENT "Printing size information for target ${TARGET_NAME}"
                    )
endfunction()