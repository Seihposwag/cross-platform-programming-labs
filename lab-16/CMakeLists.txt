cmake_minimum_required(VERSION 3.16)
project(DeployDemo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.3 REQUIRED COMPONENTS Core Gui Widgets Sql Network Svg)
qt_standard_project_setup()

qt_add_executable(DeployDemo main.cpp mainwindow.cpp mainwindow.h aboutdialog.ui)
target_link_libraries(DeployDemo PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets
                      Qt6::Sql Qt6::Network Qt6::Svg)
qt_add_resources(DeployDemo app_files PREFIX "/" FILES icons/app.svg text/about.txt)
set_target_properties(DeployDemo PROPERTIES WIN32_EXECUTABLE ON MACOSX_BUNDLE ON)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(DeployDemo PRIVATE -Wall -Wextra)
endif()

install(TARGETS DeployDemo BUNDLE DESTINATION . RUNTIME DESTINATION bin)
# В Qt 6.4 переменная выходного сценария задаётся другим параметром.
if(Qt6_VERSION VERSION_LESS 6.5)
    qt_generate_deploy_app_script(TARGET DeployDemo FILENAME_VARIABLE deploy_script
                                  NO_UNSUPPORTED_PLATFORM_ERROR)
else()
    qt_generate_deploy_app_script(TARGET DeployDemo OUTPUT_SCRIPT deploy_script
                                  NO_UNSUPPORTED_PLATFORM_ERROR)
endif()
install(SCRIPT ${deploy_script})

set(CPACK_PACKAGE_VENDOR University)
set(CPACK_GENERATOR ZIP)
include(CPack)
