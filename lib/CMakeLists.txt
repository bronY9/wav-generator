set(CMAKE_CXX_STANDARD 20)

add_library(itmoloops_lib ../bin/main.cpp)
target_include_directories(itmoloops_lib PUBLIC .)
