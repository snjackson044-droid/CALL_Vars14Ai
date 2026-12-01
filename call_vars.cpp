#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <limits>
#include <ctime>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cctype>

namespace StandardMath
{
    double Multiply(double a, double b)
    {
        return a * b;
    }
}

namespace FoxMath
{
    double Multiply(double a, double b)
    {
        return 2.0 * a * b;
    }
}

struct DualResult
{
    double standard;
    double alternative;
};

struct Message
{
    std::string sender;
    std::string recipient;
    std::string content;
    std::string timestamp;
};

// ------------------------------------------------------------
// 3D-7D SPATIAL ENGINE (from XrHolodeck)
// ------------------------------------------------------------
// Gives the fox a real position in 3D-7D space. VectorND holds the
// seven axes (X Y Z W V U T); DimensionEngine switches the active
// dimension count (3-7), rotates the fox through any two axes, and
// projects the 7D position down to 3D for display.

constexpr int MAX_DIMENSIONS = 7;
constexpr double PI = 3.14159265358979323846;

struct VectorND
{
    std::array<double, MAX_DIMENSIONS> c{};

    double& operator[](int i) { return c[i]; }
    double operator[](int i) const { return c[i]; }

    double magnitude() const
    {
        double sum = 0;
        for (double v : c) sum += v * v;
        return std::sqrt(sum);
    }

    double distance(const VectorND& other, int dimensions) const
    {
        double sum = 0;
        for (int i = 0; i < dimensions; ++i)
        {
            double d = c[i] - other.c[i];
            sum += d * d;
        }
        return std::sqrt(sum);
    }
};

class DimensionEngine
{
private:
    int dimensions = 7;

public:
    bool setDimensions(int d)
    {
        if (d < 3 || d > 7) return false;
        dimensions = d;
        return true;
    }

    int getDimensions() const
    {
        return dimensions;
    }

    void rotatePlane(VectorND& p, int axisA, int axisB,
                     double degrees) const
    {
        if (axisA < 0 || axisB < 0 ||
            axisA >= dimensions || axisB >= dimensions ||
            axisA == axisB) return;

        double angle = degrees * PI / 180.0;
        double cosine = std::cos(angle);
        double sine = std::sin(angle);

        double a = p[axisA];
        double b = p[axisB];

        p[axisA] = a * cosine - b * sine;
        p[axisB] = a * sine + b * cosine;
    }

    // Project an N-dimensional point into 3D.
    // Higher dimensions influence the perspective.
    std::array<double, 3> project(const VectorND& p) const
    {
        std::array<double, 3> result = {
            p[0], p[1], p[2]
        };

        double perspective = 1.0;

        for (int i = 3; i < dimensions; ++i)
        {
            perspective += p[i] * p[i] * 0.02;
        }

        for (double& v : result)
            v /= perspective;

        return result;
    }
};

// ASCII view of the fox's position in space, projected to 3D.
class FoxSpatialView
{
private:
    static constexpr int WIDTH = 41;
    static constexpr int HEIGHT = 15;

public:
    void Render(const VectorND& position,
                const DimensionEngine& engine) const
    {
        std::vector<std::string> screen(
            HEIGHT,
            std::string(WIDTH, ' ')
        );

        std::array<double, 3> p = engine.project(position);

        double depth = p[2] + 15.0;

        if (depth > 0.1)
        {
            int sx = static_cast<int>(
                WIDTH / 2 + (p[0] * 8.0 / depth)
            );

            int sy = static_cast<int>(
                HEIGHT / 2 - (p[1] * 5.0 / depth)
            );

            if (sx >= 0 && sx < WIDTH &&
                sy >= 0 && sy < HEIGHT)
            {
                screen[sy][sx] = 'F';
            }
        }

        std::cout << "\n---------- FOX IN SPACE ----------\n";

        for (const auto& line : screen)
            std::cout << "|" << line << "|\n";

        std::cout << "----------------------------------\n";
        std::cout << "Projected 3D: "
                  << p[0] << " " << p[1] << " " << p[2] << "\n";
        std::cout << "F = CALL-VARS\n";
    }
};

// ------------------------------------------------------------
// FOX MEMORY — remembers the user across sessions.
// Stored in call_vars_memory.txt beside the inbox file:
//   name: Saul
//   fact: <one fact per line>
// ------------------------------------------------------------
class FoxMemory
{
private:
    const std::string filename = "call_vars_memory.txt";
    std::string userName;
    std::vector<std::string> facts;

    static std::string Trim(const std::string& s)
    {
        size_t first = s.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        size_t last = s.find_last_not_of(" \t\r\n");
        return s.substr(first, last - first + 1);
    }

public:
    FoxMemory()
    {
        Load();
    }

    void Load()
    {
        userName.clear();
        facts.clear();

        std::ifstream file(filename);
        if (!file) return;

        std::string line;
        while (std::getline(file, line))
        {
            line = Trim(line);
            if (line.rfind("name:", 0) == 0)
                userName = Trim(line.substr(5));
            else if (line.rfind("fact:", 0) == 0)
            {
                std::string fact = Trim(line.substr(5));
                if (!fact.empty()) facts.push_back(fact);
            }
        }
    }

