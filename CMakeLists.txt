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
    src/EventTable/EventTable.cpp
    src/EpochDialog/EpochDialog.cpp
)

# Force moc to use macOS version
if(CMAKE_HOST_APPLE)
set_target_properties(SynapseVisionLab PROPERTIES
    AUTOMOC_EXECUTABLE "/Users/simeonstamboliyski/Qt/5.15.2/clang_64/bin/moc"
    AUTOUIC_EXECUTABLE "/Users/simeonstamboliyski/Qt/5.15.2/clang_64/bin/uic"
    AUTORCC_EXECUTABLE "/Users/simeonstamboliyski/Qt/5.15.2/clang_64/bin/rcc"
)
endif()

target_include_directories(SynapseVisionLab PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MainWindow
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Visualization
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DataModels
    ${CMAKE_CURRENT_SOURCE_DIR}/src/FileHandlers
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Utils
    ${CMAKE_CURRENT_SOURCE_DIR}/src/NotchPreviewDialog
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Core
)

# Add platform-specific include directories
if(APPLE)
    target_include_directories(SynapseVisionLab PRIVATE "/opt/homebrew/include")
endif()
if(WIN32 OR MINGW)
    target_include_directories(SynapseVisionLab PRIVATE ${FFTW_INCLUDE_DIR})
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
    # For Windows cross-compilation, use vcpkg
    find_path(IIR1_INCLUDE_DIR
        NAMES iir/Butterworth.h
        PATHS ${IIR1_INCLUDE_DIR}
              /Users/simeonstamboliyski/dev/vcpkg/installed/x64-mingw-dynamic/include
    )
    find_library(IIR1_LIBRARY
        NAMES iir iir1
        PATHS /Users/simeonstamboliyski/dev/vcpkg/installed/x64-mingw-dynamic/lib
    )
else()
    find_path(IIR1_INCLUDE_DIR NAMES iir/Butterworth.h)
    find_library(IIR1_LIBRARY NAMES iir iir1)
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

# Link everything
target_link_libraries(SynapseVisionLab
    Qt5::Widgets
    Qt5::Charts
    Qt5::PrintSupport
    Eigen3::Eigen
    ${IIR1_LIBRARY}
)

# Platform-specific libraries
if(APPLE)
    target_link_libraries(SynapseVisionLab "/opt/homebrew/lib/libfftw3.dylib")
elseif(WIN32 OR MINGW)
    target_link_libraries(SynapseVisionLab ${FFTW_LIBRARY})
else()
    target_link_libraries(SynapseVisionLab fftw3)
endif()

if(APPLE)
    set_target_properties(SynapseVisionLab PROPERTIES
        MACOSX_BUNDLE YES
        MACOSX_BUNDLE_GUI_IDENTIFIER com.synapsevisionlab.app
    )
endif()