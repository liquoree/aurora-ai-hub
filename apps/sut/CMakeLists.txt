find_package(Qt5 COMPONENTS Core Gui Qml Quick Network REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_search_module(AURORA_APP auroraapp REQUIRED)
pkg_search_module(RUNTIME_MANAGER runtime-manager-qt5 REQUIRED)

set(SUT_NAME ru.auroraaihub.sut)
add_executable(${SUT_NAME}
    src/main.cpp
    src/SummarizeController.h
    src/SummarizeController.cpp
    ../../core/integrations/intents/SummarizeContract.h
)
target_include_directories(${SUT_NAME} PRIVATE
    ${AURORA_APP_INCLUDE_DIRS}
    ${RUNTIME_MANAGER_INCLUDE_DIRS}
)
target_link_libraries(${SUT_NAME} PRIVATE
    Qt5::Quick
    ${AURORA_APP_LDFLAGS}
    ${RUNTIME_MANAGER_LDFLAGS}
)
target_link_options(${SUT_NAME} PRIVATE "-Wl,--as-needed")

install(TARGETS ${SUT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ru.auroraaihub.sut.desktop DESTINATION share/applications)
install(FILES qml/sut.qml DESTINATION share/${SUT_NAME}/qml)
install(FILES
    ../../qml/shared/style/AppStyle.qml
    ../../qml/shared/style/qmldir
    DESTINATION share/${SUT_NAME}/qml/shared/style)
install(FILES
    ../../qml/shared/components/ActionButton.qml
    ../../qml/shared/components/AppPage.qml
    ../../qml/shared/components/ScreenHeader.qml
    ../../qml/shared/components/Surface.qml
    DESTINATION share/${SUT_NAME}/qml/shared/components)
install(FILES ../../icons/86x86/ru.auroraaihub.aurora_ai_hub.png
    DESTINATION share/icons/hicolor/86x86/apps RENAME ${SUT_NAME}.png)
install(FILES ../../icons/108x108/ru.auroraaihub.aurora_ai_hub.png
    DESTINATION share/icons/hicolor/108x108/apps RENAME ${SUT_NAME}.png)
install(FILES ../../icons/128x128/ru.auroraaihub.aurora_ai_hub.png
    DESTINATION share/icons/hicolor/128x128/apps RENAME ${SUT_NAME}.png)
install(FILES ../../icons/172x172/ru.auroraaihub.aurora_ai_hub.png
    DESTINATION share/icons/hicolor/172x172/apps RENAME ${SUT_NAME}.png)