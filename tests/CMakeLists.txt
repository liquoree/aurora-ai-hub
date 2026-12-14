cmake_minimum_required(VERSION 3.14)
project(aurora_core_checks CXX)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
enable_testing()
find_package(Qt5 COMPONENTS Core Network Sql REQUIRED)
set(core "${CMAKE_CURRENT_LIST_DIR}/../core")
add_executable(modelmanager_check unit/modelmanager-check.cpp ${core}/models/ModelManager.cpp
    ${core}/models/ModelManager.h)
target_link_libraries(modelmanager_check Qt5::Core)
add_test(NAME modelmanager COMMAND modelmanager_check)
add_executable(local_chat_check unit/local-chat-check.cpp
    ${core}/models/ModelManager.cpp ${core}/models/ModelManager.h
    ${core}/runtime/RuntimeManager.cpp ${core}/runtime/RuntimeManager.h
    ${core}/runtime/ModelMemory.cpp ${core}/runtime/ModelMemory.h
    ${core}/inference/AiClient.cpp ${core}/inference/AiClient.h
    ${core}/chat/ChatStore.cpp ${core}/chat/ChatStore.h
    ${core}/chat/ChatSession.cpp ${core}/chat/ChatSession.h)
target_link_libraries(local_chat_check Qt5::Core Qt5::Network Qt5::Sql)
add_test(NAME local_chat COMMAND local_chat_check)

add_executable(catalog_check unit/catalog-check.cpp
    ${core}/runtime/ModelMemory.cpp ${core}/runtime/ModelMemory.h
    ${core}/models/HuggingFaceCatalog.cpp ${core}/models/HuggingFaceCatalog.h
    ${core}/models/ModelManager.cpp ${core}/models/ModelManager.h)
target_link_libraries(catalog_check Qt5::Core Qt5::Network)
add_test(NAME catalog COMMAND catalog_check)

add_executable(memory_check unit/memory-check.cpp
    ${core}/runtime/ModelMemory.cpp ${core}/runtime/ModelMemory.h
    ${core}/runtime/RuntimeManager.cpp ${core}/runtime/RuntimeManager.h)
target_link_libraries(memory_check Qt5::Core Qt5::Network)
add_test(NAME memory COMMAND memory_check)
