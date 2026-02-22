# Target system
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

# Specify the cross compiler
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)

# Qt host tools path (macOS version)
set(QT_HOST_PATH "/Users/simeonstamboliyski/Qt/5.15.2/clang_64" CACHE PATH "Qt host tools")

# Where to find the target environment
set(CMAKE_FIND_ROOT_PATH 
    /opt/homebrew/Cellar/mingw-w64/12.0.0/toolchain-x86_64
    /Users/simeonstamboliyski/Qt/5.15.2/mingw81_64
    /Users/simeonstamboliyski/dev/vcpkg/installed/x64-mingw-dynamic
    /Users/simeonstamboliyski/dev/fftw-windows
)

# Qt5 location (Windows version)
set(Qt5_DIR "/Users/simeonstamboliyski/Qt/5.15.2/mingw81_64/lib/cmake/Qt5" CACHE PATH "Qt5 installation")

# FFTW
set(FFTW_LIBRARY "/Users/simeonstamboliyski/dev/fftw-windows/libfftw3-3.dll")
set(FFTW_INCLUDE_DIR "/Users/simeonstamboliyski/dev/fftw-windows")

# Adjust search behavior
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)