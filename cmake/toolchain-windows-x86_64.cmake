# Target system
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

# Specify the cross compiler
set(CMAKE_C_COMPILER C:/Qt/Tools/mingw810_64/bin/gcc.exe)
set(CMAKE_CXX_COMPILER C:/Qt/Tools/mingw810_64/bin/g++.exe)
set(CMAKE_RC_COMPILER C:/Qt/Tools/mingw810_64/bin/windres.exe)

# Qt host tools path (macOS version)
set(QT_HOST_PATH "C:/Qt/5.15.2/mingw81_64" CACHE PATH "Qt host tools")

# Where to find the target environment
set(CMAKE_FIND_ROOT_PATH 
    C:/Qt/5.15.2/mingw81_64
)

# Qt5 location (Windows version)
set(Qt5_DIR "C:/Qt/5.15.2/mingw81_64/lib/cmake/Qt5" CACHE PATH "Qt5 installation")

# FFTW
set(FFTW_LIBRARY "")
set(FFTW_INCLUDE_DIR "")

# Adjust search behavior
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)