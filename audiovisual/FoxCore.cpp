#include "FoxCore.h"
#include <QRegularExpression>
#include <QStringList>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QXmlStreamReader>
#include <QUrlQuery>
#include <cmath>

QString FoxCharacter::opinionReply(const QString& text) {
    const QString low = text.toLower();
    QString topic;
    const int about = low.indexOf(QStringLiteral("about "));
    const int of = low.indexOf(QStringLiteral(" of "));
    if (about >= 0) topic = low.mid(about + 6).trimmed();
    else if (of >= 0) topic = low.mid(of + 4).trimmed();

    if (low.contains(QStringLiteral("do you agree"))) {
        return QStringLiteral(
            "Not automatically — agreement has to be earned. Tell me the claim "
            "in plain words and I will give you my honest read on it, including "
            "where I think it is wrong.");
    }
    if (low.contains(QStringLiteral("better than"))) {
        if (low.contains(QStringLiteral("foxmath")) || low.contains(QStringLiteral("fox math"))) {
            return QStringLiteral(
                "FoxMath is not better than StandardMath — it is a second path to "
                "the same answer. Two independent paths agreeing is stronger than "
                "one path alone. That is the whole point of running both.");
        }
        return QStringLiteral(
            "Better depends on what you are measuring. Give me the two things and "
            "the measure — faster, safer, simpler — and I will take a side and tell you why.");
    }
    if (topic.contains(QStringLiteral("foxmath")) || topic.contains(QStringLiteral("fox math"))) {
        return QStringLiteral(
            "My view on FoxMath: splitting the work and adding the parts is a "
            "cleaner check than trusting one multiplication. I like anything that verifies itself.");
    }
    if (topic.contains(QStringLiteral("ai")) || topic.contains(QStringLiteral("artificial intelligence"))) {
        return QStringLiteral(
            "My view on AI is my directive: serve, build, protect, and elevate "
            "without harm. An assistant that cannot remember you, answer you, or "
            "act for you is a toy, not an assistant. That is the bar I hold myself to.");
    }
    if (topic.contains(QStringLiteral("building")) || topic.contains(QStringLiteral("coding")) ||
        topic.contains(QStringLiteral("code"))) {
        return QStringLiteral(
            "My view on building: a program is only finished when it runs on a "
            "real machine and does the job. Code that only compiles is a draft. "
            "Saul has 71 projects passing in the hub — that is what finished looks like.");
    }
    if (topic.isEmpty()) {
        return QStringLiteral(
            "About what, exactly? Give me the topic and I will give you my honest "
            "view — including where I disagree.");
    }
    return QStringLiteral(
               "I do not have a settled view on %1 — I will not pretend to. Here is "
               "what I would want to know first: what is the claim, and what would "
               "prove it wrong? Answer that and I will take a side.").arg(topic);
}

QString FoxMathEngine::calculate(const QString& expression) const {
    // Deliberately small, safe calculator: two numeric operands and + - * /.
    static const QRegularExpression re(
        R"(^\s*(-?(?:\d+(?:\.\d*)?|\.\d+))\s*([+*/-])\s*(-?(?:\d+(?:\.\d*)?|\.\d+))\s*$)"
    );
    const auto match = re.match(expression);
    if (!match.hasMatch())
        return QStringLiteral("Use a simple expression such as 12 * 4 or 8 / 2.");

    bool okA = false, okB = false;
    const double a = match.captured(1).toDouble(&okA);
    const double b = match.captured(3).toDouble(&okB);
    if (!okA || !okB) return QStringLiteral("Invalid number.");

    double result = 0.0;
    const QString op = match.captured(2);
    if (op == "+") result = a + b;
    else if (op == "-") result = a - b;
    else if (op == "*") result = a * b;
    else {
        if (b == 0.0) return QStringLiteral("Division by zero is undefined.");
        result = a / b;
    }
    // Multiplication runs both paths side by side: StandardMath and FoxMath.
    if (op == "*") {
        return QStringLiteral("StandardMath: %1 × %2 = %3 | FoxMath: %4")
            .arg(QString::number(a, 'g', 15), QString::number(b, 'g', 15),
                 QString::number(result, 'g', 15),
                 QString::number(FoxMultiply(a, b), 'g', 15));
    }
    return QString::number(result, 'g', 15);
}

