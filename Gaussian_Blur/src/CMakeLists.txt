if (MSVC)
    # warning level 4 and all warnings as errors
    add_compile_options(/W4 /WX)
else()
    # lots of warnings and all warnings as errors
    add_compile_options(-Wall -Wextra -pedantic -Werror)
endif()

# Add yours files here.
set(SRC_LIST
    blur/main.cpp
        blur/blur.h
        blur/blur.cpp)

add_executable(${PROJECT_NAME} ${SRC_LIST})
