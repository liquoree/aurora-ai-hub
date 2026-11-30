cmake_minimum_required(VERSION 3.5)
project(ru.auroraaihub.aurora_ai_hub CXX)

find_package (Qt5 COMPONENTS Core Network Qml Gui Quick LinguistTools REQUIRED)

include(FindPkgConfig)
pkg_search_module(AURORA auroraapp REQUIRED)
pkg_search_module(AURORA auroraapp_i18n REQUIRED)

set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)


set(short_name aurora-ai-hub)

file(GLOB TsFiles "translations/*.ts")
qt5_add_translation(QmFiles ${TsFiles})

set(SOURCES
    src/main.cpp
    qml/${short_name}.qml
    qml/cover/DefaultCoverPage.qml

    qml/features/catalog/CatalogBrowser.qml
    qml/features/chat/ChatComposer.qml
    qml/features/chat/ChatPage.qml
    qml/features/chat/ChatView.qml
    qml/features/models/InstalledModels.qml
    qml/features/models/ModelPage.qml
    qml/features/models/ModelsPage.qml
    qml/features/settings/SettingsPage.qml

    qml/mocks/MockHub.qml
    qml/mocks/MockState.js
    qml/shared/components/ActionButton.qml
    qml/shared/components/AppPage.qml
    qml/shared/components/MetricTile.qml
    qml/shared/components/ModelRow.qml
    qml/shared/components/Notice.qml
    qml/shared/components/ScreenHeader.qml
    qml/shared/components/SearchBox.qml
    qml/shared/components/SegmentControl.qml
    qml/shared/components/SendButton.qml
    qml/shared/components/StatusPill.qml
    qml/shared/components/Surface.qml
    qml/shared/style/AppStyle.qml
    qml/shared/style/qmldir
)

set(CMAKE_SKIP_RPATH FALSE)
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/share/${PROJECT_NAME}/lib")

add_executable(${PROJECT_NAME} ${SOURCES} ${QmFiles})
target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)
target_include_directories(${PROJECT_NAME} PRIVATE
    $<BUILD_INTERFACE:
    ${AURORA_INCLUDE_DIRS}
>)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Quick
    ${AURORA_LDFLAGS}
)

install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY qml
    DESTINATION share/${PROJECT_NAME}
    FILES_MATCHING
    PATTERN "*.qml"
    PATTERN "*.js"
    PATTERN "*.png"
    PATTERN "*.svg"
    PATTERN "qmldir"
)

foreach(_file IN LISTS QmFiles)
    get_filename_component(_filename "${_file}" NAME)
    string(REPLACE "${short_name}" "${PROJECT_NAME}" _full_filename "${_filename}")
    install(FILES ${_file} DESTINATION share/${PROJECT_NAME}/translations RENAME ${_full_filename})
endforeach()

set(IconSize 86x86 108x108 128x128 172x172)
foreach(_size IN LISTS IconSize)
    install(FILES icons/${_size}/${PROJECT_NAME}.png DESTINATION share/icons/hicolor/${_size}/apps)
endforeach()

install(FILES ${PROJECT_NAME}.desktop
    DESTINATION share/applications
)

# дополнительные ресурсы для дерева проекта в aurora ide
file(GLOB_RECURSE IconFiles "${CMAKE_CURRENT_SOURCE_DIR}/icons/*.png")

add_custom_target(distfiles
    SOURCES
        ${PROJECT_NAME}.desktop
        rpm/${PROJECT_NAME}.spec
        rpm/ru.auroraaihub.aurora-ai-hub.changes.in
        rpm/ru.auroraaihub.aurora-ai-hub.changes.run.in
        ${TsFiles}
        ${IconFiles})

file(WRITE "${CMAKE_BINARY_DIR}/QtCreatorDeployment.txt"
    "${CMAKE_INSTALL_PREFIX}
${CMAKE_BINARY_DIR}/${PROJECT_NAME}:bin
")
