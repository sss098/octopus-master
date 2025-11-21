cmake_minimum_required(VERSION 3.22)
project(octopus VERSION 1.0.1119 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/3rdparty/cmake-modules)

set(ZSTD_BUILD_STATIC ON)
set(ZSTD_BUILD_SHARED OFF)

add_subdirectory(3rdparty/glm EXCLUDE_FROM_ALL)
add_subdirectory(3rdparty/json EXCLUDE_FROM_ALL)
add_subdirectory(3rdparty/spdlog EXCLUDE_FROM_ALL)
add_subdirectory(3rdparty/zstd/build/cmake EXCLUDE_FROM_ALL)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(QT_NO_PRIVATE_MODULE_WARNING ON)

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(FFmpeg 7.0 COMPONENTS avutil avcodec avdevice avfilter avformat swresample swscale REQUIRED)
find_package(assimp 5.2 REQUIRED)
find_package(Qt6 6.8 COMPONENTS Core Gui GuiPrivate Widgets Charts LinguistTools ShaderTools REQUIRED)

configure_file(src/version.h.in ${PROJECT_BINARY_DIR}/version.h @ONLY)

file(GLOB_RECURSE SOURCES src/*.cpp)

set(TS_FILES languages/scanner_en_US.ts languages/scanner_zh_CN.ts)
qt6_create_translation(QM_FILES ${SOURCES} ${TS_FILES} OPTIONS -locations none -no-obsolete)

add_executable(${PROJECT_NAME} ${SOURCES} scanner.qrc ${QM_FILES})
target_compile_definitions(${PROJECT_NAME} PUBLIC MCAP_COMPRESSION_NO_LZ4)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)

qt_add_shaders(${PROJECT_NAME} "qrhi_shaders"
        PREFIX
        "/"
        FILES
        "resources/shaders/vertex.vert"
        "resources/shaders/instancing.vert"
        "resources/shaders/fragment.frag"
        "resources/shaders/gray.frag"
        "resources/shaders/yuv.frag"
        "resources/shaders/yuva.frag"
        "resources/shaders/yuv_p10.frag"
        "resources/shaders/yuv_p10_bt2020_pq.frag"
        "resources/shaders/yuyv.frag"
        "resources/shaders/uyvy.frag"
        "resources/shaders/nv12.frag"
        "resources/shaders/nv21.frag"
        "resources/shaders/nv12_bt2020_pq.frag"
        "resources/shaders/rgba.frag"
        "resources/shaders/bgra.frag"
        "resources/shaders/argb.frag"
        "resources/shaders/abgr.frag"
        "resources/shaders/gbrp.frag"
        "resources/shaders/pal8.frag"
        "resources/shaders/lut.frag"
        "resources/shaders/video.vert"
)

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        rclcpp::rclcpp
        ffmpeg::ffmpeg
        glm::glm
        nlohmann_json::nlohmann_json
        assimp::assimp
        spdlog::spdlog
        libzstd
        Qt6::Core Qt6::Gui Qt6::Widgets Qt6::GuiPrivate Qt6::Charts
        ${sensor_msgs_TARGETS}
)

target_include_directories(${PROJECT_NAME}
        PRIVATE
        src
        3rdparty/mcap/cpp/mcap/include
        ${PROJECT_BINARY_DIR}
)

install(TARGETS
        ${PROJECT_NAME}
        DESTINATION lib/${PROJECT_NAME}
)

ament_package()
