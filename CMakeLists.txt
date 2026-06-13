cmake_minimum_required(VERSION 3.16)

project(NekoCom VERSION 0.1.0 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE MinSizeRel CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 5.15 REQUIRED COMPONENTS Widgets SerialPort Test)

include(CheckIPOSupported)
check_ipo_supported(RESULT NEKOCOM_IPO_SUPPORTED OUTPUT NEKOCOM_IPO_ERROR LANGUAGES CXX)
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag("-Oz" NEKOCOM_OZ_SUPPORTED)

# ── Module source lists (used by both app and tests) ──────────────────────────

set(SRC_APP_SETTINGS       src/app/AppSettings.cpp src/app/AppSettings.h)
set(SRC_SESSION_STORE      src/app/SessionStore.cpp src/app/SessionStore.h)

set(SRC_BOUNDED_TEXT_LIST   src/core/BoundedTextList.cpp src/core/BoundedTextList.h)
set(SRC_BYTE_FORMAT        src/core/ByteFormat.cpp src/core/ByteFormat.h)
set(SRC_CONNECTION_UI_STATE src/core/ConnectionUiState.cpp src/core/ConnectionUiState.h)
set(SRC_FILE_SEND_FLOW     src/core/FileSendFlow.cpp src/core/FileSendFlow.h)
set(SRC_FILE_TRANSFER_MANAGER src/core/FileTransferManager.cpp src/core/FileTransferManager.h)
set(SRC_LINE_STATE_FLOW    src/core/LineStateFlow.cpp src/core/LineStateFlow.h)
set(SRC_LOG_SETTINGS_FLOW  src/core/LogSettingsFlow.cpp src/core/LogSettingsFlow.h)
set(SRC_LOG_WRITER         src/core/LogWriter.cpp src/core/LogWriter.h)
set(SRC_RECENT_FILE_QUEUE  src/core/RecentFileQueue.cpp src/core/RecentFileQueue.h)
set(SRC_SERIAL_CONNECTION_FLOW src/core/SerialConnectionFlow.cpp src/core/SerialConnectionFlow.h)
set(SRC_SERIAL_CONTROLLER  src/core/SerialController.cpp src/core/SerialController.h)
set(SRC_SERIAL_WRITE_FLOW  src/core/SerialWriteFlow.cpp src/core/SerialWriteFlow.h)
set(SRC_SEND_PAYLOAD_BUILDER src/core/SendPayloadBuilder.cpp src/core/SendPayloadBuilder.h)
set(SRC_SESSION_ACTION_FLOW src/core/SessionActionFlow.cpp src/core/SessionActionFlow.h)
set(SRC_SESSION_MODEL      src/core/SessionModel.cpp src/core/SessionModel.h)
set(SRC_TERMINAL_ACTION_FLOW src/core/TerminalActionFlow.cpp src/core/TerminalActionFlow.h)
set(SRC_TERMINAL_DOCUMENT  src/core/TerminalDocument.cpp src/core/TerminalDocument.h)

set(SRC_FILE_TRANSFER_PANEL src/ui/FileTransferPanel.cpp src/ui/FileTransferPanel.h)
set(SRC_LOG_PANEL          src/ui/LogPanel.cpp src/ui/LogPanel.h)
set(SRC_SEND_PANEL         src/ui/SendPanel.cpp src/ui/SendPanel.h)
set(SRC_SERIAL_TOOLBAR     src/ui/SerialToolbar.cpp src/ui/SerialToolbar.h)
set(SRC_STATUS_PANEL       src/ui/StatusPanel.cpp src/ui/StatusPanel.h)
set(SRC_SESSION_PANEL      src/ui/SessionPanel.cpp src/ui/SessionPanel.h)
set(SRC_SETTINGS_DIALOG    src/ui/SettingsDialog.cpp src/ui/SettingsDialog.h)
set(SRC_TERMINAL_PANEL     src/ui/TerminalPanel.cpp src/ui/TerminalPanel.h)
set(SRC_TERMINAL_RENDERER  src/ui/TerminalRenderer.cpp src/ui/TerminalRenderer.h)
set(SRC_MAIN_WINDOW        src/ui/MainWindow.cpp src/ui/MainWindow.h)

