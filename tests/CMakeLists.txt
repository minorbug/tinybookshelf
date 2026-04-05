find_package(Qt5 REQUIRED COMPONENTS Test)

macro(add_qt_test name)
    set(sources ${ARGN})
    add_executable(${name} ${sources})
    target_link_libraries(${name} PRIVATE Qt5::Test Qt5::Core Qt5::Network Qt5::Multimedia Qt5::Widgets)
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME ${name} COMMAND ${name})
endmacro()

add_qt_test(test_dummy test_dummy.cpp)

add_qt_test(test_configmanager test_configmanager.cpp
    ${CMAKE_SOURCE_DIR}/src/ConfigManager.cpp)

add_qt_test(test_apiclient test_apiclient.cpp
    ${CMAKE_SOURCE_DIR}/src/ApiClient.cpp)

add_qt_test(test_audioengine test_audioengine.cpp
    ${CMAKE_SOURCE_DIR}/src/AudioEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/ApiClient.cpp)

add_qt_test(test_covercache test_covercache.cpp
    ${CMAKE_SOURCE_DIR}/src/CoverCache.cpp)

add_qt_test(test_librarymodel test_librarymodel.cpp
    ${CMAKE_SOURCE_DIR}/src/LibraryModel.cpp
    ${CMAKE_SOURCE_DIR}/src/ApiClient.cpp)

add_qt_test(test_bookmarkmanager test_bookmarkmanager.cpp
    ${CMAKE_SOURCE_DIR}/src/BookmarkManager.cpp)