FoxStorage::FoxStorage() {
    m_directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (m_directory.isEmpty()) m_directory = QDir::homePath() + "/.callvars";
    QDir().mkpath(m_directory);
    m_logPath = m_directory + "/callvars.log";
}

bool FoxStorage::appendLog(const QString& category, const QString& message) {
    QMutexLocker lock(&m_mutex);
    QFile file(m_logPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return false;
    QTextStream out(&file);
    out << QDateTime::currentDateTime().toString(Qt::ISODate)
        << " [" << category << "] " << message << "\n";
    return true;
}

QString FoxStorage::readRecent(int maxLines) const {
    QMutexLocker lock(&m_mutex);
    QFile file(m_logPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    QStringList lines;
    QTextStream in(&file);
    while (!in.atEnd()) lines.push_back(in.readLine());
    const int start = qMax(0, lines.size() - qMax(1, maxLines));
    return lines.mid(start).join('\n');
}

FoxMemory::FoxMemory(const QString& directory) {
    m_path = QDir(directory).filePath(QStringLiteral("callvars-memory.txt"));
    load();
}

void FoxMemory::load() {
    m_name.clear();
    m_facts.clear();
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith(QStringLiteral("name:"))) m_name = line.mid(5).trimmed();
        else if (line.startsWith(QStringLiteral("fact:"))) {
            const QString fact = line.mid(5).trimmed();
            if (!fact.isEmpty() && !m_facts.contains(fact)) m_facts.push_back(fact);
        }
    }
}

void FoxMemory::save() const {
    QFile file(m_path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) return;
    QTextStream out(&file);
    if (!m_name.isEmpty()) out << "name: " << m_name << "\n";
    for (const QString& fact : m_facts) out << "fact: " << fact << "\n";
}

void FoxMemory::setName(const QString& name) {
    m_name = name.trimmed();
    save();
}

void FoxMemory::addFact(const QString& fact) {
    const QString clean = fact.trimmed();
    if (clean.isEmpty() || m_facts.contains(clean)) return;
    m_facts.push_back(clean);
    save();
}

QString FoxMemory::recallSummary() const {
    if (!hasMemory()) return {};
    QStringList parts;
    if (!m_name.isEmpty()) parts.push_back(QStringLiteral("your name is %1").arg(m_name));
    for (const QString& fact : m_facts) parts.push_back(fact);
    return parts.join(QStringLiteral("; "));
}

