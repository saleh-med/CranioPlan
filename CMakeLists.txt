cmake_minimum_required(VERSION 3.10.0)
project(CranioPlan VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(GDCM CONFIG REQUIRED)

find_package(Stb REQUIRED)

find_package(rkcommon CONFIG REQUIRED)

# --- VTK setup (using vcpkg) ---
find_package(VTK REQUIRED
    COMPONENTS
        CommonCore
        CommonDataModel
        FiltersSources
        RenderingCore
        RenderingOpenGL2
        InteractionStyle
        RenderingQt
        GUISupportQt
        RenderingVolumeOpenGL2
)
if (NOT VTK_FOUND)
  message(FATAL_ERROR "Unable to find the VTK build folder.")
endif()

# --- Qt5 setup ---
find_package(Qt6 COMPONENTS Core Widgets Gui OpenGLWidgets OpenGL Svg REQUIRED)

if (NOT Qt6_FOUND)
  message(FATAL_ERROR "Unable to find the Qt6 build folder.")
endif()


# Prevent a "command line is too long" failure in Windows.
set(CMAKE_NINJA_FORCE_RESPONSE_FILE "ON" CACHE BOOL "Force Ninja to use response files.")

# Tell CMake where OSPRay is
#set(CMAKE_PREFIX_PATH "D:/Softwares/ospray-3.2.0.x86_64.windows")  # folder containing OSPRayConfig.cmake
set(CMAKE_PREFIX_PATH "D:/Softwares/ospray-3.2.0.x86_64.windows/lib/cmake/ospray-3.2.0")
# Find OSPRay package
find_package(OSPRay REQUIRED)

# --- Enable Qt MOC (for signals/slots, Q_OBJECT) ---
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)



# Add resources
qt_add_resources(APP_RESOURCES resources.qrc)

# if(WIN32)
#    add_executable(CranioPlan WIN32 main.cpp VTKWindow.hpp VTKWindow.cpp)
#else()
    add_executable(CranioPlan main.cpp VTKWindow.hpp VTKWindow.cpp ${APP_RESOURCES}
            OSPRaytracer.cpp
            OSPRaytracer.h
            RayMarchingWidget.cpp
            RayMarchingWidget.h
            VolumeData.h
            TransferFunctionEditor.cpp
            TransferFunctionEditor.h
            TransferFunctionDialog.cpp
            TransferFunctionDialog.h)
#endif()

#target_sources(CranioPlan PRIVATE ${APP_RESOURCES})

target_include_directories(CranioPlan PRIVATE ${Stb_INCLUDE_DIR})


# --- Link VTK and Qt libraries ---
target_link_libraries(CranioPlan PRIVATE
    ${VTK_LIBRARIES}
    VTK::RenderingQt
    VTK::RenderingOpenGL2
    VTK::RenderingVolumeOpenGL2
    VTK::GUISupportQt

    Qt6::Widgets
    Qt6::Gui
    Qt6::Core
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    Qt6::Svg

    gdcmMSFF
    gdcmCommon
    gdcmIOD
    gdcmDICT
    gdcmDSED
    gdcmMEXD

    ospray::ospray
    rkcommon::rkcommon
)

# vtk_module_autoinit MUST come after linking
vtk_module_autoinit(
    TARGETS CranioPlan
    MODULES        
        VTK::RenderingVolumeOpenGL2
        VTK::RenderingCore
        VTK::InteractionStyle
)

# Qt plugin deployment (platforms folder)
if(WIN32)
    get_target_property(QtCore_location Qt6::Core LOCATION)
    get_filename_component(QtDir "${QtCore_location}" PATH)

    # Determine plugin file based on build type
    if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR CMAKE_CONFIGURATION_TYPES MATCHES "Debug")
        set(QtPlatformPlugin "${QtDir}/../debug/Qt6/plugins/platforms/qwindowsd.dll")
    else()
        set(QtPlatformPlugin "${QtDir}/../Qt6/plugins/platforms/qwindows.dll")
    endif()

    add_custom_command(TARGET CranioPlan POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CranioPlan>/platforms"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QtPlatformPlugin}"
            "$<TARGET_FILE_DIR:CranioPlan>/platforms/qwindows.dll"
    )
endif()

message(STATUS "VCPKG_ROOT = $ENV{VCPKG_ROOT}")
message(STATUS "Qt6_DIR = $ENV{Qt6_DIR}")

include(CTest)
enable_testing()

# 3. Install rule — THIS IS WHERE YOU ADD IT
install(TARGETS CranioPlan
        RUNTIME DESTINATION bin)  # On Windows, this installs the .exe

set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
set(CPACK_GENERATOR "NSIS")  # Windows installer
#set(CPACK_PACKAGE_ICON "${CMAKE_SOURCE_DIR}/icon.ico")  # optional icon
set(CPACK_NSIS_DISPLAY_NAME "CranioPlan")
set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES") 
set(CPACK_NSIS_EXECUTABLE "C:/Program Files (x86)/NSIS/makensis.exe")
include(CPack)
