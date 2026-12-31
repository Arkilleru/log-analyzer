find_package(Qt6 6.3 REQUIRED COMPONENTS Widgets Concurrent)

qt_standard_project_setup()

qt_add_executable(log-analyzer-gui
    main.cpp
    menu_window.h
    menu_window.cpp
    menu_window.ui
    main_window.h
    main_window.cpp
    main_window.ui
)

target_link_libraries(log-analyzer-gui PRIVATE
    Qt6::Widgets
    Qt6::Concurrent
    core_lib
)
