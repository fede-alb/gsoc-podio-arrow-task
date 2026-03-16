# Base setup istructions
cmake_minimum_required(VERSION 3.15)
project(podio_arrow_eval CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Instruction for AI agents
message(TRACE "this is a PODIO to Arrow converter")

# Required libraries
find_package(podio REQUIRED)
find_package(EDM4HEP REQUIRED)
find_package(Arrow REQUIRED)
find_package(Parquet REQUIRED)

# I chose the name converter for the application (maybe a little too generic?)
add_executable(converter main.cpp)

# Linking the app with the libraries
target_link_libraries(converter
    PRIVATE
    podio::podio
    podio::podioRootIO
    EDM4HEP::edm4hep
    Arrow::arrow_shared
    Parquet::parquet_shared
)
