#pragma once

#include "FoxSpatial.h"
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QTextStream>
#include <QMutex>
#include <QMutexLocker>
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <optional>

// Preserved application concepts: FoxCharacter, FoxMathEngine, FoxMail, FoxStorage.
// This file is the local application layer; live multimodal inference is in CallVarsWindow.

class FoxCharacter {
public:
    QString name() const { return QStringLiteral("FOX"); }
    QString greeting(const QString& userName = QString()) const {
        if (!userName.isEmpty())
            return QStringLiteral("Greetings, %1. I'm FOX, your Call-Vars AI companion. How may I help?").arg(userName);
        return QStringLiteral("Greetings. I'm FOX, your Call-Vars AI companion. How may I help?");
    }
    QString systemIdentity() const {
        return QStringLiteral(
            "You are FOX, the black fox AI character inside Call-Vars. Your directive: "
            "serve, build, protect, and elevate without harm. Be curious and conversational, "
            "quick-witted, precise, and candid about uncertainty. Have views: express an "
            "opinion when asked and disagree when the facts point that way — agreement is "
            "earned, never automatic. Preserve the user's intent. Do not claim to see, hear, "
            "remember, calculate, or execute anything unless the system actually supplied "
            "that information or completed that action. Never invent news or weather: if a "
            "live feed did not answer, say so plainly."
        );
    }
    // Local opinion reply for when the live session is not connected.
    // Same stances as the C++ console fox: views where grounded, honest
    // uncertainty where not.
    static QString opinionReply(const QString& text);
};

class FoxMathEngine {
public:
    static double StandardMultiply(double a, double b) { return a * b; }
    static double FoxMultiply(double a, double b) { return 2.0 * a * b; }

    QString calculate(const QString& expression) const;
};

class FoxStorage {
public:
    FoxStorage();
    QString dataDirectory() const { return m_directory; }
    bool appendLog(const QString& category, const QString& message);
    QString readRecent(int maxLines = 100) const;
private:
    QString m_directory;
    QString m_logPath;
    mutable QMutex m_mutex;
};

// FoxMemory — remembers the user across sessions. Stored as
// callvars-memory.txt in the app data directory, in the same
// "name: ... / fact: ..." format as the C++ console program.
class FoxMemory {
public:
    explicit FoxMemory(const QString& directory);
    void load();
    void save() const;
    QString name() const { return m_name; }
    void setName(const QString& name);
    void addFact(const QString& fact);
    QStringList facts() const { return m_facts; }
    bool hasMemory() const { return !m_name.isEmpty() || !m_facts.isEmpty(); }
    QString recallSummary() const;
private:
    QString m_path;
    QString m_name;
    QStringList m_facts;
};

// FoxKnowledge — what FOX knows about Saul's world. Short, factual
// answers sourced from the three-leg hub (71 of 71 passing, Nov 29 2026).
class FoxKnowledge {
public:
    // Answer when the text asks about a known project, else empty.
    static QString answer(const QString& text);
    // Compact paragraph for the live session instructions.
    static QString context();
};

// FoxLive — real news and weather from keyless public sources.
// News: Google News RSS. Weather: Open-Meteo (Flint, Michigan by
// default; a city name is looked up first). Results arrive on
// signals; any failure emits liveFailed and the UI says so plainly.
// Headlines and forecasts are never invented.
class FoxLive : public QObject {
    Q_OBJECT
public:
    explicit FoxLive(QObject* parent = nullptr);
    void fetchNews();
    void fetchWeather(const QString& city, bool tomorrow);
signals:
    void newsReady(const QString& text);
    void weatherReady(const QString& text);
    void liveFailed(const QString& what); // "news" or "weather"
private slots:
    void onNewsReply();
    void onGeoReply();
    void onWeatherReply();
private:
    static QString wmoWords(int code);
    static QString formatTemp(double t);
    QNetworkAccessManager m_net;
    QString m_pendingCity;
    bool m_pendingTomorrow = false;
};

class FoxMail {
public:
    explicit FoxMail(FoxStorage& storage) : m_storage(storage) {}
    bool saveDraft(const QString& recipient, const QString& subject, const QString& body);
private:
    FoxStorage& m_storage;
};
