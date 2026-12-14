# отдельная сборка сохраняет флаги и c++-стандарт upstream вне qt-приложения.
include(ExternalProject)
set(AURORA_LLAMA_EXECUTABLE "" CACHE FILEPATH "Prebuilt pinned llama-server for the target architecture")
set(AURORA_LLAMA_ARCHIVE "" CACHE FILEPATH "Offline source archive with the pinned SHA-256")
set(_llama_revision b1b770d90d94cad9e9ea5b993bdbc383a522fb28)
set(_llama_hash ae8556670b17c25931cd39eb7c95617650eaf6091bbcff206750583ddde1acb4)
if(AURORA_LLAMA_EXECUTABLE)
    if(NOT EXISTS "${AURORA_LLAMA_EXECUTABLE}")
        message(FATAL_ERROR "AURORA_LLAMA_EXECUTABLE does not exist")
    endif()
    set(_llama_binary "${AURORA_LLAMA_EXECUTABLE}")
else()
    set(_llama_url "https://codeload.github.com/ggml-org/llama.cpp/tar.gz/${_llama_revision}")
    if(AURORA_LLAMA_ARCHIVE)
        set(_llama_url "${AURORA_LLAMA_ARCHIVE}")
    endif()
    set(_llama_cmake_args)
    if(CMAKE_TOOLCHAIN_FILE)
        list(APPEND _llama_cmake_args "-DCMAKE_TOOLCHAIN_FILE:FILEPATH=${CMAKE_TOOLCHAIN_FILE}")
    endif()
    if(CMAKE_AR)
        list(APPEND _llama_cmake_args "-DCMAKE_AR:FILEPATH=${CMAKE_AR}")
    endif()
    if(CMAKE_RANLIB)
        list(APPEND _llama_cmake_args "-DCMAKE_RANLIB:FILEPATH=${CMAKE_RANLIB}")
    endif()
    ExternalProject_Add(aurora_llama
        URL "${_llama_url}" URL_HASH "SHA256=${_llama_hash}"
        PREFIX "${CMAKE_BINARY_DIR}/llama-runtime"
        CMAKE_ARGS ${_llama_cmake_args} -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF
            -DGGML_NATIVE=OFF -DGGML_AVX=OFF -DGGML_AVX2=OFF -DGGML_BMI2=OFF
            -DGGML_SSE42=OFF -DGGML_FMA=OFF -DGGML_F16C=OFF -DGGML_OPENMP=OFF -DGGML_CCACHE=OFF
            -DLLAMA_OPENSSL=OFF -DLLAMA_BUILD_UI=OFF -DLLAMA_USE_PREBUILT_UI=OFF
            -DLLAMA_BUILD_TESTS=OFF -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_APP=OFF
            -DLLAMA_BUILD_TOOLS=ON -DLLAMA_BUILD_SERVER=ON
        BUILD_COMMAND "${CMAKE_COMMAND}" --build <BINARY_DIR> --target llama-server --parallel 2
        INSTALL_COMMAND "${CMAKE_COMMAND}" -E copy <BINARY_DIR>/bin/llama-server
            "${CMAKE_BINARY_DIR}/llama-server"
        BUILD_BYPRODUCTS "${CMAKE_BINARY_DIR}/llama-server")
    set(_llama_binary "${CMAKE_BINARY_DIR}/llama-server")
endif()
add_custom_target(aurora_runtime_package ALL
    COMMAND "${CMAKE_COMMAND}" -E copy "${_llama_binary}" "${CMAKE_BINARY_DIR}/llama-server-packaged"
    COMMAND "${CMAKE_STRIP}" --strip-unneeded "${CMAKE_BINARY_DIR}/llama-server-packaged"
    BYPRODUCTS "${CMAKE_BINARY_DIR}/llama-server-packaged"
    VERBATIM)
if(TARGET aurora_llama)
    add_dependencies(aurora_runtime_package aurora_llama)
endif()
install(PROGRAMS "${CMAKE_BINARY_DIR}/llama-server-packaged"
    DESTINATION libexec/${PROJECT_NAME} RENAME llama-server)
install(DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/licenses/" DESTINATION share/${PROJECT_NAME}/licenses/llama)
