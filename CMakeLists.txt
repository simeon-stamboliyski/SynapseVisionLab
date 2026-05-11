cmake_minimum_required(VERSION 3.16)
project(SynapseVisionLab)

# macOS-specific setup (only on Apple)
if(APPLE)
    # Force Qt 5 paths
    set(CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt@5" ${CMAKE_PREFIX_PATH})
    include_directories(BEFORE "/opt/homebrew/opt/qt@5/include")
    link_directories(BEFORE "/opt/homebrew/opt/qt@5/lib")
    
    # Hide Qt 6
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -idirafter /opt/homebrew/include")
endif()

# Windows-specific setup
# Windows-specific setup
if(WIN32)
    list(APPEND CMAKE_PREFIX_PATH
        "C:/Qt/5.15.2/mingw81_64"
        "C:/vcpkg/installed/x64-mingw-static"
    )
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets Charts PrintSupport)

add_executable(SynapseVisionLab
    src/main.cpp
    src/MainWindow/MainWindow.cpp
    src/Visualization/EEGChartView.cpp
    src/Visualization/qcustomplot.cpp
    src/DataModels/EEGData.cpp
    src/FileHandlers/EEGFileHandler.cpp
    src/NotchPreviewDialog/NotchPreviewDialog.cpp 
)

# Force moc to use macOS version
# set_target_properties(SynapseVisionLab PROPERTIES
#     AUTOMOC_EXECUTABLE "/Users/simeonstamboliyski/Qt/5.15.2/clang_64/bin/moc"
#     AUTOUIC_EXECUTABLE "/Users/simeonstamboliyski/Qt/5.15.2/clang_64/bin/uic"
#     AUTORCC_EXECUTABLE "/Users/simeonstamboliyski/Qt/5.15.2/clang_64/bin/rcc"
# )

target_include_directories(SynapseVisionLab PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MainWindow
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Visualization
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DataModels
    ${CMAKE_CURRENT_SOURCE_DIR}/src/FileHandlers
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Utils
    ${CMAKE_CURRENT_SOURCE_DIR}/src/NotchPreviewDialog
)

# Add platform-specific include directories
if(APPLE)
    target_include_directories(SynapseVisionLab PRIVATE "/opt/homebrew/include")
endif()

# IIR1 - platform specific handling
if(APPLE)
    find_path(IIR1_INCLUDE_DIR
        NAMES iir/Butterworth.h
        PATHS /opt/homebrew/include /usr/local/include
    )
    find_library(IIR1_LIBRARY
        NAMES iir iir1
        PATHS /opt/homebrew/lib /usr/local/lib
    )
elseif(WIN32 OR MINGW)
    # For Windows compilation, use vcpkg
    find_path(IIR1_INCLUDE_DIR
        NAMES iir/Butterworth.h
        PATHS C:/vcpkg/installed/x64-mingw-static/include
    )
    find_library(IIR1_LIBRARY
        NAMES iir_static libiir_static
        PATHS C:/vcpkg/installed/x64-mingw-static/lib
    )
endif()

if(IIR1_INCLUDE_DIR)
    message(STATUS "Found IIR1 headers: ${IIR1_INCLUDE_DIR}")
    target_include_directories(SynapseVisionLab PRIVATE ${IIR1_INCLUDE_DIR})
    if(IIR1_LIBRARY)
        target_link_libraries(SynapseVisionLab ${IIR1_LIBRARY})
    endif()
else()
    message(WARNING "IIR1 not found - bandpass filter will be disabled")
endif()

# Find Eigen3
find_package(Eigen3 REQUIRED)
# FFTW
find_path(FFTW_INCLUDE_DIR
    NAMES fftw3.h
    PATHS C:/vcpkg/installed/x64-mingw-static/include
)

find_library(FFTW_LIBRARY
    NAMES fftw3 libfftw3
    PATHS C:/vcpkg/installed/x64-mingw-static/lib
)

message(STATUS "FFTW include dir: ${FFTW_INCLUDE_DIR}")
message(STATUS "FFTW library: ${FFTW_LIBRARY}")

target_include_directories(SynapseVisionLab PRIVATE ${FFTW_INCLUDE_DIR})

# Link everything
target_link_libraries(SynapseVisionLab
    Qt5::Widgets
    Qt5::Charts
    Qt5::PrintSupport
    Eigen3::Eigen
    ${IIR1_LIBRARY}
    ${FFTW_LIBRARY}
)
