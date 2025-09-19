cmake_minimum_required(VERSION 4.0)
project(redis_in_c__)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(Boost REQUIRED COMPONENTS system)
find_package(nlohmann_json REQUIRED)

add_executable(redis_in_c__ src/main.cpp
        include/common.h
        src/common.cpp
        include/config.h
        src/config.cpp
        include/commands.h
        include/type.h
        src/type.cpp
        src/commands.cpp
        include/redisstore.h
        src/redisstore.cpp
        include/RESPParser.h
        src/RESPParser.cpp
)

target_include_directories(redis_in_c__ PRIVATE include)
target_link_libraries(redis_in_c__ PRIVATE Boost::system)
target_link_libraries(redis_in_c__ PRIVATE ws2_32)