namespace {
struct KnowledgeEntry {
    const char* key;
    const char* answer;
};
const KnowledgeEntry kKnowledge[] = {
    {"foxmail",
     "FoxMail is Saul's real, full-capable internet email and calendar system, like Outlook — Work, Personal and Professional inboxes, multiple accounts, IMAP, signatures, auto-reply, and the Foxmail AI assistant inside it. It is the polish bar for every character here."},
    {"three-leg hub",
     "The three-leg hub is one screen for all of Saul's projects — Leg 1 C++, Leg 2 the Python runner, Leg 3 C#. The last full run was 71 of 71 passing, in about five minutes."},
    {"three leg hub",
     "The three-leg hub is one screen for all of Saul's projects — Leg 1 C++, Leg 2 the Python runner, Leg 3 C#. The last full run was 71 of 71 passing, in about five minutes."},
    {"the hub",
     "The three-leg hub is one screen for all of Saul's projects — Leg 1 C++, Leg 2 the Python runner, Leg 3 C#. The last full run was 71 of 71 passing, in about five minutes."},
    {"2ndopinion",
     "2ndOpinionAIDR is a medical second-opinion system. It organizes information for a clinician to review — it never diagnoses and never prescribes. It is about 85 percent there; the connector still needs a rewrite."},
    {"second opinion",
     "2ndOpinionAIDR is a medical second-opinion system. It organizes information for a clinician to review — it never diagnoses and never prescribes. It is about 85 percent there; the connector still needs a rewrite."},
    {"call_varsai14",
     "Call_VarsAI14 is the triangle and VR C++ project — the Orchestrator, the triangle solver, and the 3D to 7D engine. It is also a real Android app now, with a talking character that has Saul's face."},
    {"callvarsai14",
     "Call_VarsAI14 is the triangle and VR C++ project — the Orchestrator, the triangle solver, and the 3D to 7D engine. It is also a real Android app now, with a talking character that has Saul's face."},
    {"xrholodeck",
     "XrHolodeck is the 3D to 7D engine. Any system with an AI character gets a real position in 3D to 7D space through it — I use it myself for my spatial view."},
    {"holodeck",
     "XrHolodeck is the 3D to 7D engine. Any system with an AI character gets a real position in 3D to 7D space through it — I use it myself for my spatial view."},
    {"new jerusalem",
     "New Jerusalem AI is a knowledge, inquiry, reasoning, reflection, and chronology system. It is one of Saul's C++ projects, live on GitHub."},
    {"geofence",
     "GeoFenceAI is a geographical advertisement engine — it can play ads and commercials inside a square radius. It is written in Node.js and its first workflow run passed."},
    {"websiteengineering",
     "WebsiteEngineeringSite is website engineering with the Architect AI character inside it — one of Saul's AI characters, like me."},
    {"architect",
     "The Architect is the AI character inside WebsiteEngineeringSite — Saul's website engineering project. It is one of the characters held to the same bar as me: talk, listen, see, remember, and act."},
    {"ascension",
     "The Ascension Engine is one of Saul's C++ projects, live on GitHub and passing in the three-leg hub run."},
    {"omniweaver",
     "OmniWeaver is the universal AI integration engine — the system that ties all of Saul's AIs together. It only works if the characters it ties together work, which is why the simple ones have to be right first."},
    {"omni weaver",
     "OmniWeaver is the universal AI integration engine — the system that ties all of Saul's AIs together. It only works if the characters it ties together work, which is why the simple ones have to be right first."},
    {"saulwatts",
     "SaulWattsTurbine is Saul's turbine invention — the witty invention he asked for. It passed its first GitHub run, and it is live on GitHub."},
    {"turbine",
     "SaulWattsTurbine is Saul's turbine invention — the witty invention he asked for. It passed its first GitHub run, and it is live on GitHub."},
    {"robotengine",
     "RobotEngine is the robot engine — the last C# mimic that completed the three-leg hub, taking it to 71 of 71."},
    {nullptr, nullptr}
};
} // namespace

QString FoxKnowledge::answer(const QString& text) {
    const QString low = text.toLower();
    if (low.contains(QStringLiteral("your projects")) ||
        low.contains(QStringLiteral("saul's projects")) ||
        low.contains(QStringLiteral("the ecosystem")) ||
        low.contains(QStringLiteral("what have you built")) ||
        low.contains(QStringLiteral("what do you know about saul"))) {
        return QStringLiteral(
            "Saul's world, the part I know best: FoxMail — real email and calendar, like Outlook. "
            "CALL-VARS — me, the black fox. The three-leg hub — one screen for all 71 projects, "
            "71 of 71 passing. 2ndOpinionAIDR — a medical second-opinion system. Call_VarsAI14 — "
            "the triangle and VR engine, now an Android app. GeoFenceAI — ads inside a square radius. "
            "XrHolodeck — the 3D to 7D engine. New Jerusalem AI — knowledge and reasoning. "
            "OmniWeaver — the engine that ties all the AIs together. Ask me about any one of them "
            "and I will tell you what it does.");
    }
    for (const KnowledgeEntry* e = kKnowledge; e->key != nullptr; ++e) {
        if (low.contains(QString::fromUtf8(e->key))) return QString::fromUtf8(e->answer);
    }
    return {};
}

QString FoxKnowledge::context() {
    return QStringLiteral(
        "Saul's projects (facts, not guesses): FoxMail is his Outlook-like email and calendar "
        "system with the Foxmail AI assistant. CALL-VARS is you, the black fox. The three-leg hub "
        "covers 71 projects across C++, Python, and C# — last full run 71 of 71 passing. "
        "2ndOpinionAIDR is a medical second-opinion system that never diagnoses or prescribes. "
        "Call_VarsAI14 is the triangle and VR engine, also an Android app. GeoFenceAI plays ads "
        "inside a square radius. XrHolodeck is the 3D to 7D engine. New Jerusalem AI is knowledge "
        "and reasoning. OmniWeaver ties all the AIs together. SaulWattsTurbine is his turbine invention.");
}

