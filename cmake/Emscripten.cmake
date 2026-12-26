execute_process(
    COMMAND git rev-parse --short=8 HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE COMMIT_ID
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)

# This variable defines the base name of the generated WebAssembly files. The
# commit ID is appended to the base name to ensure that the generated files
# are unique for each commit. This is important because the generated files are
# cached by the browser and we want to ensure that the browser always loads
# the latest version of the files.
#
# If desired, the base name can be overridden by setting the SIM11_OUTPUT_NAME
# variable in the CMake cache. This can be done by running CMake with the
# -DSIM11_OUTPUT_NAME=<name> option. For example:
# cmake -DSIM11_OUTPUT_NAME=sim-11-custom-name ..
#
set(SIM11_OUTPUT_NAME
    "sim-11-${COMMIT_ID}"
    CACHE STRING
    "Base name of the generated WebAssembly files"
)

target_include_directories(${SIM11_WASM_TARGET} PRIVATE
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/include"
    C:/Tools/emsdk-5.0.1/upstream/emscripten/cache/sysroot/include/emscripten
    C:/Libraries/SDL3-3.4.14/include
    C:/Libraries/SDL3_image-3.4.4/include
    C:/Libraries/SDL3_ttf-3.2.2/include
)

# Warnings about unqualified std::move calls are suppressed as Clang
# detects these incorrectly. See https://reviews.llvm.org/D119670?id=408276
# The same holds for warnings about self-assigning fields, warnings about
# undefined inline functions, warnings about braced scalar initializers
# and so on...
target_compile_options(${SIM11_WASM_TARGET} PRIVATE
    -fexceptions
    -pthread
    -O2
    -Wno-unqualified-std-cast-call
    -Wno-self-assign-field
    -Wno-undefined-inline
    -Wno-braced-scalar-init
    -Wno-uninitialized
)

target_link_libraries(${SIM11_WASM_TARGET} PRIVATE
    C:/Libraries/SDL3-3.4.14/emscripten/libSDL3.a
    C:/Libraries/SDL3_image-3.4.4/emscripten/libSDL3_image.a
    C:/Libraries/SDL3_ttf-3.2.2/emscripten/libSDL3_ttf.a
)

# The SHELL: prefix is necessary to prevent CMake from combining the
# --preload-file options into a single option with a comma-separated list of
# files.
target_link_options(${SIM11_WASM_TARGET} PRIVATE
    -O2
    -fexceptions
    -pthread
    -lembind
    -sALLOW_MEMORY_GROWTH=1
    -sFORCE_FILESYSTEM
    -sEXPORTED_FUNCTIONS=_main,_on_xterm_char
    -sEXPORTED_RUNTIME_METHODS=FS
    -sPTHREAD_POOL_SIZE_STRICT=0
    --pre-js=${CMAKE_CURRENT_SOURCE_DIR}/src/disk/operator_dialog/wasm/wasmpopupmenu/wasmpopupmenu.js
    --pre-js=${CMAKE_CURRENT_SOURCE_DIR}/src/disk/operator_dialog/wasm/wasmmessagebox/wasmmessagebox.js
    --pre-js=${CMAKE_CURRENT_SOURCE_DIR}/src/disk/operator_dialog/wasm/wasmfiledialog/wasmfiledialog.js
    --shell-file
    "${CMAKE_SOURCE_DIR}/src/sim-11-shell.html"

    # The config and systems directories must not be included in the preloaded
    # filesystem for the sim-11.net WebAssembly build as the website  will
    # include a machine-specific filesystem.
    "SHELL:--preload-file ${CMAKE_BINARY_DIR}/resources@/resources"
    # "SHELL:--preload-file ${CMAKE_BINARY_DIR}/config@/config"
    # "SHELL:--preload-file ${CMAKE_BINARY_DIR}/systems@/systems"
)

set_property(TARGET ${SIM11_WASM_TARGET} APPEND PROPERTY
    LINK_DEPENDS
        "${CMAKE_SOURCE_DIR}/src/sim-11-shell.html"
   #     "${CMAKE_BINARY_DIR}/config/pdp-11_03.ini"
   #     "${CMAKE_BINARY_DIR}/config/pdp-11_20.ini"
)

set_target_properties(${SIM11_WASM_TARGET} PROPERTIES
    OUTPUT_NAME "${SIM11_OUTPUT_NAME}"
    SUFFIX ".html"
)

# Copy the result of the build to the installation directory for use in 
# the website and copy the generated sim-11.html file to a stable name for
# testing purposes.
add_custom_command(TARGET ${SIM11_WASM_TARGET} POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE_DIR:${SIM11_WASM_TARGET}>/${SIM11_OUTPUT_NAME}.js"
        "$<TARGET_FILE_DIR:${SIM11_WASM_TARGET}>/${SIM11_OUTPUT_NAME}.wasm"
        "$<TARGET_FILE_DIR:${SIM11_WASM_TARGET}>/${SIM11_OUTPUT_NAME}.data"
        "${CMAKE_INSTALL_PREFIX}"

    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:${SIM11_WASM_TARGET}>"
        "$<TARGET_FILE_DIR:${SIM11_WASM_TARGET}>/sim-11.html"
)

# This target is used to clean up the sim-11 WebAssembly build products.
# The clean actions are performed in a seperate script so the files are
# searched and removed in the execution phase rather than in the
# configuration phase.
add_custom_target(clean-sim11
    COMMAND "${CMAKE_COMMAND}"
        "-DBUILD_DIRECTORY=$<TARGET_FILE_DIR:sim-11-wasm>"
        -P "${CMAKE_SOURCE_DIR}/cmake/clean-sim-11-wasm.cmake"

    COMMENT "Removing all sim-11 WebAssembly build products"
    VERBATIM
)