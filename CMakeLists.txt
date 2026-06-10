cmake_minimum_required(VERSION 3.20)
project(VolSurfaceBuilder CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Math library (reused from pricer) ─────────────────────────────
add_library(math_lib
    math/BlackScholes.cpp
    math/Greeks.cpp
)
target_include_directories(math_lib PUBLIC math/)

# ── Core surface library ───────────────────────────────────────────
add_library(surface_lib
    src/CSVParser.cpp
    src/IVSolver.cpp
    src/VolumeSurface.cpp
    src/CubicSpline.cpp
    src/Utils.cpp
)
target_include_directories(surface_lib PUBLIC src/)
target_link_libraries(surface_lib PUBLIC math_lib)

# ── Main executable ────────────────────────────────────────────────
add_executable(vol_surface src/main.cpp)
target_link_libraries(vol_surface PRIVATE surface_lib)

# ── Tests ─────────────────────────────────────────────────────────
enable_testing()
add_subdirectory(tests)