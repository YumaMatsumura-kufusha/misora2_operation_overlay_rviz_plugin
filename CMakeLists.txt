cmake_minimum_required(VERSION 3.8)
project(misora2_operation_overlay_rviz_plugin)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake_auto REQUIRED)
ament_auto_find_build_dependencies()
find_package(Qt5 REQUIRED Core Widgets Svg)
set(QT_LIBRARIES Qt5::Widgets Qt5::Svg)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

ament_auto_add_library(${PROJECT_NAME} SHARED
  src/operation_overlay.cpp
  src/speed_overlay.cpp
)
target_link_libraries(${PROJECT_NAME}
  ${QT_LIBRARIES}
)

pluginlib_export_plugin_description_file(rviz_common plugins_description.xml)

ament_auto_package(
  INSTALL_TO_SHARE
  assets icons
)