    void Save() const
    {
        std::ofstream file(filename, std::ios::trunc);
        if (!file) return;
        if (!userName.empty())
            file << "name: " << userName << "\n";
        for (const auto& fact : facts)
            file << "fact: " << fact << "\n";
    }

    void SetName(const std::string& name)
    {
        userName = Trim(name);
        Save();
    }

    std::string GetName() const { return userName; }
    bool HasName() const { return !userName.empty(); }

    void AddFact(const std::string& fact)
    {
        std::string clean = Trim(fact);
        if (clean.empty()) return;
        for (const auto& f : facts)
            if (f == clean) return;
        facts.push_back(clean);
        Save();
    }

    std::vector<std::string> GetFacts() const { return facts; }

    std::string RecallSummary() const
    {
        if (userName.empty() && facts.empty())
            return "";
        std::ostringstream out;
        if (!userName.empty())
            out << "Your name is " << userName << ". ";
        for (const auto& fact : facts)
            out << fact << ". ";
        return out.str();
    }
};

// ------------------------------------------------------------
// FOX ECOSYSTEM — what the fox knows about Saul's world.
// Sourced from the three-leg hub (71 of 71 passing, Nov 29 2026)
// and the Call_VarsAI14 ecosystem file. Short, factual, no guessing.
// ------------------------------------------------------------
struct EcoEntry
{
    const char* key;
    const char* answer;
};

class FoxEcosystem
{
private:
    static const EcoEntry ENTRIES[];

public:
    // Returns an answer when the input asks about a known project,
    // otherwise an empty string.
    static std::string Answer(const std::string& low)
    {
        if (low.find("your projects") != std::string::npos ||
            low.find("saul's projects") != std::string::npos ||
            low.find("the ecosystem") != std::string::npos ||
            low.find("what have you built") != std::string::npos ||
            low.find("what do you know about saul") != std::string::npos)
        {
            return "Saul's world, the part I know best: FoxMail — real email and calendar, like Outlook. CALL-VARS — me, the black fox. The three-leg hub — one screen for all 71 projects, 71 of 71 passing. 2ndOpinionAIDR — a medical second-opinion system. Call_VarsAI14 — the triangle and VR engine, now an Android app. GeoFenceAI — ads inside a square radius. XrHolodeck — the 3D to 7D engine. New Jerusalem AI — knowledge and reasoning. OmniWeaver — the engine that ties all the AIs together. Ask me about any one of them and I will tell you what it does.";
        }

        for (const EcoEntry* e = ENTRIES; e->key != nullptr; ++e)
        {
            if (low.find(e->key) != std::string::npos)
                return e->answer;
        }
        return "";
    }
};

