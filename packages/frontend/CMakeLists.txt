# Qt/QML frontend — built with Qt6::Quick via qt_add_qml_module.
# Requires Qt 6.4+ dev packages (qt6-base-dev, qt6-declarative-dev).

find_package(Qt6 6.4 REQUIRED COMPONENTS Quick)

qt_standard_project_setup()

set(QML_SOURCES
    ui/Main.qml
    ui/App.qml
    ui/Sidebar.qml
    ui/Chat.qml
    ui/MessageBox.qml
    ui/MessageInput.qml
    ui/MessageSources.qml
    ui/Discover.qml
    ui/Library.qml
    ui/Settings.qml
    ui/Theme.qml
    ui/Widgets/WeatherWidget.qml
    ui/Widgets/StockWidget.qml
    ui/Widgets/NewsWidget.qml
)

qt_add_executable(perplexica_ui
    src/main.cpp
    src/backendclient.cpp
)

qt_add_qml_module(perplexica_ui
    URI perplexica.frontend
    VERSION 1.0
    QML_FILES ${QML_SOURCES}
)

target_link_libraries(perplexica_ui PRIVATE
    Qt6::Quick
    perplexica::core
    nlohmann_json::nlohmann_json
)

target_compile_features(perplexica_ui PRIVATE cxx_std_23)
