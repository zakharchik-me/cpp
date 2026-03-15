# Add yours files here.
set(SRC_LIST
        tutorial/message.h
        tutorial/message.cpp)

add_library(${PROJECT_NAME}_lib ${SRC_LIST})

add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_lib)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_LIST_DIR})

if (MSVC)
     # warning level 4 and all warnings as errors
     target_compile_options(${PROJECT_NAME} PRIVATE /W4 /WX)
else()
     # lots of warnings and all warnings as errors
     target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -pedantic -Werror)
endif()