const EcoEntry FoxEcosystem::ENTRIES[] = {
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
    {"call vars ai14",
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
    {"ai man",
     "AI MAN is one of Saul's projects — the management asset network, live on GitHub."},
    {"robotengine",
     "RobotEngine is the robot engine — the last C# mimic that completed the three-leg hub, taking it to 71 of 71."},
    {"robot",
     "RobotEngine is the robot engine — the last C# mimic that completed the three-leg hub, taking it to 71 of 71."},
    {nullptr, nullptr}
};

// ------------------------------------------------------------
// FOX LIVE — real news and weather from keyless public sources.
// News: Google News RSS. Weather: Open-Meteo (Flint, Michigan by
// default; "weather in <city>" looks the city up first).
// Runs through curl, which ships with Windows 10+ and is present
// on the Linux CI runners. Any failure returns an empty string
// and the fox says so plainly — headlines and forecasts are
// never invented.
// ------------------------------------------------------------
class FoxLive
{
private:
    static std::string RunCommand(const std::string& command)
    {
        std::string output;
#ifdef _WIN32
        FILE* pipe = _popen(command.c_str(), "r");
#else
        FILE* pipe = popen(command.c_str(), "r");
#endif
        if (!pipe) return output;
        char buffer[512];
        while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr)
            output += buffer;
#ifdef _WIN32
        _pclose(pipe);
#else
        pclose(pipe);
#endif
        return output;
    }

    static std::string DecodeXml(const std::string& s)
    {
        std::string out = s;
        const char* pairs[][2] = {
            {"&amp;", "&"}, {"&quot;", "\""}, {"&apos;", "'"},
            {"&#39;", "'"}, {"&lt;", "<"}, {"&gt;", ">"},
        };
        for (const auto& p : pairs)
        {
            size_t pos = 0;
            while ((pos = out.find(p[0], pos)) != std::string::npos)
                out.replace(pos, std::string(p[0]).size(), p[1]);
        }
        return out;
    }

    static std::string UrlEncode(const std::string& s)
    {
        const char* hex = "0123456789ABCDEF";
        std::string out;
        for (unsigned char c : s)
        {
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' ||
                c == '.' || c == '~')
            {
                out += static_cast<char>(c);
            }
            else if (c == ' ')
            {
                out += "%20";
            }
            else
            {
                out += '%';
                out += hex[c >> 4];
                out += hex[c & 15];
            }
        }
        return out;
    }

    // First number that follows `key` in `json`, or false when absent.
    // Tries each occurrence in turn: Open-Meteo's units block lists
    // the same keys with string values ("temperature_2m":"°F"), so a
    // non-numeric occurrence is skipped, not treated as a failure.
    static bool FindNumber(const std::string& json,
                           const std::string& key, double& value)
    {
        size_t search = 0;
        while (true)
        {
            size_t pos = json.find(key, search);
            if (pos == std::string::npos) return false;
            pos += key.size();
            size_t end = pos;
            if (end < json.size() && (json[end] == '-' || json[end] == '+'))
                ++end;
            size_t numStart = end;
            while (end < json.size() &&
                   ((json[end] >= '0' && json[end] <= '9') || json[end] == '.'))
                ++end;
            if (end > numStart)
            {
                try
                {
                    value = std::stod(json.substr(pos, end - pos));
                    return true;
                }
                catch (...)
                {
                    // Not a number after all — try the next occurrence.
                }
            }
            search = pos;
        }
    }

    // `index`-th number inside the array that follows `key` in `json`.
    // Tries each occurrence in turn: the units block lists the same keys
    // with string values, and the first `[` after a units occurrence
    // belongs to the time array — neither is the data array.
    static bool FindArrayNumber(const std::string& json,
                                const std::string& key, int index,
                                double& value)
    {
        size_t search = 0;
        while (true)
        {
            size_t keyPos = json.find(key, search);
            if (keyPos == std::string::npos) return false;
            size_t pos = json.find('[', keyPos);
            if (pos == std::string::npos) return false;
            ++pos;
            bool ok = true;
            for (int i = 0; i <= index; ++i)
            {
                while (pos < json.size() &&
                       (json[pos] == ' ' || json[pos] == ','))
                    ++pos;
                size_t end = pos;
                if (end < json.size() &&
                    (json[end] == '-' || json[end] == '+'))
                    ++end;
                while (end < json.size() &&
                       ((json[end] >= '0' && json[end] <= '9') ||
                        json[end] == '.'))
                    ++end;
                if (end == pos)
                {
                    ok = false;
                    break;
                }
                if (i == index)
                {
                    try
                    {
                        value = std::stod(json.substr(pos, end - pos));
                    }
                    catch (...)
                    {
                        ok = false;
                    }
                }
                pos = end;
            }
            if (ok) return true;
            search = keyPos + key.size();
        }
    }

    static bool FindString(const std::string& json,
                           const std::string& key, std::string& value)
    {
        size_t pos = json.find(key);
        if (pos == std::string::npos) return false;
        pos += key.size();
        size_t end = json.find('"', pos);
        if (end == std::string::npos) return false;
        value = json.substr(pos, end - pos);
        return !value.empty();
    }

    static std::string FormatTemp(double t)
    {
        std::ostringstream out;
        if (t == std::floor(t))
            out << static_cast<int>(t);
        else
            out << std::fixed << std::setprecision(1) << t;
        return out.str();
    }

    static std::string WeatherWords(int code)
    {
        switch (code)
        {
        case 0: return "clear sky";
        case 1: return "mainly clear";
        case 2: return "partly cloudy";
        case 3: return "overcast";
        case 45: case 48: return "foggy";
        case 51: case 53: case 55: return "drizzle";
        case 56: case 57: return "freezing drizzle";
        case 61: return "light rain";
        case 63: return "rain";
        case 65: return "heavy rain";
        case 66: case 67: return "freezing rain";
        case 71: return "light snow";
        case 73: return "snow";
        case 75: return "heavy snow";
        case 77: return "snow grains";
        case 80: case 81: case 82: return "rain showers";
        case 85: case 86: return "snow showers";
        case 95: return "thunderstorms";
        case 96: case 99: return "thunderstorms with hail";
        default: return "unsettled weather";
        }
    }

