cmake_minimum_required(VERSION 3.15)
project(PastureSim VERSION 1.0 LANGUAGES CXX)

# Use C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Find Python and pybind11
find_package(Python REQUIRED COMPONENTS Interpreter Development)

execute_process(
    COMMAND "${Python_EXECUTABLE}" -m pybind11 --cmakedir
    OUTPUT_VARIABLE pybind11_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
find_package(pybind11 REQUIRED)

# 2. Define the module
pybind11_add_module(pasture_engine 
    pasture.cpp 
    bindings.cpp 
    pasture.h
)

# 3. Apply Windows-specific "Static" fixes only to our target
if(WIN32)
    target_link_options(pasture_engine PRIVATE 
        -static-libgcc 
        -static-libstdc++ 
        -static
    )
    
    # This removes the "lib" prefix and the long version string (e.g. .cp313-win_amd64)
    # making it much easier to import in Python
    set_target_properties(pasture_engine PROPERTIES 
        PREFIX "" 
        SUFFIX ".pyd"
    )
endif()