# ── Main executable ───────────────────────────────────────────────────────────

add_executable(nekocom
    src/main.cpp
    ${SRC_APP_SETTINGS}
    ${SRC_SESSION_STORE}
    ${SRC_BOUNDED_TEXT_LIST}
    ${SRC_BYTE_FORMAT}
    ${SRC_CONNECTION_UI_STATE}
    ${SRC_FILE_SEND_FLOW}
    ${SRC_FILE_TRANSFER_MANAGER}
    ${SRC_LINE_STATE_FLOW}
    ${SRC_LOG_SETTINGS_FLOW}
    ${SRC_LOG_WRITER}
    ${SRC_RECENT_FILE_QUEUE}
    ${SRC_SERIAL_CONNECTION_FLOW}
    ${SRC_SERIAL_CONTROLLER}
    ${SRC_SERIAL_WRITE_FLOW}
    ${SRC_SEND_PAYLOAD_BUILDER}
    ${SRC_SESSION_ACTION_FLOW}
    ${SRC_SESSION_MODEL}
    ${SRC_TERMINAL_ACTION_FLOW}
    ${SRC_TERMINAL_DOCUMENT}
    ${SRC_FILE_TRANSFER_PANEL}
    ${SRC_LOG_PANEL}
    ${SRC_SEND_PANEL}
    ${SRC_SERIAL_TOOLBAR}
    ${SRC_STATUS_PANEL}
    ${SRC_SESSION_PANEL}
    ${SRC_SETTINGS_DIALOG}
    ${SRC_TERMINAL_PANEL}
    ${SRC_TERMINAL_RENDERER}
    ${SRC_MAIN_WINDOW}
)

target_include_directories(nekocom PRIVATE src/app src/core src/ui)
target_link_libraries(nekocom PRIVATE Qt5::Widgets Qt5::SerialPort)

# ── Build optimizations ───────────────────────────────────────────────────────

