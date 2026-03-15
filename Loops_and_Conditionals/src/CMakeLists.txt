# Add yours files here.
set(SRC_LIST
        basics/numbers.h
        basics/numbers.cpp)

add_library(${PROJECT_NAME}_lib ${SRC_LIST})

if (MSVC)
    # warning level 4 and all warnings as errors
    target_compile_options(${PROJECT_NAME}_lib PRIVATE /W4 /WX)
else()
    # lots of warnings and all warnings as errors
    add_compile_options(${PROJECT_NAME}_lib PRIVATE -Wall -Wextra -pedantic -Werror)
endif()