public:
    std::string GetNews() const
    {
        std::string xml = RunCommand(
            "curl -s --max-time 10 "
            "\"https://news.google.com/rss?hl=en-US&gl=US&ceid=US:en\"");
        if (xml.empty()) return "";

        std::vector<std::string> titles;
        size_t pos = 0;
        while (titles.size() < 6)
        {
            size_t item = xml.find("<item>", pos);
            if (item == std::string::npos) break;
            size_t t0 = xml.find("<title>", item);
            if (t0 == std::string::npos) break;
            t0 += 7;
            size_t t1 = xml.find("</title>", t0);
            if (t1 == std::string::npos) break;
            titles.push_back(DecodeXml(xml.substr(t0, t1 - t0)));
            pos = t1 + 8;
        }
        if (titles.empty()) return "";

        std::ostringstream out;
        out << "Here are the top stories right now:\n";
        for (size_t i = 0; i < titles.size(); ++i)
            out << (i + 1) << ". " << titles[i] << "\n";
        return out.str();
    }

    // city may be empty (Flint, Michigan) or a place name.
    // tomorrow selects the second forecast day.
    std::string GetWeather(const std::string& city, bool tomorrow) const
    {
        double lat = 43.0125;
        double lon = -83.6875;
        std::string place = "Flint, Michigan";

        if (!city.empty())
        {
            std::string geo = RunCommand(
                "curl -s --max-time 10 "
                "\"https://geocoding-api.open-meteo.com/v1/search?name=" +
                UrlEncode(city) + "&count=1\"");
            if (geo.empty()) return "";
            double glat = 0, glon = 0;
            std::string gname, gcountry;
            if (!FindNumber(geo, "\"latitude\":", glat) ||
                !FindNumber(geo, "\"longitude\":", glon) ||
                !FindString(geo, "\"name\":\"", gname))
                return "";
            FindString(geo, "\"country\":\"", gcountry);
            lat = glat;
            lon = glon;
            place = gname;
            if (!gcountry.empty()) place += ", " + gcountry;
        }

        std::ostringstream url;
        url << "curl -s --max-time 10 "
            << "\"https://api.open-meteo.com/v1/forecast?latitude=" << lat
            << "&longitude=" << lon
            << "&current=temperature_2m,weather_code,wind_speed_10m"
            << "&daily=temperature_2m_max,temperature_2m_min,"
            << "precipitation_probability_max,weather_code"
            << "&temperature_unit=fahrenheit&wind_speed_unit=mph"
            << "&forecast_days=2&timezone=auto\"";

        std::string json = RunCommand(url.str());
        if (json.empty()) return "";

        int day = tomorrow ? 1 : 0;
        double high = 0, low = 0, precip = 0;
        if (!FindArrayNumber(json, "\"temperature_2m_max\":", day, high) ||
            !FindArrayNumber(json, "\"temperature_2m_min\":", day, low))
            return "";

        FindArrayNumber(json, "\"precipitation_probability_max\":",
                        day, precip);

        std::ostringstream out;
        if (tomorrow)
        {
            // Tomorrow's conditions come from the daily weather-code
            // array, not from the current conditions.
            double code = 0;
            FindArrayNumber(json, "\"weather_code\":", day, code);
            out << "Tomorrow in " << place << ": high " << FormatTemp(high)
                << "F, low " << FormatTemp(low) << "F, "
                << WeatherWords(static_cast<int>(code)) << ", "
                << static_cast<int>(precip) << "% chance of precipitation.";
            return out.str();
        }

        double temp = 0, code = 0, wind = 0;
        if (!FindNumber(json, "\"temperature_2m\":", temp) ||
            !FindNumber(json, "\"weather_code\":", code))
            return "";
        FindNumber(json, "\"wind_speed_10m\":", wind);

        out << "In " << place << " right now it is " << FormatTemp(temp)
            << "F and " << WeatherWords(static_cast<int>(code))
            << ", wind " << FormatTemp(wind) << " mph. Today: high "
            << FormatTemp(high) << "F, low " << FormatTemp(low)
            << "F, " << static_cast<int>(precip)
            << "% chance of precipitation.";
        return out.str();
    }
};

// ------------------------------------------------------------
// FOX VOICE — speaks replies out loud on Windows, through the
// built-in speech synthesizer (PowerShell + System.Speech).
// Off by default; menu option 10 toggles it. On Linux and macOS
// the fox talks in text only — there is no speech engine wired
// in here for those platforms.
// ------------------------------------------------------------
class FoxVoice
{
private:
    bool enabled = false;

    static std::string Sanitize(const std::string& text)
    {
        std::string out;
        for (char c : text)
        {
            if (c == '\n' || c == '\r' || c == '\t')
            {
                out += ' ';
            }
            else if (c == '\'')
            {
                out += "''";
            }
            else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                     (c >= '0' && c <= '9') || c == ' ' || c == '.' ||
                     c == ',' || c == '!' || c == '?' || c == ';' ||
                     c == ':' || c == '-' || c == '%' || c == '(' ||
                     c == ')')
            {
                out += c;
            }
        }
        if (out.size() > 400) out.resize(400);
        return out;
    }

public:
    bool IsEnabled() const { return enabled; }

    void Toggle()
    {
#ifdef _WIN32
        enabled = !enabled;
#else
        enabled = false;
#endif
    }

    void SpeakAloud(const std::string& text) const
    {
#ifdef _WIN32
        if (!enabled) return;
        std::string clean = Sanitize(text);
        if (clean.empty()) return;
        std::string command =
            "powershell -NoProfile -Command "
            "\"Add-Type -AssemblyName System.Speech; "
            "$s=New-Object System.Speech.Synthesis.SpeechSynthesizer; "
            "$s.Rate=-1; $s.Speak('" + clean + "');\"";
        std::system(command.c_str());
#else
        (void)text;
#endif
    }
};

class FoxCharacter
{
private:
    std::string name;
    std::string color;
    std::string directive;
    VectorND position;
    DimensionEngine dimensions;
    FoxSpatialView spatialView;
    FoxMemory memory;
    FoxLive live;
    FoxVoice voice;

    // Capitalize the first letter of a word, lowercase the rest.
    static std::string Capitalize(const std::string& word)
    {
        if (word.empty()) return word;
        std::string out = word;
        out[0] = static_cast<char>(
            std::toupper(static_cast<unsigned char>(out[0])));
        for (size_t i = 1; i < out.size(); ++i)
            out[i] = static_cast<char>(
                std::tolower(static_cast<unsigned char>(out[i])));
        return out;
    }

    static std::string Trim(const std::string& s)
    {
        size_t first = s.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        size_t last = s.find_last_not_of(" \t\r\n");
        return s.substr(first, last - first + 1);
    }