if(NEKOCOM_IPO_SUPPORTED)
    set_property(TARGET nekocom PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
    set_property(TARGET nekocom PROPERTY INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL TRUE)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(nekocom PRIVATE
        $<$<AND:$<CONFIG:MinSizeRel>,$<BOOL:${NEKOCOM_OZ_SUPPORTED}>>:-Oz>
        $<$<CONFIG:MinSizeRel>:-ffunction-sections -fdata-sections>
        $<$<CONFIG:MinSizeRel>:-fmerge-all-constants -fno-plt>
        $<$<CONFIG:MinSizeRel>:-fno-pie>
        $<$<CONFIG:MinSizeRel>:-fvisibility=hidden -fvisibility-inlines-hidden>
        $<$<CONFIG:MinSizeRel>:-fno-exceptions -fno-rtti -fno-unwind-tables -fno-asynchronous-unwind-tables>
        $<$<CONFIG:MinSizeRel>:-fno-stack-protector>
    )
    target_link_options(nekocom PRIVATE
        $<$<CONFIG:MinSizeRel>:-fmerge-all-constants -fno-plt>
        $<$<CONFIG:MinSizeRel>:-Wl,--as-needed>
        $<$<CONFIG:MinSizeRel>:-Wl,--build-id=none>
        $<$<CONFIG:MinSizeRel>:-Wl,--discard-sframe>
        $<$<CONFIG:MinSizeRel>:-Wl,--gc-sections>
        $<$<CONFIG:MinSizeRel>:-Wl,--no-eh-frame-hdr>
        $<$<CONFIG:MinSizeRel>:-Wl,-z,noseparate-code>
        $<$<CONFIG:MinSizeRel>:-Wl,-z,norelro>
        $<$<CONFIG:MinSizeRel>:-no-pie>
    )
endif()

set_target_properties(nekocom PROPERTIES
    AUTOMOC OFF
    OUTPUT_NAME "NekoCom"
)

# ── Stripped binary ───────────────────────────────────────────────────────────

if(CMAKE_STRIP AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_custom_target(nekocom_stripped
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:nekocom> $<TARGET_FILE_DIR:nekocom>/NekoCom.stripped
        COMMAND ${CMAKE_STRIP}
            --strip-all --strip-section-headers
            --remove-section=.comment
            --remove-section=.note.gnu.build-id
            --remove-section=.note.ABI-tag
            --remove-section=.note.gnu.property
            --remove-section=.eh_frame_hdr
            --remove-section=.eh_frame
            --remove-section=.sframe
            $<TARGET_FILE_DIR:nekocom>/NekoCom.stripped
        DEPENDS nekocom
        COMMENT "Creating stripped compact NekoCom binary"
        VERBATIM
    )
elseif(CMAKE_STRIP)
    add_custom_target(nekocom_stripped
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:nekocom> $<TARGET_FILE_DIR:nekocom>/NekoCom.stripped
        COMMAND ${CMAKE_STRIP} $<TARGET_FILE_DIR:nekocom>/NekoCom.stripped
        DEPENDS nekocom
        COMMENT "Creating stripped compact NekoCom binary"
        VERBATIM
    )
endif()

# ── Tests ─────────────────────────────────────────────────────────────────────

enable_testing()

function(add_nekocom_test target)
    set(multiValueArgs SOURCES INCLUDES LIBS)
    cmake_parse_arguments(TEST_TARGET "" "" "${multiValueArgs}" ${ARGN})
    add_executable(${target} ${TEST_TARGET_SOURCES})
    target_include_directories(${target} PRIVATE ${TEST_TARGET_INCLUDES})
    target_link_libraries(${target} PRIVATE Qt5::Test ${TEST_TARGET_LIBS})
    add_test(NAME ${target} COMMAND ${target})
endfunction()

# Core tests
add_nekocom_test(serial_controller_test
    SOURCES tests/SerialControllerTest.cpp ${SRC_SERIAL_CONTROLLER}
    INCLUDES src/core
    LIBS Qt5::SerialPort util
)
add_nekocom_test(serial_connection_flow_test
    SOURCES tests/SerialConnectionFlowTest.cpp ${SRC_SERIAL_CONNECTION_FLOW} src/core/SerialController.h
    INCLUDES src/core
    LIBS Qt5::SerialPort
)
add_nekocom_test(serial_write_flow_test
    SOURCES tests/SerialWriteFlowTest.cpp ${SRC_SERIAL_WRITE_FLOW}
    INCLUDES src/core
)
add_nekocom_test(file_send_flow_test
    SOURCES tests/FileSendFlowTest.cpp ${SRC_BYTE_FORMAT} ${SRC_FILE_SEND_FLOW}
    INCLUDES src/core
)
add_nekocom_test(connection_ui_state_test
    SOURCES tests/ConnectionUiStateTest.cpp ${SRC_BYTE_FORMAT} ${SRC_CONNECTION_UI_STATE} ${SRC_SESSION_MODEL} src/core/SerialController.h
    INCLUDES src/core
    LIBS Qt5::SerialPort
)
add_nekocom_test(line_state_flow_test
    SOURCES tests/LineStateFlowTest.cpp ${SRC_LINE_STATE_FLOW}
    INCLUDES src/core
)
add_nekocom_test(session_action_flow_test
    SOURCES tests/SessionActionFlowTest.cpp ${SRC_SESSION_ACTION_FLOW}
    INCLUDES src/core
)
add_nekocom_test(session_model_test
    SOURCES tests/SessionModelTest.cpp ${SRC_SESSION_MODEL} src/core/SerialController.h
    INCLUDES src/core
    LIBS Qt5::SerialPort
)
add_nekocom_test(terminal_action_flow_test
    SOURCES tests/TerminalActionFlowTest.cpp ${SRC_TERMINAL_ACTION_FLOW}
    INCLUDES src/core
)
add_nekocom_test(terminal_document_test
    SOURCES tests/TerminalDocumentTest.cpp ${SRC_BYTE_FORMAT} ${SRC_TERMINAL_DOCUMENT}
    INCLUDES src/core
)
add_nekocom_test(byte_format_test
    SOURCES tests/ByteFormatTest.cpp ${SRC_BYTE_FORMAT}
    INCLUDES src/core
)
add_nekocom_test(send_payload_builder_test
    SOURCES tests/SendPayloadBuilderTest.cpp ${SRC_BYTE_FORMAT} ${SRC_SEND_PAYLOAD_BUILDER}
    INCLUDES src/core
)
add_nekocom_test(recent_file_queue_test
    SOURCES tests/RecentFileQueueTest.cpp ${SRC_RECENT_FILE_QUEUE}
    INCLUDES src/core
)
add_nekocom_test(bounded_text_list_test
    SOURCES tests/BoundedTextListTest.cpp ${SRC_BOUNDED_TEXT_LIST}
    INCLUDES src/core
)
add_nekocom_test(log_writer_test
    SOURCES tests/LogWriterTest.cpp ${SRC_BYTE_FORMAT} ${SRC_LOG_WRITER} ${SRC_TERMINAL_DOCUMENT}
    INCLUDES src/core
)
add_nekocom_test(log_settings_flow_test
    SOURCES tests/LogSettingsFlowTest.cpp ${SRC_LOG_SETTINGS_FLOW}
    INCLUDES src/core
)
add_nekocom_test(file_transfer_manager_test
    SOURCES tests/FileTransferManagerTest.cpp ${SRC_BYTE_FORMAT} ${SRC_FILE_TRANSFER_MANAGER}
    INCLUDES src/core
)

# App tests
add_nekocom_test(app_settings_test
    SOURCES tests/AppSettingsTest.cpp ${SRC_APP_SETTINGS} ${SRC_BOUNDED_TEXT_LIST} src/core/SerialController.h
    INCLUDES src/app src/core
    LIBS Qt5::Widgets Qt5::SerialPort
)
add_nekocom_test(session_store_test
    SOURCES tests/SessionStoreTest.cpp ${SRC_APP_SETTINGS} ${SRC_SESSION_STORE} ${SRC_BOUNDED_TEXT_LIST} ${SRC_SESSION_MODEL} src/core/SerialController.h
    INCLUDES src/app src/core
    LIBS Qt5::Widgets Qt5::SerialPort
)

# UI tests
add_nekocom_test(send_panel_test
    SOURCES tests/SendPanelTest.cpp ${SRC_BOUNDED_TEXT_LIST} ${SRC_BYTE_FORMAT} ${SRC_RECENT_FILE_QUEUE} ${SRC_SEND_PAYLOAD_BUILDER} ${SRC_SEND_PANEL} src/app/AppSettings.h
    INCLUDES src/app src/core src/ui
    LIBS Qt5::Widgets Qt5::SerialPort
)
add_nekocom_test(serial_toolbar_test
    SOURCES tests/SerialToolbarTest.cpp ${SRC_SERIAL_TOOLBAR} src/core/SerialController.h
    INCLUDES src/core src/ui
    LIBS Qt5::Widgets Qt5::SerialPort
)
add_nekocom_test(log_panel_test
    SOURCES tests/LogPanelTest.cpp ${SRC_LOG_PANEL}
    INCLUDES src/ui src/core
    LIBS Qt5::Widgets
)
add_nekocom_test(status_panel_test
    SOURCES tests/StatusPanelTest.cpp ${SRC_STATUS_PANEL}
    INCLUDES src/ui src/core
    LIBS Qt5::Widgets
)
add_nekocom_test(file_transfer_panel_test
    SOURCES tests/FileTransferPanelTest.cpp ${SRC_BYTE_FORMAT} ${SRC_FILE_TRANSFER_PANEL}
    INCLUDES src/core src/ui
    LIBS Qt5::Widgets
)
