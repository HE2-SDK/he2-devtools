cmake_minimum_required(VERSION 3.28)
# DevTools
project(devtools VERSION 0.2.8
                 DESCRIPTION "Hedgehog Engine 2 DevTools"
                 LANGUAGES CXX)

set(PROJECT_AUTHOR "angryzor")
set(PROJECT_COPYRIGHT "Copyright (c) 2024 angryzor - Licensed under GPL3")
set(PROJECT_DOWNLOAD_SIZE "2.42 MB")
string(TIMESTAMP PROJECT_BUILD_DATE "%Y-%m-%d")
option(DEVTOOLS_ENABLE_IMGUI_DEMO_WINDOW "Enable ImGui demo window" OFF)
option(DEVTOOLS_ENABLE_IMPLOT_DEMO_WINDOW "Enable ImPlot demo window" OFF)
option(DEVTOOLS_INSTALL_TO_GAME_FOLDER "Install to game folder" ON)
option(DEVTOOLS_INSTALL_TO_UPDATE_SERVER "Install to update server" OFF)
set(DEVTOOLS_UPDATE_SERVER_PATH "" CACHE PATH "Path to update server")

if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>")
endif()

# set(BOOST_INCLUDE_LIBRARIES )
set(BOOST_ENABLE_CMAKE ON)
set(OGDF_DEBUG_MODE NONE)
set(OGDF_LIBRARY_TARGETS_ONLY ON)
set(CGAL_DISABLE_GMP ON)
include(FetchContent)
FetchContent_Declare(Boost URL https://github.com/boostorg/boost/releases/download/boost-1.90.0/boost-1.90.0-cmake.zip URL_HASH SHA256=89dc8dbdd61b0212dfff5286a07227cc40d0243f344037739b7c7f7f4a6c3584)
FetchContent_Declare(OGDF GIT_REPOSITORY https://github.com/ogdf/ogdf.git GIT_TAG 3789445122b1bbedb5d59813880230276c73fb2b EXCLUDE_FROM_ALL FIND_PACKAGE_ARGS)
FetchContent_Declare(rip GIT_REPOSITORY https://github.com/angryzor/rip.git GIT_TAG v1.0.43 EXCLUDE_FROM_ALL FIND_PACKAGE_ARGS 1.0.43)
FetchContent_Declare(dieventlib GIT_REPOSITORY https://github.com/Ashrindy/DiEventLibCPP.git)
FetchContent_MakeAvailable(Boost OGDF rip dieventlib)
FetchContent_Populate(CGAL URL https://github.com/CGAL/cgal/releases/download/v6.1.1/CGAL-6.1.1-library.zip URL_HASH SHA256=6c5d68be1d28cbee3c3e05003746ec4791d0018c770b4276b9e6d69c3a0a355a)
add_subdirectory(vendor EXCLUDE_FROM_ALL)

# Settings for target sdks
set(SDK_VAR_wars "SONIC_FORCES_SDK")
set(GAME_FOLDER_DEFAULT_wars "C:\\Program Files (x86)\\Steam\\steamapps\\common\\SonicForces")
set(GAME_EXECUTABLE_wars "build/main/projects/exec/Sonic Forces.exe")
set(GAME_WORKING_DIRECTORY_wars "build/main/projects/exec")
set(MODS_SUBFOLDER_wars "Mods")
set(UPDATE_SERVER_NAMESPACE_wars "sonic-forces")
set(FRIENDLY_GAME_NAME_wars "Sonic Forces")

set(SDK_VAR_hite "SONIC_ORIGINS_SDK")
set(GAME_FOLDER_DEFAULT_hite "C:\\Program Files (x86)\\Steam\\steamapps\\common\\SonicOrigins")
set(GAME_EXECUTABLE_hite "build/main/projects/exec/SonicOrigins.exe")
set(GAME_WORKING_DIRECTORY_hite "build/main/projects/exec")
set(MODS_SUBFOLDER_hite "Mods")
set(UPDATE_SERVER_NAMESPACE_hite "sonic-origins")
set(FRIENDLY_GAME_NAME_hite "Sonic Origins")

set(SDK_VAR_rangers "SONIC_FRONTIERS_SDK")
set(GAME_FOLDER_DEFAULT_rangers "C:\\Program Files (x86)\\Steam\\steamapps\\common\\SonicFrontiers")
set(GAME_EXECUTABLE_rangers "SonicFrontiers.exe")
set(GAME_WORKING_DIRECTORY_rangers "")
set(MODS_SUBFOLDER_rangers "Mods")
set(UPDATE_SERVER_NAMESPACE_rangers "sonic-frontiers")
set(FRIENDLY_GAME_NAME_rangers "Sonic Frontiers")

set(SDK_VAR_miller "MILLER_SDK")
set(GAME_FOLDER_DEFAULT_miller "C:\\Program Files (x86)\\Steam\\steamapps\\common\\SONIC_X_SHADOW_GENERATIONS")
set(GAME_EXECUTABLE_miller "SONIC_X_SHADOW_GENERATIONS.exe")
set(GAME_WORKING_DIRECTORY_miller "")
set(MODS_SUBFOLDER_miller "mods_shadow")
set(UPDATE_SERVER_NAMESPACE_miller "shadow-generations")
set(FRIENDLY_GAME_NAME_miller "Shadow Generations")

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/archives")

if(DEVTOOLS_INSTALL_TO_UPDATE_SERVER)
    cmake_path(SET UPDATE_SERVER_PATH_NORMALIZED NORMALIZE ${DEVTOOLS_UPDATE_SERVER_PATH})
endif()

# The main target
foreach(DEVTOOLS_TARGET_SDK miller rangers hite wars)
    set(PROJECT_DESCRIPTION "${FRIENDLY_GAME_NAME_${DEVTOOLS_TARGET_SDK}} DevTools")
    set(PROJECT_LONG_DESCRIPTION "In-engine development kit for ${FRIENDLY_GAME_NAME_${DEVTOOLS_TARGET_SDK}}")
    set(GAME_FOLDER_${DEVTOOLS_TARGET_SDK} ${GAME_FOLDER_DEFAULT_${DEVTOOLS_TARGET_SDK}} CACHE STRING "The location of your ${DEVTOOLS_TARGET_SDK} game folder.")
    option(DEVTOOLS_INSTALL_TO_GAME_FOLDER_${DEVTOOLS_TARGET_SDK} "Install to ${FRIENDLY_GAME_NAME_${DEVTOOLS_TARGET_SDK}} game folder" ON)
    set(DEVTOOLS_TARGET devtools-${DEVTOOLS_TARGET_SDK})
    set(UPDATE_SERVER_NAMESPACE ${UPDATE_SERVER_NAMESPACE_${DEVTOOLS_TARGET_SDK}})
    set(MODS_SUBFOLDER ${MODS_SUBFOLDER_${DEVTOOLS_TARGET_SDK}})
    cmake_path(SET GAME_FOLDER_NORMALIZED NORMALIZE ${GAME_FOLDER_${DEVTOOLS_TARGET_SDK}})
    cmake_path(APPEND GAME_FOLDER_NORMALIZED ${GAME_EXECUTABLE_${DEVTOOLS_TARGET_SDK}} OUTPUT_VARIABLE GAME_EXECUTABLE)
    cmake_path(APPEND GAME_FOLDER_NORMALIZED ${GAME_WORKING_DIRECTORY_${DEVTOOLS_TARGET_SDK}} OUTPUT_VARIABLE GAME_WORKING_DIRECTORY)
    cmake_path(APPEND GAME_WORKING_DIRECTORY ${MODS_SUBFOLDER_${DEVTOOLS_TARGET_SDK}} OUTPUT_VARIABLE MODS_FOLDER)
    cmake_path(APPEND MODS_FOLDER "devtools" OUTPUT_VARIABLE MOD_FOLDER)
    cmake_path(APPEND MODS_SUBFOLDER "devtools" OUTPUT_VARIABLE MOD_FOLDER_RELATIVE)

    string(TOUPPER ${DEVTOOLS_TARGET_SDK} DEVTOOLS_TARGET_SDK_UPPERCASE)
    set(${DEVTOOLS_TARGET_SDK_UPPERCASE}_SDK_CUSTOM_EIGEN_TARGET eigen)

    if(DEFINED ENV{${SDK_VAR_${DEVTOOLS_TARGET_SDK}}})
        message("${SDK_VAR_${DEVTOOLS_TARGET_SDK}} environment variable found. Using this version instead of the local submodule.")
        cmake_path(SET SDK_PATH NORMALIZE $ENV{${SDK_VAR_${DEVTOOLS_TARGET_SDK}}})
    else()
        set(SDK_PATH sdks/${DEVTOOLS_TARGET_SDK}-sdk)
    endif()

    add_subdirectory(${SDK_PATH} ${DEVTOOLS_TARGET_SDK}-sdk EXCLUDE_FROM_ALL)

    add_library(${DEVTOOLS_TARGET} SHARED)
    target_include_directories(${DEVTOOLS_TARGET} PRIVATE ${cgal_SOURCE_DIR}/include)
    target_link_libraries(${DEVTOOLS_TARGET} PRIVATE
        ${DEVTOOLS_TARGET_SDK}-sdk
        filewatch
        detours
        imgui
        imgui-backend-win32
        imgui-backend-dx11
        imgui-node-editor
        imgui-memory-editor
        imguizmo
        implot
        imtimeline
        imbrowser
        yyjson
        reflectcpp
        OGDF
        rip-hl
        uwebsockets
        DiEventLib
        Recast
        Detour

        # devtools doesn't use Boost, but it does use CGAL, which has a CMakeLists.txt utterly incompatible with FetchContent and depends on Boost
        Boost::config
        Boost::predef
        Boost::iterator
        Boost::any
        Boost::math
        Boost::algorithm
        Boost::multiprecision
        Boost::foreach
        Boost::property_map
    )
    target_compile_features(${DEVTOOLS_TARGET} PRIVATE cxx_std_20)
    if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(${DEVTOOLS_TARGET} PRIVATE /permissive- /W4 /wd4100 /wd4458 /wd4324 /bigobj)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        target_compile_options(${DEVTOOLS_TARGET} PRIVATE /clang:-ftemplate-backtrace-limit=0)
    endif()
    target_compile_definitions(${DEVTOOLS_TARGET}
        PRIVATE
            DEVTOOLS_BINARY_FILENAME=$<TARGET_FILE_NAME:${DEVTOOLS_TARGET}>
            DEVTOOLS_TARGET_SDK="${DEVTOOLS_TARGET_SDK}"
            DEVTOOLS_TARGET_SDK_${DEVTOOLS_TARGET_SDK}=1
            DEVTOOLS_PROJECT_AUTHOR="${PROJECT_AUTHOR}"
            DEVTOOLS_PROJECT_DESCRIPTION="${PROJECT_DESCRIPTION}"
            DEVTOOLS_PROJECT_LONG_DESCRIPTION="${PROJECT_LONG_DESCRIPTION}"
            DEVTOOLS_PROJECT_COPYRIGHT="${PROJECT_COPYRIGHT}"
            DEVTOOLS_BUILD_DATE="${PROJECT_BUILD_DATE}"
            DEVTOOLS_VERSION=${PROJECT_VERSION}
            DEVTOOLS_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
            DEVTOOLS_VERSION_MINOR=${PROJECT_VERSION_MINOR}
            DEVTOOLS_VERSION_PATCH=${PROJECT_VERSION_PATCH}
            DEVTOOLS_MOD_FOLDER="${MOD_FOLDER_RELATIVE}"
            CGAL_DISABLE_GMP=1
    )
    set_target_properties(${DEVTOOLS_TARGET}
        PROPERTIES
            VS_DEBUGGER_COMMAND ${GAME_EXECUTABLE}
            VS_DEBUGGER_WORKING_DIRECTORY ${GAME_WORKING_DIRECTORY}
    )

    if(DEVTOOLS_ENABLE_IMGUI_DEMO_WINDOW)
		target_compile_definitions(${DEVTOOLS_TARGET} PRIVATE DEVTOOLS_ENABLE_IMGUI_DEMO_WINDOW=1)
    endif()
    if(DEVTOOLS_ENABLE_IMPLOT_DEMO_WINDOW)
		target_compile_definitions(${DEVTOOLS_TARGET} PRIVATE DEVTOOLS_ENABLE_IMPLOT_DEMO_WINDOW=1)
    endif()

    add_subdirectory(src ${DEVTOOLS_TARGET}/src)
    add_subdirectory(natvis ${DEVTOOLS_TARGET}/natvis)
    configure_file(mod.ini.in ${DEVTOOLS_TARGET}/mod.ini)
    configure_file(mod_version.ini.in ${DEVTOOLS_TARGET}/mod_version.ini)

    install(TARGETS ${DEVTOOLS_TARGET} RUNTIME DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/artifacts/${DEVTOOLS_TARGET}/devtools")
    install(DIRECTORY resources/common/ DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/artifacts/${DEVTOOLS_TARGET}/devtools")
    install(FILES LICENSE.txt CHANGELOG.md "${CMAKE_CURRENT_BINARY_DIR}/${DEVTOOLS_TARGET}/mod.ini" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/artifacts/${DEVTOOLS_TARGET}/devtools")

    install(CODE "
        execute_process(
            COMMAND \$\{CMAKE_COMMAND} \"-E\" \"tar\" \"cvf\" \"${CMAKE_CURRENT_BINARY_DIR}/archives/devtools-${DEVTOOLS_TARGET_SDK}-v${PROJECT_VERSION}.zip\" \"--format=zip\" \"devtools\"
            WORKING_DIRECTORY \"${CMAKE_CURRENT_BINARY_DIR}/artifacts/${DEVTOOLS_TARGET}\"
        )
    ")

    if(DEVTOOLS_INSTALL_TO_GAME_FOLDER)
        if(DEVTOOLS_INSTALL_TO_GAME_FOLDER_${DEVTOOLS_TARGET_SDK})
            if(EXISTS "${MOD_FOLDER}")
                install(TARGETS ${DEVTOOLS_TARGET} RUNTIME DESTINATION "${MOD_FOLDER}")
                install(DIRECTORY resources/common/ DESTINATION "${MOD_FOLDER}")
                install(FILES LICENSE.txt CHANGELOG.md "${CMAKE_CURRENT_BINARY_DIR}/${DEVTOOLS_TARGET}/mod.ini" DESTINATION "${MOD_FOLDER}")
            endif()
        endif()
    endif()

    if(DEFINED UPDATE_SERVER_PATH_NORMALIZED)
        cmake_path(APPEND UPDATE_SERVER_PATH_NORMALIZED "${UPDATE_SERVER_NAMESPACE}/devtools" OUTPUT_VARIABLE UPDATE_SERVER_MOD_FOLDER)

        install(TARGETS ${DEVTOOLS_TARGET} RUNTIME DESTINATION ${UPDATE_SERVER_MOD_FOLDER})
        install(DIRECTORY resources/common/ DESTINATION ${UPDATE_SERVER_MOD_FOLDER})
        install(FILES LICENSE.txt CHANGELOG.md "${CMAKE_CURRENT_BINARY_DIR}/${DEVTOOLS_TARGET}/mod.ini" "${CMAKE_CURRENT_BINARY_DIR}/${DEVTOOLS_TARGET}/mod_version.ini" DESTINATION ${UPDATE_SERVER_MOD_FOLDER})

        install(CODE "
            file(GLOB_RECURSE UPDATE_SERVER_FILES LIST_DIRECTORIES false RELATIVE \"${UPDATE_SERVER_MOD_FOLDER}\" \"${UPDATE_SERVER_MOD_FOLDER}/*\")
            list(REMOVE_ITEM UPDATE_SERVER_FILES \"mod_files.txt\" \"mod_version.ini\")
            list(TRANSFORM UPDATE_SERVER_FILES PREPEND \"add \")
            list(JOIN UPDATE_SERVER_FILES \"\\n\" UPDATE_SERVER_MOD_FILES_CONTENT)
            file(WRITE \"${UPDATE_SERVER_MOD_FOLDER}/mod_files.txt\" \"\${UPDATE_SERVER_MOD_FILES_CONTENT}\\n\")
        ")
    endif()
endforeach()
