add_library(EZ_SERIAL OBJECT)

target_sources(EZ_SERIAL
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/serial.c
)

target_include_directories(EZ_SERIAL
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)