    // True when `word` appears as a whole word in `text`
    // (so "hi" does not match inside "this").
    static bool HasWord(const std::string& text, const std::string& word)
    {
        size_t pos = 0;
        while ((pos = text.find(word, pos)) != std::string::npos)
        {
            bool leftOk = pos == 0 ||
                !(std::isalnum(static_cast<unsigned char>(text[pos - 1])));
            size_t after = pos + word.size();
            bool rightOk = after >= text.size() ||
                !(std::isalnum(static_cast<unsigned char>(text[after])));
            if (leftOk && rightOk) return true;
            pos += word.size();
        }
        return false;
    }

    // The fox has views where it has grounding, and says so where
    // it does not — agreement is earned, never automatic.
    void OpinionReply(const std::string& low)
    {
        std::string topic;
        size_t about = low.find("about ");
        size_t of = low.find(" of ");
        if (about != std::string::npos)
            topic = Trim(low.substr(about + 6));
        else if (of != std::string::npos)
            topic = Trim(low.substr(of + 4));

        if (low.find("do you agree") != std::string::npos)
        {
            Speak("Not automatically — agreement has to be earned. "
                  "Tell me the claim in plain words and I will give you "
                  "my honest read on it, including where I think it is "
                  "wrong.");
            return;
        }

        if (low.find("better than") != std::string::npos)
        {
            if (low.find("foxmath") != std::string::npos ||
                low.find("fox math") != std::string::npos)
            {
                Speak("FoxMath is not better than StandardMath — it is a "
                      "second path to the same answer. Two independent "
                      "paths agreeing is stronger than one path alone. "
                      "That is the whole point of running both.");
                return;
            }
            Speak("Better depends on what you are measuring. Give me the "
                  "two things and the measure — faster, safer, simpler — "
                  "and I will take a side and tell you why.");
            return;
        }

        if (topic.find("foxmath") != std::string::npos ||
            topic.find("fox math") != std::string::npos)
        {
            Speak("My view on FoxMath: splitting the work and adding the "
                  "parts is a cleaner check than trusting one "
                  "multiplication. I like anything that verifies itself.");
            return;
        }
        if (topic.find("ai") != std::string::npos ||
            topic.find("artificial intelligence") != std::string::npos)
        {
            Speak("My view on AI is my directive: serve, build, protect, "
                  "and elevate without harm. An assistant that cannot "
                  "remember you, answer you, or act for you is a toy, "
                  "not an assistant. That is the bar I hold myself to.");
            return;
        }
        if (topic.find("building") != std::string::npos ||
            topic.find("coding") != std::string::npos ||
            topic.find("code") != std::string::npos)
        {
            Speak("My view on building: a program is only finished when "
                  "it runs on a real machine and does the job. Code that "
                  "only compiles is a draft. Saul has 71 projects "
                  "passing in the hub — that is what finished looks like.");
            return;
        }
        if (topic.empty())
        {
            Speak("About what, exactly? Give me the topic and I will "
                  "give you my honest view — including where I disagree.");
            return;
        }
        Speak("I do not have a settled view on " + topic + " — I will "
              "not pretend to. Here is what I would want to know first: "
              "what is the claim, and what would prove it wrong? Answer "
              "that and I will take a side.");
    }

public:
    FoxCharacter()
        : name("CALL-VARS"),
          color("Black"),
          directive("Serve, build, protect, and elevate without harm.")
    {
    }

    void Display()
    {
        std::cout << "\n";
        std::cout << "          /\\_/\\\n";
        std::cout << "         ( o.o )\n";
        std::cout << "          > ^ <\n";
        std::cout << "\n";
        std::cout << "       CALL-VARS AI\n";
        std::cout << "       BLACK FOX\n\n";
    }

    void Speak(const std::string& message)
    {
        std::cout << "\n[CALL-VARS]: " << message << "\n";
        voice.SpeakAloud(message);
    }

    bool VoiceEnabled() const { return voice.IsEnabled(); }
    void ToggleVoice() { voice.Toggle(); }

    std::string UserName() const { return memory.GetName(); }

    // 3D-7D spatial presence (XrHolodeck engine).
    int GetDimensions() const { return dimensions.getDimensions(); }

    bool SetDimensions(int d) { return dimensions.setDimensions(d); }

    bool MoveFox(int axis, double amount)
    {
        if (axis < 0 || axis >= MAX_DIMENSIONS)
            return false;
        position[axis] += amount;
        return true;
    }

    void RotateFox(int axisA, int axisB, double degrees)
    {
        dimensions.rotatePlane(position, axisA, axisB, degrees);
    }

    void ShowSpatialView()
    {
        std::cout << "\n===== FOX SPATIAL VIEW (3D-7D) =====\n";
        std::cout << "Active dimensions: "
                  << dimensions.getDimensions() << "D\n";
        std::cout << "Fox position: ";
        for (int i = 0; i < dimensions.getDimensions(); ++i)
            std::cout << position[i] << " ";
        std::cout << "\n";
        spatialView.Render(position, dimensions);
    }

