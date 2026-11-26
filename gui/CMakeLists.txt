find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

qt_add_executable(SegmentationApp
    main.cpp
    MainWindow.h        MainWindow.cpp
    ImageViewer.h       ImageViewer.cpp
    HistogramWidget.h   HistogramWidget.cpp
    TaskAPanel.h        TaskAPanel.cpp
    TaskBPanel.h        TaskBPanel.cpp
    ImageConvert.h
    Theme.h             Theme.cpp
)
target_link_libraries(SegmentationApp PRIVATE task_a task_b Qt6::Widgets Qt6::Concurrent)
set_target_properties(SegmentationApp PROPERTIES WIN32_EXECUTABLE ON AUTOMOC ON)

# Windows: copy the Qt DLLs/plugins next to the .exe after every build, so it runs by double-click.
if(WIN32)
    get_target_property(_qmake Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin "${_qmake}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin}")
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET SegmentationApp POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations --no-system-d3d-compiler
                    --no-opengl-sw "$<TARGET_FILE:SegmentationApp>"
            COMMENT "Running windeployqt")
    else()
        message(WARNING "windeployqt not found - add the Qt bin folder to PATH to run the .exe")
    endif()
endif()
