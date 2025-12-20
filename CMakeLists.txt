cmake_minimum_required(VERSION 3.10)

# Project Name
project(AirGapSystem)

# Specify the C++ Standard (C++17 is a good modern baseline)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 1. Find the OpenCV package
# "REQUIRED" means the build will fail immediately if OpenCV isn't found.
find_package(OpenCV REQUIRED)

# 2. Define your executable
# We are creating a program named "Receiver" from "src/receiver.cpp"
add_executable(Receiver src/receiver.cpp)

# 3. Link OpenCV to your executable
# This connects the OpenCV code to your code.
target_link_libraries(Receiver ${OpenCV_LIBS})

# Output status messages (helps with debugging)
message(STATUS "OpenCV library status:")
message(STATUS "    version: ${OpenCV_VERSION}")
message(STATUS "    libraries: ${OpenCV_LIBS}")
message(STATUS "    include path: ${OpenCV_INCLUDE_DIRS}")

# The Sender Executable
add_executable(Sender src/sender.cpp)
target_link_libraries(Sender ${OpenCV_LIBS})