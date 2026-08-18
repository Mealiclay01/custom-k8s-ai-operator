cmake_minimum_required(VERSION 3.16)
project(local_llm_operator C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(BUILD_TESTS "Build unit tests" ON)

find_package(CURL REQUIRED)
find_package(Threads REQUIRED)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

set(OPERATOR_SOURCES
    src/main.c
    src/config.c
    src/logging.c
    src/k8s_client.c
    src/crd_parser.c
    src/model_cache.c
    src/model_downloader.c
    src/pvc_manager.c
    src/scheduler.c
    src/reconciler.c
    src/service_builder.c
    src/serving_builder.c
    src/status.c
    src/controller.c
    src/cJSON.c
)

add_executable(local_llm_operator ${OPERATOR_SOURCES})
target_link_libraries(local_llm_operator PRIVATE CURL::libcurl Threads::Threads)

target_include_directories(local_llm_operator PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_compile_options(local_llm_operator PRIVATE -Wall -Wextra -Wpedantic)

if(BUILD_TESTS)
    enable_testing()
    add_executable(operator_tests
        tests/test_main.c
        tests/test_crd_parser.c
        tests/test_scheduler.c
        tests/test_model_cache.c
        tests/test_status.c
        tests/test_config.c
        tests/test_downloader.c
        tests/test_controller_loop.c
        src/config.c
        src/logging.c
        src/k8s_client.c
        src/crd_parser.c
        src/model_cache.c
        src/model_downloader.c
        src/pvc_manager.c
        src/scheduler.c
        src/reconciler.c
        src/status.c
        src/serving_builder.c
        src/controller.c
        src/cJSON.c
    )
    target_link_libraries(operator_tests PRIVATE CURL::libcurl Threads::Threads)
    target_include_directories(operator_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_compile_options(operator_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME operator_tests COMMAND operator_tests)
endif()
