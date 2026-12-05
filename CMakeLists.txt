cmake_minimum_required(VERSION 3.14)
project(ru.auroraaihub.aurora_ai_hub CXX)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

find_package (Qt5 COMPONENTS Core Network Sql Qml Gui Quick DBus LinguistTools REQUIRED)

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
    core/models/ModelManager.h
    core/models/ModelManager.cpp
    core/runtime/RuntimeManager.h
    core/runtime/RuntimeManager.cpp
    core/inference/AiClient.h
    core/inference/AiClient.cpp
    core/chat/ChatStore.h
    core/chat/ChatStore.cpp
    core/chat/ChatSession.h
    core/chat/ChatSession.cpp
    core/integrations/dbus/ChatApi.h
    core/integrations/dbus/ChatApi.cpp
    qml/${short_name}.qml
    qml/cover/DefaultCoverPage.qml

    qml/features/catalog/CatalogBrowser.qml
    qml/features/chat/ChatComposer.qml
    qml/features/chat/ChatPage.qml
    qml/features/chat/ChatView.qml
    qml/features/models/InstalledModels.qml
    qml/features/models/ImportModelPage.qml
    qml/features/models/ModelHub.qml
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

option(BUILD_MODEL_TESTS "Build ModelManager tests" OFF)
if(BUILD_MODEL_TESTS)
    enable_testing()
    add_executable(modelmanager_check tests/unit/modelmanager-check.cpp core/models/ModelManager.cpp core/models/ModelManager.h)
    target_link_libraries(modelmanager_check Qt5::Core)
    add_test(NAME modelmanager COMMAND modelmanager_check)
endif()

option(BUILD_LOCAL_CHAT_TESTS "Build local runtime and chat checks" OFF)
if(BUILD_LOCAL_CHAT_TESTS)
    enable_testing()
    add_executable(local_chat_check tests/unit/local-chat-check.cpp
        core/models/ModelManager.cpp core/models/ModelManager.h
        core/runtime/RuntimeManager.cpp core/runtime/RuntimeManager.h
        core/inference/AiClient.cpp core/inference/AiClient.h
        core/chat/ChatStore.cpp core/chat/ChatStore.h
        core/chat/ChatSession.cpp core/chat/ChatSession.h)
    target_link_libraries(local_chat_check Qt5::Core Qt5::Network Qt5::Sql)
    add_test(NAME local_chat COMMAND local_chat_check)
endif()

set(CMAKE_SKIP_RPATH FALSE)
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/share/${PROJECT_NAME}/lib")

add_executable(${PROJECT_NAME} ${SOURCES} ${QmFiles})
target_compile_definitions(${PROJECT_NAME} PRIVATE
    AURORA_LLAMA_PATH="${CMAKE_INSTALL_PREFIX}/libexec/${PROJECT_NAME}/llama-server"
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)
target_include_directories(${PROJECT_NAME} PRIVATE
    $<BUILD_INTERFACE:
    ${AURORA_INCLUDE_DIRS}
>)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Quick
    Qt5::Network
    Qt5::Sql
    Qt5::DBus
    ${AURORA_LDFLAGS}
)
target_link_options(${PROJECT_NAME} PRIVATE "-Wl,--as-needed")

include(core/runtime/llama.cmake)

add_executable(ru.auroraaihub.smart_notes examples/smart-notes/main.cpp examples/smart-notes/smart-notes.qrc)
target_link_libraries(ru.auroraaihub.smart_notes PRIVATE Qt5::Quick Qt5::DBus ${AURORA_LDFLAGS})
set_target_properties(ru.auroraaihub.smart_notes PROPERTIES
    INSTALL_RPATH ""
    BUILD_WITH_INSTALL_RPATH FALSE
    SKIP_BUILD_RPATH TRUE
)

install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(TARGETS ru.auroraaihub.smart_notes RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES
    examples/smart-notes/icons/86x86-ru.auroraaihub.smart_notes.png
    DESTINATION share/icons/hicolor/86x86/apps RENAME ru.auroraaihub.smart_notes.png)
install(FILES
    examples/smart-notes/icons/108x108-ru.auroraaihub.smart_notes.png
    DESTINATION share/icons/hicolor/108x108/apps RENAME ru.auroraaihub.smart_notes.png)
install(FILES
    examples/smart-notes/icons/128x128-ru.auroraaihub.smart_notes.png
    DESTINATION share/icons/hicolor/128x128/apps RENAME ru.auroraaihub.smart_notes.png)
install(FILES
    examples/smart-notes/icons/172x172-ru.auroraaihub.smart_notes.png
    DESTINATION share/icons/hicolor/172x172/apps RENAME ru.auroraaihub.smart_notes.png)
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

install(FILES ${PROJECT_NAME}.desktop examples/smart-notes/ru.auroraaihub.smart_notes.desktop
    DESTINATION share/applications
)

# дополнительные ресурсы для дерева проекта в aurora ide
file(GLOB_RECURSE IconFiles "${CMAKE_CURRENT_SOURCE_DIR}/icons/*.png" "${CMAKE_CURRENT_SOURCE_DIR}/examples/smart-notes/icons/*.png")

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