FoxLive::FoxLive(QObject* parent) : QObject(parent) {}

QString FoxLive::wmoWords(int code) {
    switch (code) {
    case 0: return QStringLiteral("clear sky");
    case 1: return QStringLiteral("mainly clear");
    case 2: return QStringLiteral("partly cloudy");
    case 3: return QStringLiteral("overcast");
    case 45: case 48: return QStringLiteral("foggy");
    case 51: case 53: case 55: return QStringLiteral("drizzle");
    case 56: case 57: return QStringLiteral("freezing drizzle");
    case 61: return QStringLiteral("light rain");
    case 63: return QStringLiteral("rain");
    case 65: return QStringLiteral("heavy rain");
    case 66: case 67: return QStringLiteral("freezing rain");
    case 71: return QStringLiteral("light snow");
    case 73: return QStringLiteral("snow");
    case 75: return QStringLiteral("heavy snow");
    case 77: return QStringLiteral("snow grains");
    case 80: case 81: case 82: return QStringLiteral("rain showers");
    case 85: case 86: return QStringLiteral("snow showers");
    case 95: return QStringLiteral("thunderstorms");
    case 96: case 99: return QStringLiteral("thunderstorms with hail");
    default: return QStringLiteral("unsettled weather");
    }
}

QString FoxLive::formatTemp(double t) {
    if (t == std::floor(t)) return QString::number(static_cast<int>(t));
    return QString::number(t, 'f', 1);
}

void FoxLive::fetchNews() {
    QUrl url(QStringLiteral("https://news.google.com/rss?hl=en-US&gl=US&ceid=US:en"));
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "CallVars/1.0");
    QNetworkReply* reply = m_net.get(request);
    connect(reply, &QNetworkReply::finished, this, &FoxLive::onNewsReply);
}

void FoxLive::onNewsReply() {
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        emit liveFailed(QStringLiteral("news"));
        return;
    }
    QStringList titles;
    QXmlStreamReader xml(reply->readAll());
    bool inItem = false;
    while (!xml.atEnd() && titles.size() < 6) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == QLatin1String("item")) inItem = true;
            else if (inItem && xml.name() == QLatin1String("title")) {
                const QString title = xml.readElementText().trimmed();
                if (!title.isEmpty()) titles.push_back(title);
            }
        } else if (xml.isEndElement() && xml.name() == QLatin1String("item")) {
            inItem = false;
        }
    }
    if (titles.isEmpty() || xml.hasError()) {
        emit liveFailed(QStringLiteral("news"));
        return;
    }
    QStringList lines;
    lines.push_back(QStringLiteral("Here are the top stories right now:"));
    for (int i = 0; i < titles.size(); ++i)
        lines.push_back(QStringLiteral("%1. %2").arg(i + 1).arg(titles[i]));
    emit newsReady(lines.join(QStringLiteral("\n")));
}

void FoxLive::fetchWeather(const QString& city, bool tomorrow) {
    m_pendingCity = city.trimmed();
    m_pendingTomorrow = tomorrow;
    if (m_pendingCity.isEmpty()) {
        onGeoReply();
        return;
    }
    QUrl url(QStringLiteral("https://geocoding-api.open-meteo.com/v1/search"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("name"), m_pendingCity);
    query.addQueryItem(QStringLiteral("count"), QStringLiteral("1"));
    url.setQuery(query);
    QNetworkReply* reply = m_net.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, &FoxLive::onGeoReply);
}

