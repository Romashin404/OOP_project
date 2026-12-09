cmake_minimum_required(VERSION 3.19)
project(CPPBank LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(CPPBank
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    bankaccount.h bankaccount.cpp
    transaction.h transaction.cpp
    deposittransaction.h deposittransaction.cpp
    withdrawtransaction.h withdrawtransaction.cpp
    atm.h atm.cpp
)

set_target_properties(CPPBank PROPERTIES AUTORCC ON)

target_sources(CPPBank
    PRIVATE
        resources.qrc
)

target_link_libraries(CPPBank
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS CPPBank
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET CPPBank
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
