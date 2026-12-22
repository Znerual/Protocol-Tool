cmake_minimum_required(VERSION 3.20)
project(ProtocolTool CXX)

# Linux build. On Windows, use ProtocollTool.sln.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Boost REQUIRED)
find_package(Threads REQUIRED)
find_library(READLINE_LIBRARY readline REQUIRED)
find_path(TABULATE_INCLUDE_DIR tabulate/table.hpp REQUIRED
          DOC "Include folder of https://github.com/p-ranav/tabulate")

set(SRC ${CMAKE_SOURCE_DIR}/ProtocollTool)
add_library(protocol_tool_core STATIC
  ${SRC}/autocomplete.cpp ${SRC}/commands.cpp ${SRC}/Config.cpp ${SRC}/conversions.cpp
  ${SRC}/file_manager.cpp ${SRC}/log.cpp ${SRC}/task.cpp ${SRC}/trietree.cpp ${SRC}/utils.cpp)
target_include_directories(protocol_tool_core PUBLIC ${TABULATE_INCLUDE_DIR} ${Boost_INCLUDE_DIRS})
target_link_libraries(protocol_tool_core PUBLIC ${READLINE_LIBRARY} Threads::Threads)

add_executable(protocol-tool ${SRC}/ProtocollTool.cpp)
target_link_libraries(protocol-tool PRIVATE protocol_tool_core)

set(DATA_DIR /opt/protocol-tool)
install(TARGETS protocol-tool RUNTIME DESTINATION bin)
install(FILES ${SRC}/para.conf ${SRC}/cmd.dat ${SRC}/cmd_names.dat ${SRC}/cmd_help.dat
        DESTINATION ${DATA_DIR})

find_package(GTest)
if(GTest_FOUND)
  enable_testing()
  include(GoogleTest)
  add_executable(protocol-tool-tests
    ProtocollToolTests/test.cpp ProtocollToolTests/test_linux.cpp)
  target_compile_definitions(protocol-tool-tests PRIVATE PROTOCOL_TOOL_DATA_DIR="${SRC}")
  target_link_libraries(protocol-tool-tests PRIVATE protocol_tool_core GTest::gtest_main)
  gtest_discover_tests(protocol-tool-tests)
endif()
