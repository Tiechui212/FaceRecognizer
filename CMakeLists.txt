cmake_minimum_required(VERSION 3.5)

project(FaceRecognizer LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# QtCreator supports the following variables for Android, which are identical to qmake Android variables.
# Check http://doc.qt.io/qt-5/deployment-android.html for more information.
# They need to be set before the find_package(Qt5 ...) call.

#if(ANDROID)
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
#    if (ANDROID_ABI STREQUAL "armeabi-v7a")
#        set(ANDROID_EXTRA_LIBS
#            ${CMAKE_CURRENT_SOURCE_DIR}/path/to/libcrypto.so
#            ${CMAKE_CURRENT_SOURCE_DIR}/path/to/libssl.so)
#    endif()
#endif()

find_package(Qt5 COMPONENTS Widgets LinguistTools Sql REQUIRED)

set(OpenCV_DIR "D:/software/opencv/opencv/build/x64/vc16/lib")
find_package(OpenCV REQUIRED)

set(TS_FILES FaceRecognizer_zh_CN.ts)

if(ANDROID)
  add_library(FaceRecognizer SHARED
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    ${TS_FILES}
  )
else()
  add_executable(FaceRecognizer
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    videocapturethread.cpp
    videocapturethread.h
    facedetector.cpp
    facedetector.h
    faceembedder.cpp
    faceembedder.h
    persondatabase.cpp
    persondatabase.h
    registrationdialog.cpp
    registrationdialog.h
    ${TS_FILES}
  )
endif()

target_link_libraries(FaceRecognizer PRIVATE Qt5::Widgets Qt5::Sql)
target_include_directories(FaceRecognizer PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(FaceRecognizer PRIVATE ${OpenCV_LIBS})

if(MSVC)
  # 在 MSVC 下显式添加 ws2_32 等（通常 OpenCV 已处理），保留空实现以便以后拓展
endif()

qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
