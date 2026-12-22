set(SVL_DLL_DIRS)
foreach(dll libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
    execute_process(
        COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=${dll}
        OUTPUT_VARIABLE path OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(IS_ABSOLUTE "${path}")
        get_filename_component(path "${path}" REALPATH)
        get_filename_component(dir "${path}" DIRECTORY)
        list(APPEND SVL_DLL_DIRS "${dir}" "${dir}/../bin")
    endif()
endforeach()
foreach(lib "${IIR1_LIBRARY}" "${FFTW_LIBRARY}" "${LSL_LIBRARY}")
    if(lib)
        get_filename_component(dir "${lib}" DIRECTORY)
        list(APPEND SVL_DLL_DIRS "${dir}" "${dir}/../bin")
    endif()
endforeach()
list(APPEND SVL_DLL_DIRS "${Qt5_DIR}/../../../bin")
list(REMOVE_DUPLICATES SVL_DLL_DIRS)

install(TARGETS SynapseVisionLab RUNTIME DESTINATION .)
install(FILES "${Qt5_DIR}/../../../plugins/platforms/qwindows.dll" DESTINATION platforms)
install(CODE "set(SVL_DLL_DIRS \"${SVL_DLL_DIRS}\")")
install(CODE "set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL objdump)")
install(CODE "set(CMAKE_GET_RUNTIME_DEPENDENCIES_COMMAND \"${CMAKE_OBJDUMP}\")")
install(CODE [[
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_PLATFORM windows+pe)
    set(root "${CMAKE_INSTALL_PREFIX}")
    file(GET_RUNTIME_DEPENDENCIES
        EXECUTABLES "${root}/SynapseVisionLab.exe"
        MODULES "${root}/platforms/qwindows.dll"
        DIRECTORIES ${SVL_DLL_DIRS}
        RESOLVED_DEPENDENCIES_VAR found
        UNRESOLVED_DEPENDENCIES_VAR missing
        CONFLICTING_DEPENDENCIES_PREFIX clash)
    foreach(name ${clash_FILENAMES})
        find_file(first_${name} ${name} PATHS ${SVL_DLL_DIRS} NO_DEFAULT_PATH)
        list(APPEND found "${first_${name}}")
    endforeach()
    file(INSTALL ${found} DESTINATION "${root}" FOLLOW_SYMLINK_CHAIN)
    set(system
        advapi32 bcrypt comctl32 comdlg32 crypt32 d2d1 d3d11 d3d9 dwmapi dwrite dxgi gdi32 imm32 iphlpapi kernel32
        mpr msvcrt netapi32 ntdll ole32 oleaut32 opengl32 rpcrt4 setupapi shell32 shlwapi user32 userenv usp10 uuid
        uxtheme version winmm winspool ws2_32 wtsapi32)
    foreach(dll ${missing})
        string(TOLOWER "${dll}" dll)
        string(REGEX REPLACE "\\.(dll|drv)$" "" name "${dll}")
        if(NOT name IN_LIST system AND NOT name MATCHES "^(api|ext)-ms-")
            message(WARNING "Not found, copy it by hand: ${dll}")
        endif()
    endforeach()
]])
