find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
find_path(SMB2_INCLUDE_DIR NAMES smb2/libsmb2.h REQUIRED)
find_library(SMB2_LIBRARY NAMES smb2 libsmb2 REQUIRED)

add_executable(minas_smb_probe probe.cpp)
minas_configure_target(minas_smb_probe)
target_include_directories(minas_smb_probe SYSTEM PRIVATE "${SMB2_INCLUDE_DIR}")
target_link_libraries(minas_smb_probe PRIVATE "${SMB2_LIBRARY}")

if(WIN32)
    target_compile_definitions(minas_smb_probe PRIVATE NOMINMAX)
    target_link_libraries(minas_smb_probe PRIVATE ws2_32)
endif()

foreach(scenario IN ITEMS stream empty scan_failure denied disconnect timeout cancel
                          early_eof mismatch)
    add_test(NAME smb.${scenario}
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/fixture.py"
                $<TARGET_FILE:minas_smb_probe> ${scenario})
    set_tests_properties(smb.${scenario} PROPERTIES TIMEOUT 30 LABELS smb)
endforeach()