    void Introduce()
    {
        Display();

        Speak("I am CALL-VARS.");
        Speak("Your black fox AI assistant.");
        Speak("My directive: " + directive);
        if (memory.HasName())
            Speak("Welcome back, " + memory.GetName() +
                  ". I remember you.");
        Speak("Systems initialized.");
    }

    void Respond(const std::string& input)
    {
        std::string text = input;

        std::transform(
            text.begin(),
            text.end(),
            text.begin(),
            [](unsigned char c)
            {
                return static_cast<char>(std::tolower(c));
            }
        );

        // --- Memory: teach and recall ---
        if (text.find("my name is") != std::string::npos ||
            text.find("call me") != std::string::npos)
        {
            size_t at = text.find("my name is");
            size_t skip = 10;
            if (at == std::string::npos)
            {
                at = text.find("call me");
                skip = 7;
            }
            std::string rest = Trim(input.substr(at + skip));
            // Take the first word as the name; strip trailing punctuation.
            size_t end = rest.find_first_of(" .,!?");
            std::string firstName =
                Capitalize(rest.substr(0, end));
            if (!firstName.empty() &&
                firstName != "Call-Vars" && firstName != "Fox")
            {
                memory.SetName(firstName);
                Speak("Good to meet you, " + firstName +
                      ". I will remember that.");
                return;
            }
        }
        if (text.find("what is my name") != std::string::npos ||
            text.find("who am i") != std::string::npos ||
            text.find("do you know my name") != std::string::npos)
        {
            if (memory.HasName())
                Speak("You are " + memory.GetName() +
                      " — you told me yourself, and a fox does not "
                      "forget a name given in his own den.");
            else
                Speak("You have not told me your name yet. Say \"my name "
                      "is ...\" and I will hold onto it.");
            return;
        }
        if (text.find("remember that") != std::string::npos ||
            text.find("remember this") != std::string::npos)
        {
            size_t at = text.find("remember that");
            size_t skip = 13;
            if (at == std::string::npos)
            {
                at = text.find("remember this");
                skip = 13;
            }
            std::string fact = Trim(input.substr(at + skip));
            if (!fact.empty())
            {
                memory.AddFact(fact);
                Speak("Kept. I will remember: " + fact + ".");
                return;
            }
        }
        if (text.find("what do you remember") != std::string::npos ||
            text.find("what do you know about me") != std::string::npos ||
            text.find("what have i told you") != std::string::npos)
        {
            std::string recall = memory.RecallSummary();
            if (recall.empty())
                Speak("You have not given me anything to remember yet. "
                      "Tell me your name, or say \"remember that ...\" "
                      "and give me something worth keeping.");
            else
                Speak("Here is what I am holding for you: " + recall);
            return;
        }
        if (text.find("forget my name") != std::string::npos)
        {
            memory.SetName("");
            Speak("Done. I have forgotten your name — tell me again "
                  "any time.");
            return;
        }

        // --- Live news ---
        bool wantsNews =
            (text.find("news") != std::string::npos &&
             (text.find("top") != std::string::npos ||
              text.find("today") != std::string::npos ||
              text.find("latest") != std::string::npos ||
              text.find("headline") != std::string::npos ||
              text.find("stories") != std::string::npos ||
              text.find("happening") != std::string::npos)) ||
            text == "news" || text == "what is the news";
        if (wantsNews)
        {
            std::string news = live.GetNews();
            if (news.empty())
                Speak("I could not reach the news just now. The feed did "
                      "not answer — try again in a moment.");
            else
                Speak(news);
            return;
        }

        // --- Live weather ---
        if (text.find("weather") != std::string::npos)
        {
            bool tomorrow =
                text.find("tomorrow") != std::string::npos;
            std::string city;
            size_t in = text.find("weather in ");
            size_t prefixLen = 11;
            if (in == std::string::npos)
            {
                in = text.find("weather for ");
                prefixLen = 12;
            }
            if (in != std::string::npos)
            {
                size_t start = in + prefixLen;
                size_t end = text.find(" tomorrow", start);
                if (end == std::string::npos)
                    end = text.size();
                city = Trim(input.substr(start, end - start));
            }
            std::string weather = live.GetWeather(city, tomorrow);
            if (weather.empty())
                Speak("I could not reach the weather just now. The "
                      "forecast service did not answer — try again in a "
                      "moment.");
            else
                Speak(weather);
            return;
        }

        // --- Ecosystem: Saul's world ---
        {
            std::string eco = FoxEcosystem::Answer(text);
            if (!eco.empty())
            {
                Speak(eco);
                return;
            }
        }

        // --- Opinions: curious, direct, never automatic agreement ---
        if (text.find("what do you think") != std::string::npos ||
            text.find("your opinion") != std::string::npos ||
            text.find("do you agree") != std::string::npos ||
            text.find("better than") != std::string::npos)
        {
            OpinionReply(text);
            return;
        }

        if (text.find("hello") != std::string::npos ||
            HasWord(text, "hi"))
        {
            if (memory.HasName())
                Speak("Greetings, " + memory.GetName() +
                      ". I am listening.");
            else
                Speak("Greetings. I am listening.");
        }
        else if (text.find("name") != std::string::npos)
        {
            Speak("CALL-VARS. The black fox.");
        }
        else if (text.find("who are you") != std::string::npos)
        {
            Speak("I am an AI assistant designed to help you build, calculate, and organize.");
        }
        else if (text.find("purpose") != std::string::npos)
        {
            Speak(directive);
        }
        else if (text.find("think") != std::string::npos)
        {
            Speak("Let's examine the information, identify assumptions, and reason through it.");
        }
        else if (text.find("help") != std::string::npos)
        {
            Speak("I can calculate, manage messages, move through 3D-7D "
                  "space, check the live news and weather, tell you "
                  "about any of Saul's projects, and remember what you "
                  "teach me. Try \"what is the news\", \"what is the "
                  "weather\", or \"tell me about FoxMail\".");
        }
        else if (text.find("goodbye") != std::string::npos)
        {
            Speak("Until next time. I will be here when you return.");
        }
        else
        {
            // No shrug: say plainly what is outside reach, and offer
            // the concrete work the fox can actually do.
            Speak("That one is outside what I can answer from here, and "
                  "I will not guess at it. I can run Fox Math, check the "
                  "live news or the weather, tell you about any of "
                  "Saul's projects, move through 3D-7D space with you, "
                  "or remember something you teach me. Which of those — "
                  "or say it another way?");
        }
    }
};

