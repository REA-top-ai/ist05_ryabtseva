cmake_minimum_required(VERSION 3.28)
project(idx_lst LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(idx_lst_lib STATIC
    src/list.cpp
    src/index.cpp
)
target_include_directories(idx_lst_lib PUBLIC include)
set_target_properties(idx_lst_lib PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

add_executable(list_builder apps/list_builder.cpp)
add_executable(index_builder apps/index_builder.cpp)
add_executable(index_search apps/index_search.cpp)
add_executable(deduplicate_list apps/deduplicate_list.cpp)

foreach(app list_builder index_builder index_search deduplicate_list)
    target_link_libraries(${app} PRIVATE idx_lst_lib)
endforeach()
