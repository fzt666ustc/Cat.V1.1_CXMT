cmake_minimum_required(VERSION 3.20)
project(Cat VERSION 1.17.5.0 LANGUAGES C CXX RC)

add_executable(Cat WIN32 src/main.cpp ../shared/photo-head.c resource.rc)
target_compile_features(Cat PRIVATE cxx_std_17 c_std_11)
target_compile_definitions(Cat PRIVATE UNICODE _UNICODE WINVER=0x0a00 _WIN32_WINNT=0x0a00)
if(MSVC)
    set_property(TARGET Cat PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
    target_compile_options(Cat PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/O1;/Gw;/Gy;/EHsc;/W3>")
    target_link_options(Cat PRIVATE /MANIFEST:NO /OPT:REF /OPT:ICF)
else()
    target_compile_options(Cat PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-Oz;-fno-exceptions;-fno-rtti;-ffunction-sections;-fdata-sections>")
    target_link_options(Cat PRIVATE -municode -Wl,--subsystem,windows -static -Wl,--gc-sections -s)
endif()
target_link_libraries(Cat PRIVATE user32 gdi32 gdiplus shell32 advapi32 wtsapi32 ole32 oleaut32 comctl32 uuid dwmapi imm32)

add_custom_command(TARGET Cat POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/../cat-v1-cxmt/assets/Interaction.tsv"
        "$<TARGET_FILE_DIR:Cat>/Interaction.tsv"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/../cat-v1-cxmt/assets/SkinWorkshop"
        "$<TARGET_FILE_DIR:Cat>/SkinWorkshop"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/../cat-v1-cxmt/assets/DogArt"
        "$<TARGET_FILE_DIR:Cat>/DogArt"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/../cat-v1-cxmt/assets/DogFetch"
        "$<TARGET_FILE_DIR:Cat>/DogFetch"
    VERBATIM)