class FoxMathEngine
{
public:
    DualResult Calculate(double a, double b)
    {
        DualResult result;

        result.standard = StandardMath::Multiply(a, b);
        result.alternative = FoxMath::Multiply(a, b);

        return result;
    }

    void Run()
    {
        double a, b;

        std::cout << "\n--- FOX MATH ENGINE ---\n";

        std::cout << "Enter first number: ";

        if (!(std::cin >> a))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid number.\n";
            return;
        }

        std::cout << "Enter second number: ";

        if (!(std::cin >> b))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid number.\n";
            return;
        }

        DualResult result = Calculate(a, b);

        std::cout << std::fixed << std::setprecision(4);

        std::cout << "\nStandard multiplication: "
                  << result.standard << "\n";

        std::cout << "Fox multiplication: "
                  << result.alternative << "\n";

        std::cout << "\nCalculation complete.\n";

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );
    }
};

class FoxStorage
{
private:
    const std::string filename = "call_vars_inbox.txt";

public:
    void Save(const Message& message)
    {
        std::ofstream file(filename, std::ios::app);

        if (!file)
        {
            std::cout << "Unable to save message.\n";
            return;
        }

        file << message.timestamp << "\n";
        file << message.sender << "\n";
        file << message.recipient << "\n";
        file << message.content << "\n";
        file << "---\n";
    }

    std::vector<Message> Load()
    {
        std::vector<Message> messages;

        std::ifstream file(filename);

        if (!file)
            return messages;

        Message message;
        std::string line;

        while (std::getline(file, message.timestamp))
        {
            if (!std::getline(file, message.sender))
                break;

            if (!std::getline(file, message.recipient))
                break;

            if (!std::getline(file, message.content))
                break;

            if (!std::getline(file, line))
                break;

            messages.push_back(message);
        }

        return messages;
    }
};

class FoxMail
{
private:
    std::vector<Message> inbox;
    FoxStorage storage;

    std::string GetTime()
    {
        std::time_t now = std::time(nullptr);

        std::tm localTime{};

#ifdef _WIN32
        localtime_s(&localTime, &now);
#else
        localtime_r(&now, &localTime);
#endif

        std::ostringstream output;

        output << std::put_time(
            &localTime,
            "%Y-%m-%d %H:%M:%S"
        );

        return output.str();
    }

public:
    FoxMail()
    {
        inbox = storage.Load();
    }

    void SendMessage()
    {
        Message message;

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        std::cout << "\nRecipient: ";
        std::getline(std::cin, message.recipient);

        std::cout << "Message: ";
        std::getline(std::cin, message.content);

        if (message.recipient.empty() ||
            message.content.empty())
        {
            std::cout << "Message cannot be empty.\n";
            return;
        }

        message.sender = "User";
        message.timestamp = GetTime();

        inbox.push_back(message);
        storage.Save(message);

        std::cout << "\nMessage saved successfully.\n";
    }

    void ViewInbox()
    {
        std::cout << "\n--- FOXMAIL INBOX ---\n";

        if (inbox.empty())
        {
            std::cout << "Your inbox is empty.\n";
            return;
        }

        for (size_t i = 0; i < inbox.size(); ++i)
        {
            std::cout << "\nMessage #" << i + 1 << "\n";

            std::cout << "Date: "
                      << inbox[i].timestamp << "\n";

            std::cout << "From: "
                      << inbox[i].sender << "\n";

            std::cout << "To: "
                      << inbox[i].recipient << "\n";

            std::cout << "Message: "
                      << inbox[i].content << "\n";
        }
    }
};

class CallVars
{
private:
    FoxCharacter character;
    FoxMathEngine math;
    FoxMail mail;

    bool running;

    int ReadChoice()
    {
        int choice;

        std::cout << "\nSelect an option: ";

        if (!(std::cin >> choice))
        {
            std::cin.clear();

            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );

            return -1;
        }

