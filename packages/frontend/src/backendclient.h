// BackendClient — the single source of truth the QML UI binds to.
// Owns app state (current view, active chat, theme, connection) and the
// HTTP/SSE transport to the perplexica server. Exposed to QML as the global
// "AppState" context property, replacing the Slint AppState global.
//
// SSE is handled incrementally: each readyRead() chunk is appended to a
// buffer, split on newlines, and "data:" lines are parsed as JSON and
// forwarded as delta / sources / done signals.

#pragma once

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include <memory>

class QNetworkAccessManager;
class QNetworkReply;

namespace perplexica {

class BackendClient : public QObject {
    Q_OBJECT

    // ── App state (was the Slint AppState global) ───────────────────────
    Q_PROPERTY(QString backendUrl READ backendUrl CONSTANT)
    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY darkThemeChanged)
    Q_PROPERTY(QString currentView READ currentView WRITE setCurrentView NOTIFY currentViewChanged)
    Q_PROPERTY(QString activeChatId READ activeChatId WRITE setActiveChatId NOTIFY activeChatIdChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)

public:
    explicit BackendClient(QObject* parent = nullptr);
    ~BackendClient() override;

    QString backendUrl() const { return backendUrl_; }
    bool darkTheme() const { return darkTheme_; }
    QString currentView() const { return currentView_; }
    QString activeChatId() const { return activeChatId_; }
    bool connected() const { return connected_; }

    void setDarkTheme(bool dark);
    void setCurrentView(const QString& view);
    void setActiveChatId(const QString& id);

public slots:
    // Send a chat message; opens an SSE stream to /api/chat.
    void sendMessage(const QString& text);
    // Load a chat into the active view.
    void openChat(const QString& id);
    // Fetch trending news for the Discover view.
    void refreshDiscover();
    // Fetch past conversations for the Library view.
    void refreshLibrary();
    // Persist settings to /api/settings.
    void saveSettings(const QVariantMap& settings);

signals:
    void darkThemeChanged();
    void currentViewChanged();
    void activeChatIdChanged();
    void connectedChanged();

    // A streaming text delta from the assistant.
    void delta(const QString& text);
    // The stream finished.
    void done();
    // A list of source citations (QVariantList of QVariantMap).
    void sources(const QVariantList& sources);
    // Discover items loaded (QVariantList of QVariantMap).
    void discoverItems(const QVariantList& items);
    // Library chats loaded (QVariantList of QVariantMap).
    void libraryChats(const QVariantList& chats);

private slots:
    void onReadyRead();
    void onStreamFinished();

private:
    void healthCheck();
    void parseBuffer();

    QString backendUrl_;
    bool darkTheme_ = true;
    QString currentView_ = "chat";
    QString activeChatId_;
    bool connected_ = false;

    std::unique_ptr<QNetworkAccessManager> net_;
    QNetworkReply* stream_ = nullptr;
    QString readBuffer_;
};

} // namespace perplexica
