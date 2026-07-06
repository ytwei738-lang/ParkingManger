cmake_minimum_required(VERSION 3.16)
project(ParkingManager VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)    # 自动处理 Q_OBJECT 宏
set(CMAKE_AUTORCC ON)    # 自动处理 .qrc 资源文件
set(CMAKE_AUTOUIC ON)    # 自动处理 .ui 文件

# ========== Qt6 模块 ==========
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    Multimedia
    MultimediaWidgets
    Charts
    UiTools
    Network
    Test
)

# ========== OpenCV ==========
set(OpenCV_DIR "D:/OpenCV/opencv/opencv-build/install")
find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    highgui
    videoio
    dnn          # YOLO 推理
    ml           # SVM/ANN 机器学习
    objdetect    # HOG 特征
    features2d
    calib3d
)

# ========== MySQL ==========
set(MYSQL_DIR "D:/mysql-8.0.25-winx64")
include_directories(${MYSQL_DIR}/include)
# MinGW 需要链接 .lib 文件（与 .dll 配套的导入库）
if(MINGW)
    set(MYSQL_LIB "${MYSQL_DIR}/lib/libmysql.lib")
else()
    set(MYSQL_LIB "${MYSQL_DIR}/lib/libmysql.lib")
endif()

# ========== 源文件 ==========
set(SOURCES
    main.cpp
    login.cpp
    signup.cpp
    car.cpp
    mysql.cpp
    initfile.cpp
    mysqlinit.cpp
    platerecognize.cpp
    pthreadpool.cpp
    camerasthread.cpp
    updatapie.cpp
    camerascanner.cpp
    yolodetector.cpp
    tcpserver.cpp
    detectionworker.cpp

    # EasyPR 核心
    src/core/chars_identify.cpp
    src/core/chars_recognise.cpp
    src/core/chars_segment.cpp
    src/core/core_func.cpp
    src/core/feature.cpp
    src/core/params.cpp
    src/core/plate_detect.cpp
    src/core/plate_judge.cpp
    src/core/plate_locate.cpp
    src/core/plate_recognize.cpp

    # EasyPR 工具
    src/util/kv.cpp
    src/util/program_options.cpp
    src/util/util.cpp

    # 第三方库
    thirdparty/LBP/helper.cpp
    thirdparty/LBP/lbp.cpp
    thirdparty/mser/mser2.cpp
    thirdparty/svm/corrected_svm.cpp
    thirdparty/textDetect/erfilter.cpp
    thirdparty/xmlParser/xmlParser.cpp
)

set(HEADERS
    car.h
    login.h
    signup.h
    mysql.h
    initfile.h
    mysqlinit.h
    platerecognize.h
    pthreadpool.h
    camerasthread.h
    updatapie.h
    camerascanner.h
    yolodetector.h

    include/easypr.h
    include/easypr/api.hpp
    include/easypr/config.h
    include/easypr/version.h
    include/easypr/core/character.hpp
    include/easypr/core/chars_identify.h
    include/easypr/core/chars_recognise.h
    include/easypr/core/chars_segment.h
    include/easypr/core/core_func.h
    include/easypr/core/feature.h
    include/easypr/core/params.h
    include/easypr/core/plate.hpp
    include/easypr/core/plate_detect.h
    include/easypr/core/plate_judge.h
    include/easypr/core/plate_locate.h
    include/easypr/core/plate_recognize.h
    include/easypr/util/kv.h
    include/easypr/util/program_options.h
    include/easypr/util/switch.hpp
    include/easypr/util/util.h
    thirdparty/LBP/helper.hpp
    thirdparty/LBP/lbp.hpp
    thirdparty/mser/mser2.hpp
    thirdparty/svm/precomp.hpp
    thirdparty/textDetect/erfilter.hpp
    thirdparty/xmlParser/xmlParser.h
)

set(UI_FILES
    car.ui
    signup.ui
    initfile.ui
    mainwindow.ui
)

set(RESOURCES
    images.qrc
)

# ========== 可执行文件 ==========
qt_add_executable(ParkingManager
    ${SOURCES}
    ${HEADERS}
    ${UI_FILES}
    ${RESOURCES}
)

# ========== 头文件路径 ==========
target_include_directories(ParkingManager PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty
)

# ========== 链接库 ==========
target_link_libraries(ParkingManager PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Multimedia
    Qt6::MultimediaWidgets
    Qt6::Charts
    Qt6::UiTools
    Qt6::Network
    ${OpenCV_LIBS}
    ${MYSQL_LIB}
)

# ========== 拷贝运行所需文件到编译目录 ==========
# 拷贝 EasyPR 模型（必须）
add_custom_command(TARGET ParkingManager POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/model"
        "$<TARGET_FILE_DIR:ParkingManager>/model"
)
# 拷贝 YOLO 模型（可选，不存在不报错）
if(EXISTS "${CMAKE_SOURCE_DIR}/plate_detect.onnx")
    add_custom_command(TARGET ParkingManager POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/plate_detect.onnx"
            "$<TARGET_FILE_DIR:ParkingManager>/plate_detect.onnx"
    )
endif()

# ========== 单元测试 ==========
enable_testing()
add_executable(ParkingTest
    tests/test_parking.cpp
)
set_target_properties(ParkingTest PROPERTIES
    WIN32_EXECUTABLE FALSE  # 控制台程序，否则测试输出不可见
)
target_link_libraries(ParkingTest PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test
)
add_test(NAME ParkingTest COMMAND ParkingTest)

# ========== 编译选项 ==========
target_compile_options(ParkingManager PRIVATE
    -Wno-unused-parameter
    -Wno-unused-variable
    -Wno-unused-function
)

# OpenMP（可选，如不需要可删除）
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    target_link_libraries(ParkingManager PRIVATE OpenMP::OpenMP_CXX)
endif()

# ========== Windows 图标 ==========
if(WIN32)
    set_target_properties(ParkingManager PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    # RC_ICONS 对应（需单独配置 .rc 文件）
endif()
