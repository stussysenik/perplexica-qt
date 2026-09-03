// Frontend entry — instantiates the Qt/QML app and exposes BackendClient
// to QML as the global "AppState" context property. The QML layer is a pure
// function of AppState.

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <memory>

#include "perplexica/log.h"
#include "backendclient.h"

using namespace perplexica;

int main(int argc, char** argv) {
    perplexica::set_level(perplexica::Level::Info);

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("Perplexica");
    QGuiApplication::setApplicationVersion("1.0.0");

    auto client = std::make_unique<BackendClient>();

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("AppState", client.get());

    engine.loadFromModule("perplexica.frontend", "Main");

    if (engine.rootObjects().isEmpty()) {
        perplexica::error("[frontend] failed to load QML");
        return 1;
    }

    perplexica::info("[frontend] QML loaded — starting event loop");
    return app.exec();
}
