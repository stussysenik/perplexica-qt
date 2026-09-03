// BackendClient implementation — state + QNetworkAccessManager SSE transport.

#include "backendclient.h"

#include <nlohmann/json.hpp>

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

#include <cstdlib>
#include <string>

#include "perplexica/log.h"

using json = nlohmann::json;

namespace perplexica {

namespace {

QString envOr(const char* name, std::string_view fallback) {
    if (auto* v = std::getenv(name)) return QString::fromUtf8(v);
    return QString::fromUtf8(fallback.data(), static_cast<int>(fallback.size()));
}

QString chatEndpoint(const QString& base) {
    return (base.endsWith('/') ? base.left(base.size() - 1) : base) + "/api/chat";
}

} // namespace

BackendClient::BackendClient(QObject* parent)
    : QObject(parent)
    , backendUrl_(envOr("PERPLEXICA_BACKEND", "http://localhost:3000"))
    , net_(std::make_unique<QNetworkAccessManager>(this)) {
    perplexica::info(std::format("[frontend] backend: {}", backendUrl_.toStdString()));
    healthCheck();
}

BackendClient::~BackendClient() {
    if (stream_) {
        stream_->abort();
        stream_->deleteLater();
    }
}

void BackendClient::setDarkTheme(bool dark) {
    if (darkTheme_ == dark) return;
    darkTheme_ = dark;
    emit darkThemeChanged();
}

void BackendClient::setCurrentView(const QString& view) {
    if (currentView_ == view) return;
    currentView_ = view;
    emit currentViewChanged();
}

void BackendClient::setActiveChatId(const QString& id) {
    if (activeChatId_ == id) return;
    activeChatId_ = id;
    emit activeChatIdChanged();
}

// ── Health check ──────────────────────────────────────────────────────────

void BackendClient::healthCheck() {
    auto* reply = net_->get(QNetworkRequest(QUrl(backendUrl_ + "/api/health")));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const bool ok = reply->error() == QNetworkReply::NoError;
        reply->deleteLater();
        if (connected_ == ok) return;
        connected_ = ok;
        emit connectedChanged();
        perplexica::info(std::format("[frontend] backend health: {}", ok ? "ok" : "unreachable"));
    });
}

// ── SSE chat stream ───────────────────────────────────────────────────────

void BackendClient::sendMessage(const QString& text) {
    if (stream_) {
        stream_->abort();
        stream_->deleteLater();
        stream_ = nullptr;
    }
    readBuffer_.clear();

    json body = {
        {"content", text.toStdString()},
        {"chatId", activeChatId_.toStdString()},
        {"optimizationMode", "balanced"},
    };
    if (!activeChatId_.isEmpty()) {
        body["messageId"] = activeChatId_.toStdString();
    }

    QNetworkRequest req(QUrl(chatEndpoint(backendUrl_)));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("Accept", "text/event-stream");

    stream_ = net_->post(req, QByteArray::fromStdString(body.dump()));
    connect(stream_, &QNetworkReply::readyRead, this, &BackendClient::onReadyRead);
    connect(stream_, &QNetworkReply::finished, this, &BackendClient::onStreamFinished);

    perplexica::info(std::format("[frontend] streaming chat: {}", text.toStdString()));
}

void BackendClient::onReadyRead() {
    if (!stream_) return;
    readBuffer_ += stream_->readAll();
    parseBuffer();
}

void BackendClient::parseBuffer() {
    // SSE: events are separated by a blank line; we care about "data:" lines.
    int lineEnd = 0;
    while ((lineEnd = readBuffer_.indexOf('\n')) != -1) {
        QString line = readBuffer_.left(lineEnd);
        readBuffer_.remove(0, lineEnd + 1);
        if (!line.isEmpty() && line.endsWith('\r')) line.chop(1);

        if (line.startsWith("data:")) {
            QString payload = line.mid(5).trimmed();
            if (payload == "[DONE]") {
                emit done();
                continue;
            }
            try {
                auto j = json::parse(payload.toStdString());
                if (j.contains("content") && j["content"].is_string()) {
                    emit delta(QString::fromStdString(j["content"].get<std::string>()));
                }
                if (j.contains("sources") && j["sources"].is_array()) {
                    QVariantList out;
                    for (auto const& s : j["sources"]) {
                        QVariantMap m;
                        m["title"] = QString::fromStdString(s.value("title", ""));
                        m["url"] = QString::fromStdString(s.value("url", ""));
                        m["index"] = QString::number(out.size() + 1);
                        out.push_back(m);
                    }
                    emit sources(out);
                }
            } catch (json::exception const& e) {
                perplexica::warn(std::format("[frontend] sse parse error: {}", e.what()));
            }
        }
    }
}

void BackendClient::onStreamFinished() {
    if (stream_) {
        stream_->deleteLater();
        stream_ = nullptr;
    }
    emit done();
}

// ── Other API calls ───────────────────────────────────────────────────────

void BackendClient::openChat(const QString& id) {
    setActiveChatId(id);
    setCurrentView("chat");
}

void BackendClient::refreshDiscover() {
    auto* reply = net_->get(QNetworkRequest(QUrl(backendUrl_ + "/api/discover")));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QVariantList items;
        if (reply->error() == QNetworkReply::NoError) {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto arr = doc.object().value("data").toArray();
            for (auto const& v : arr) {
                auto o = v.toObject();
                QVariantMap m;
                m["title"] = o.value("title").toString();
                m["snippet"] = o.value("snippet").toString();
                m["url"] = o.value("url").toString();
                items.push_back(m);
            }
        }
        reply->deleteLater();
        emit discoverItems(items);
    });
}

void BackendClient::refreshLibrary() {
    auto* reply = net_->get(QNetworkRequest(QUrl(backendUrl_ + "/api/library")));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QVariantList chats;
        if (reply->error() == QNetworkReply::NoError) {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto arr = doc.isArray() ? doc.array() : doc.object().value("data").toArray();
            for (auto const& v : arr) {
                auto o = v.toObject();
                QVariantMap m;
                m["id"] = o.value("id").toString();
                m["title"] = o.value("title").toString();
                m["date"] = o.value("updatedAt").toString();
                chats.push_back(m);
            }
        }
        reply->deleteLater();
        emit libraryChats(chats);
    });
}

void BackendClient::saveSettings(const QVariantMap& settings) {
    QJsonObject obj;
    for (auto it = settings.begin(); it != settings.end(); ++it) {
        obj.insert(it.key(), QJsonValue::fromVariant(it.value()));
    }
    QNetworkRequest req(QUrl(backendUrl_ + "/api/settings"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    auto* reply = net_->put(req, QJsonDocument(obj).toJson());
    connect(reply, &QNetworkReply::finished, this, [reply]() {
        reply->deleteLater();
        perplexica::info("[frontend] settings saved");
    });
}

} // namespace perplexica
