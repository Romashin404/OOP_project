cmake_minimum_required(VERSION 3.19)
project(CPPBank LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)

qt_standard_project_setup()

set(BANK_SOURCES
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    bankaccount.h bankaccount.cpp
    transaction.h transaction.cpp
    deposittransaction.h deposittransaction.cpp
    withdrawtransaction.h withdrawtransaction.cpp
    atm.h atm.cpp
    database.h database.cpp
    pintohash.h pintohash.cpp
    accountdata.h
    admindialog.h admindialog.cpp admindialog.ui
)

qt_add_executable(CPPBank WIN32 MACOSX_BUNDLE main.cpp ${BANK_SOURCES})
set_target_properties(CPPBank PROPERTIES AUTORCC ON)

target_sources(CPPBank
    PRIVATE
        resources.qrc
)

target_link_libraries(CPPBank
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Sql
        PkgConfig::SODIUM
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

option(BUILD_TESTING "Build CPPBank tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(bank_tests
        tests/bank_tests.h
        tests/bank_tests.cpp
        tests/database_tests.cpp
        tests/admin_tests.cpp
        tests/window_tests.cpp
        ${BANK_SOURCES} resources.qrc
    )
    set_target_properties(bank_tests PROPERTIES AUTORCC ON)
    target_include_directories(bank_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(bank_tests PRIVATE Qt6::Test Qt6::Widgets Qt6::Sql PkgConfig::SODIUM)
    add_test(NAME bank_tests COMMAND bank_tests -platform offscreen)
    set_tests_properties(bank_tests PROPERTIES TIMEOUT 60)
endif()
