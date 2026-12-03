cmake_minimum_required(VERSION 3.14)
project(garud LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)
file(GLOB GARUD_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(garud ${GARUD_SOURCES})
target_include_directories(garud PRIVATE include)
target_link_libraries(garud PRIVATE Threads::Threads)
if(NOT MSVC)
  target_compile_options(garud PRIVATE -Wall -Wextra)
endif()
if(MINGW)
  # Ship a self-contained garud.exe: no libgcc, libstdc++ or libwinpthread DLLs needed on the user's machine.
  target_link_options(garud PRIVATE -static -static-libgcc -static-libstdc++)
endif()

enable_testing()
add_test(NAME garud_cases COMMAND sh ${CMAKE_SOURCE_DIR}/tests/run_tests.sh $<TARGET_FILE:garud>)