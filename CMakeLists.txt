cmake_minimum_required(VERSION 3.22)

project(cute C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

file(GLOB_RECURSE SRC CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(IS_ROOT_PROJECT TRUE)
else()
    set(IS_ROOT_PROJECT FALSE)
endif()

if(IS_ROOT_PROJECT)
    include(CTest)

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.c")
        add_executable(${PROJECT_NAME} ${SRC})
    else()
        add_library(${PROJECT_NAME} STATIC ${SRC})
    endif()

    set(CUTE_TARGET ${PROJECT_NAME})

    set(CUTE_DEPENDENCIES_FILE
        "${CMAKE_BINARY_DIR}/CuteDependencies.cmake"
    )

    if(EXISTS "${CUTE_DEPENDENCIES_FILE}")
        include("${CUTE_DEPENDENCIES_FILE}")
    endif()

    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(BUILD_TESTS OFF CACHE BOOL "" FORCE)

    set(BUILD_CURL_EXE OFF)
    if(WIN32)
        set(CURL_USE_SCHANNEL ON)
        set(CURL_USE_OPENSSL OFF)
    else()
        set(CURL_USE_OPENSSL ON)
    endif()
    set(CURL_USE_LIBPSL OFF)
    add_subdirectory(external/curl)
    target_link_libraries(${CUTE_TARGET} PRIVATE CURL::libcurl)

    set(USE_NSEC OFF CACHE BOOL "" FORCE)
    add_subdirectory(external/libgit2)
    target_link_libraries(${CUTE_TARGET} PRIVATE libgit2package)

    if(BUILD_TESTING AND NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.c")
        target_include_directories(${CUTE_TARGET} PUBLIC
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )

        file(GLOB_RECURSE TEST_FILES
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.c"
        )

        foreach(TEST_FILE ${TEST_FILES})
            file(RELATIVE_PATH TEST_NAME
                "${CMAKE_CURRENT_SOURCE_DIR}/tests"
                "${TEST_FILE}"
            )

            string(REGEX REPLACE "[.]c$" "" TEST_NAME "${TEST_NAME}")
            string(REPLACE "/" "_" TEST_TARGET_NAME "${TEST_NAME}")

            set(TEST_TARGET "${PROJECT_NAME}_test_${TEST_TARGET_NAME}")

            add_executable(${TEST_TARGET} "${TEST_FILE}")

            target_link_libraries(${TEST_TARGET} PRIVATE ${CUTE_TARGET})

            if(TARGET Cute::Dependencies)
                target_link_libraries(${TEST_TARGET} PRIVATE Cute::Dependencies)
            endif()

            add_test(
                NAME "${TEST_NAME}"
                COMMAND "${TEST_TARGET}"
            )
        endforeach()
    endif()
else()
    get_filename_component(CUTE_TARGET "${CMAKE_CURRENT_SOURCE_DIR}" NAME)

    add_library(${CUTE_TARGET} STATIC ${SRC})

    target_include_directories(${CUTE_TARGET} PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
endif()

if(MSVC)
    target_compile_options(${CUTE_TARGET} PRIVATE
        /W4
        /WX
        $<$<CONFIG:Release>:/O2>
        $<$<CONFIG:Debug>:/ZI;/Od>
    )
else()
    target_compile_options(${CUTE_TARGET} PRIVATE
        -Wall
        -Werror
        $<$<CONFIG:Release>:-O2>
        $<$<CONFIG:Debug>:-g;-O0>
    )
endif()

if(IS_ROOT_PROJECT)
    install(TARGETS ${PROJECT_NAME}
        RUNTIME DESTINATION bin
    )
endif()