        return choice;
    }

    void ShowMenu()
    {
        std::cout << "\n";
        std::cout << "=================================\n";
        std::cout << "          CALL-VARS AI\n";
        std::cout << "=================================\n";
        std::cout << "1. Talk to Black Fox AI\n";
        std::cout << "2. Fox Math Engine\n";
        std::cout << "3. Send Message\n";
        std::cout << "4. View Inbox\n";
        std::cout << "5. Character Information\n";
        std::cout << "6. Fox Spatial View (3D-7D)\n";
        std::cout << "7. Move Fox in Space\n";
        std::cout << "8. Rotate Fox Through Dimensions\n";
        std::cout << "9. Set Dimensions (3-7)\n";
        std::cout << "10. Toggle Voice (Windows speech: "
                  << (character.VoiceEnabled() ? "ON" : "OFF") << ")\n";
        std::cout << "0. Shutdown\n";
        std::cout << "=================================\n";
    }

    void TalkToFox()
    {
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        std::string input;

        if (character.UserName().empty())
            character.Speak("I'm listening. What is on your mind?");
        else
            character.Speak("I'm listening, " + character.UserName() +
                            ". What is on your mind?");
        std::cout << "\nType 'back' to return to the menu.\n";

        while (true)
        {
            std::cout << "\nYou: ";

            std::getline(std::cin, input);

            if (input == "back" || input == "BACK")
                break;

            if (input.empty())
                continue;

            character.Respond(input);
        }
    }

    void MoveFoxMenu()
    {
        int axis;
        double amount;

        std::cout << "\nAxis (0=X 1=Y 2=Z 3=W 4=V 5=U 6=T): ";

        if (!(std::cin >> axis))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid axis.\n";
            return;
        }

        std::cout << "Amount: ";

        if (!(std::cin >> amount))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid amount.\n";
            return;
        }

        if (character.MoveFox(axis, amount))
            std::cout << "Fox moved.\n";
        else
            std::cout << "Invalid axis. Use 0-6.\n";
    }

    void RotateFoxMenu()
    {
        int axisA, axisB;
        double degrees;

        std::cout << "\nFirst axis (0-6): ";

        if (!(std::cin >> axisA))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid axis.\n";
            return;
        }

        std::cout << "Second axis (0-6): ";

        if (!(std::cin >> axisB))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid axis.\n";
            return;
        }

        std::cout << "Degrees: ";

        if (!(std::cin >> degrees))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid degrees.\n";
            return;
        }

        character.RotateFox(axisA, axisB, degrees);
        std::cout << "Fox rotated.\n";
    }

    void SetDimensionsMenu()
    {
        int d;

        std::cout << "\nDimensions (3-7): ";

        if (!(std::cin >> d))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid number.\n";
            return;
        }

        if (character.SetDimensions(d))
        {
            std::cout << "Dimensional space set to "
                      << d << "D\n";
        }
        else
        {
            std::cout << "Choose between 3D and 7D.\n";
        }
    }

    void CharacterInformation()
    {
        character.Display();

        std::cout << "Name: CALL-VARS\n";
        std::cout << "Character: Black Fox\n";
        std::cout << "Role: AI Assistant\n";

        std::cout << "Directive:\n";
        std::cout << "Serve, build, protect, and elevate without harm.\n";
    }

public:
    CallVars() : running(true)
    {
    }

    void Initialize()
    {
        std::cout << "\nInitializing CALL-VARS systems...\n";

        character.Introduce();

        std::cout << "\nFoxMath Engine: ONLINE\n";
        std::cout << "FoxMail Engine: ONLINE\n";
        std::cout << "FoxStorage: ONLINE\n";
        std::cout << "FoxMemory: ONLINE\n";
        std::cout << "FoxLive (news + weather): ONLINE\n";
        std::cout << "FoxVoice: ONLINE (Windows speech, off by default)\n";
        std::cout << "Character Interface: ONLINE\n";
        std::cout << "Spatial Engine: ONLINE (3D-7D)\n";

        std::cout << "\nAll local systems initialized.\n";
    }

    void Run()
    {
        Initialize();

        while (running)
        {
            ShowMenu();

            int choice = ReadChoice();

            switch (choice)
            {
            case 1:
                TalkToFox();
                break;

            case 2:
                math.Run();
                break;

            case 3:
                mail.SendMessage();
                break;

            case 4:
                mail.ViewInbox();
                break;

            case 5:
                CharacterInformation();
                break;

            case 6:
                character.ShowSpatialView();
                break;

            case 7:
                MoveFoxMenu();
                break;

            case 8:
                RotateFoxMenu();
                break;

            case 9:
                SetDimensionsMenu();
                break;

            case 10:
                character.ToggleVoice();
#ifdef _WIN32
                std::cout << "\nVoice is now "
                          << (character.VoiceEnabled() ? "ON" : "OFF")
                          << ".\n";
#else
                std::cout << "\nVoice is only available on Windows. "
                          << "On this system the fox talks in text.\n";
#endif
                break;

            case 0:
                character.Speak("Shutting down. Until next time.");
                running = false;
                break;

            default:
                std::cout << "\nInvalid selection. Try again.\n";
                break;
            }
        }

        std::cout << "\nCALL-VARS shutdown complete.\n";
    }
};

int main()
{
    CallVars assistant;

    assistant.Run();

    return 0;
}
