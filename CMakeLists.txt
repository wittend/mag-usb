cmake_minimum_required(VERSION 3.22)
project(mag-usb VERSION 0.1.0 LANGUAGES C)

# Enforce the C standard explicitly
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Options for build hygiene
option(ENABLE_WERROR "Treat warnings as errors" OFF)
option(BUILD_TESTING "Enable building of tests" ON)
option(ENABLE_WEBSOCKET "Enable WebSocket output support" OFF)

# Common warning flags (portable subset)
if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
    if (ENABLE_WERROR)
        add_compile_options(-Werror)
    endif ()
endif ()

add_executable(mag-usb
        src/main.c
        src/cmdmgr.c
        src/magdata.c
        src/i2c.c
        src/i2c-pololu.c
        src/config.c
        src/node_id.c
        src/sensor_tests.c
        src/mqtt_client.c)

# Find OpenSSL
find_package(OpenSSL REQUIRED)
target_link_libraries(mag-usb PRIVATE OpenSSL::SSL OpenSSL::Crypto)

# Limit public include paths to src/
target_include_directories(mag-usb PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
# Enable GNU/POSIX extensions needed for termios, clock_gettime, sigaction
target_compile_definitions(mag-usb PRIVATE _GNU_SOURCE _DEFAULT_SOURCE MAG_USB_VERSION="${PROJECT_VERSION}")

if (ENABLE_WEBSOCKET)
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 11)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    target_sources(mag-usb PRIVATE src/ws_bridge.cpp)
    # SYSTEM: vendored code is not held to this project's warning flags.
    target_include_directories(mag-usb SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/mengrao-websocket)
    target_compile_definitions(mag-usb PRIVATE USE_WEBSOCKET)
endif ()

# Unit tests for i2c-pololu
add_executable(i2c-pololu-tests
        tests/test_i2c_pololu.c
        src/i2c-pololu.c)

target_include_directories(i2c-pololu-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
# Enable GNU/POSIX extensions for tests as well (sigaction, clock_gettime)
target_compile_definitions(i2c-pololu-tests PRIVATE _GNU_SOURCE _DEFAULT_SOURCE)

# Unit tests for node_id validation
add_executable(node-id-tests
        tests/test_node_id.c
        src/node_id.c)
target_include_directories(node-id-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# CTest integration
if (BUILD_TESTING)
    include(CTest)
    add_test(NAME i2c-pololu-tests COMMAND i2c-pololu-tests)
    add_test(NAME node-id-tests COMMAND node-id-tests)
endif ()

if (ENABLE_WEBSOCKET)
    add_executable(ws-client tools/ws_client.cpp)
    target_include_directories(ws-client SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/mengrao-websocket)
    set_target_properties(ws-client PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

    if (BUILD_TESTING)
        add_executable(websocket-tests tests/test_websocket.cpp src/ws_bridge.cpp)
        target_include_directories(websocket-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_include_directories(websocket-tests SYSTEM PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/third_party/mengrao-websocket)
        target_compile_definitions(websocket-tests PRIVATE USE_WEBSOCKET)
        set_target_properties(websocket-tests PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        add_test(NAME websocket-tests COMMAND websocket-tests)
    endif ()
endif ()

# MQTT Testing Tools
add_executable(mqtt-listener tools/mqtt_listener.c src/mqtt_client.c)
target_link_libraries(mqtt-listener PRIVATE OpenSSL::SSL OpenSSL::Crypto)
target_include_directories(mqtt-listener PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(mqtt-listener PRIVATE _GNU_SOURCE _DEFAULT_SOURCE)

add_executable(mqtt-command tools/mqtt_command.c src/mqtt_client.c)
target_link_libraries(mqtt-command PRIVATE OpenSSL::SSL OpenSSL::Crypto)
target_include_directories(mqtt-command PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(mqtt-command PRIVATE _GNU_SOURCE _DEFAULT_SOURCE)