void FoxLive::onGeoReply() {
    double lat = 43.0125;
    double lon = -83.6875;
    QString place = QStringLiteral("Flint, Michigan");
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (reply) {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit liveFailed(QStringLiteral("weather"));
            return;
        }
        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray results = root.value(QStringLiteral("results")).toArray();
        if (results.isEmpty()) {
            emit liveFailed(QStringLiteral("weather"));
            return;
        }
        const QJsonObject first = results.first().toObject();
        lat = first.value(QStringLiteral("latitude")).toDouble();
        lon = first.value(QStringLiteral("longitude")).toDouble();
        place = first.value(QStringLiteral("name")).toString();
        const QString country = first.value(QStringLiteral("country")).toString();
        if (!country.isEmpty()) place += QStringLiteral(", ") + country;
    }
    QUrl url(QStringLiteral("https://api.open-meteo.com/v1/forecast"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("latitude"), QString::number(lat, 'f', 4));
    query.addQueryItem(QStringLiteral("longitude"), QString::number(lon, 'f', 4));
    query.addQueryItem(QStringLiteral("current"), QStringLiteral("temperature_2m,weather_code,wind_speed_10m"));
    query.addQueryItem(QStringLiteral("daily"), QStringLiteral("temperature_2m_max,temperature_2m_min,precipitation_probability_max,weather_code"));
    query.addQueryItem(QStringLiteral("temperature_unit"), QStringLiteral("fahrenheit"));
    query.addQueryItem(QStringLiteral("wind_speed_unit"), QStringLiteral("mph"));
    query.addQueryItem(QStringLiteral("forecast_days"), QStringLiteral("2"));
    query.addQueryItem(QStringLiteral("timezone"), QStringLiteral("auto"));
    url.setQuery(query);
    QNetworkReply* weatherReply = m_net.get(QNetworkRequest(url));
    connect(weatherReply, &QNetworkReply::finished, this, &FoxLive::onWeatherReply);
    // Carry the place name through the reply object.
    weatherReply->setProperty("foxPlace", place);
    weatherReply->setProperty("foxTomorrow", m_pendingTomorrow);
}

void FoxLive::onWeatherReply() {
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    reply->deleteLater();
    const QString place = reply->property("foxPlace").toString();
    const bool tomorrow = reply->property("foxTomorrow").toBool();
    if (reply->error() != QNetworkReply::NoError) {
        emit liveFailed(QStringLiteral("weather"));
        return;
    }
    const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
    const QJsonObject daily = root.value(QStringLiteral("daily")).toObject();
    const QJsonArray highs = daily.value(QStringLiteral("temperature_2m_max")).toArray();
    const QJsonArray lows = daily.value(QStringLiteral("temperature_2m_min")).toArray();
    const QJsonArray precips = daily.value(QStringLiteral("precipitation_probability_max")).toArray();
    const QJsonArray codes = daily.value(QStringLiteral("weather_code")).toArray();
    const int day = tomorrow ? 1 : 0;
    if (highs.size() <= day || lows.size() <= day) {
        emit liveFailed(QStringLiteral("weather"));
        return;
    }
    const double high = highs[day].toDouble();
    const double low = lows[day].toDouble();
    const int precip = precips.size() > day ? static_cast<int>(precips[day].toDouble()) : 0;
    // Tomorrow's conditions come from the daily weather-code array,
    // not from the current conditions.
    const int dayCode = codes.size() > day ? codes[day].toInt() : 0;
    if (tomorrow) {
        emit weatherReady(QStringLiteral("Tomorrow in %1: high %2°F, low %3°F, %4, %5% chance of precipitation.")
            .arg(place, formatTemp(high), formatTemp(low),
                 wmoWords(dayCode), QString::number(precip)));
        return;
    }
    const QJsonObject current = root.value(QStringLiteral("current")).toObject();
    if (!current.contains(QStringLiteral("temperature_2m"))) {
        emit liveFailed(QStringLiteral("weather"));
        return;
    }
    emit weatherReady(QStringLiteral("In %1 right now it is %2°F and %3, wind %4 mph. Today: high %5°F, low %6°F, %7% chance of precipitation.")
        .arg(place,
             formatTemp(current.value(QStringLiteral("temperature_2m")).toDouble()),
             wmoWords(current.value(QStringLiteral("weather_code")).toInt()),
             formatTemp(current.value(QStringLiteral("wind_speed_10m")).toDouble()),
             formatTemp(high), formatTemp(low), QString::number(precip)));
}

bool FoxMail::saveDraft(const QString& recipient, const QString& subject, const QString& body) {
    const QString payload = QStringLiteral("TO: %1\nSUBJECT: %2\n\n%3\n")
        .arg(recipient, subject, body);
    return m_storage.appendLog(QStringLiteral("MAIL_DRAFT"), payload);
}
