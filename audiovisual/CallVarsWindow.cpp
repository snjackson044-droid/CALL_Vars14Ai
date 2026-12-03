#include "CallVarsWindow.h"
#include <QApplication>
#include <QTextCursor>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QAudioFormat>
#include <QMediaDevices>
#include <QVideoFrame>
#include <QPixmap>
#include <QUrl>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QRegularExpression>

namespace {
constexpr int kSampleRate = 24000;
QAudioFormat pcmFormat() {
    QAudioFormat f;
    f.setSampleRate(kSampleRate);
    f.setChannelCount(1);
    f.setSampleFormat(QAudioFormat::Int16);
    return f;
}
}

CallVarsWindow::CallVarsWindow(QWidget* parent)
    : QMainWindow(parent), m_memory(m_storage.dataDirectory()), m_mail(m_storage) {
    buildUi();
    m_live = new FoxLive(this);
    connect(m_live, &FoxLive::newsReady, this, &CallVarsWindow::onNewsReady);
    connect(m_live, &FoxLive::weatherReady, this, &CallVarsWindow::onWeatherReady);
    connect(m_live, &FoxLive::liveFailed, this, &CallVarsWindow::onLiveFailed);
    m_socket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    connect(m_socket, &QWebSocket::connected, this, [this]() {
        m_connected = true;
        setStatus("Connected — FOX is listening");
        m_connectButton->setText("Disconnect");
        setFoxState("LISTENING");
        QJsonObject session;
        session["type"] = "realtime";
        session["model"] = "gpt-realtime";
        QString instructions = m_fox.systemIdentity()
            + " You are in a live audiovisual conversation. Use camera frames when supplied. "
              "If the user interrupts, stop speaking and listen. Do not claim facial-expression "
              "or gaze detection unless actually available from the frame. "
            + FoxKnowledge::context();
        if (m_memory.hasMemory()) {
            instructions += " What you remember about the user: " + m_memory.recallSummary() + ".";
        }
        session["instructions"] = instructions;
        session["output_modalities"] = QJsonArray{"audio", "text"};
        QJsonObject inputAudio;
        inputAudio["format"] = QJsonObject{{"type", "audio/pcm"}, {"rate", kSampleRate}};
        inputAudio["turn_detection"] = QJsonObject{{"type", "server_vad"}, {"create_response", true}, {"interrupt_response", true}};
        QJsonObject outputAudio;
        outputAudio["format"] = QJsonObject{{"type", "audio/pcm"}, {"rate", kSampleRate}};
        outputAudio["voice"] = m_voice->currentText();
        session["audio"] = QJsonObject{{"input", inputAudio}, {"output", outputAudio}};
        sendJson(QJsonObject{{"type", "session.update"}, {"session", session}});
        startAudio();
        m_storage.appendLog("SYSTEM", "Realtime session connected");
    });
    connect(m_socket, &QWebSocket::disconnected, this, [this]() {
        m_connected = false;
        stopAudio();
        setStatus("Disconnected");
        m_connectButton->setText("Connect FOX");
        setFoxState("IDLE");
    });
    connect(m_socket, &QWebSocket::textMessageReceived, this, &CallVarsWindow::onSocketText);
    connect(m_socket, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        setStatus("Connection error: " + m_socket->errorString());
        m_storage.appendLog("ERROR", m_socket->errorString());
    });

    m_cameraTimer = new QTimer(this);
    m_cameraTimer->setInterval(1800);
    connect(m_cameraTimer, &QTimer::timeout, this, &CallVarsWindow::captureFrame);
}

CallVarsWindow::~CallVarsWindow() {
    stopAudio();
    stopCamera();
    if (m_socket && m_socket->state() != QAbstractSocket::UnconnectedState) m_socket->close();
}

void CallVarsWindow::buildUi() {
    setWindowTitle("CALL-VARS | FOX Audiovisual AI");
    resize(1050, 720);
    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);

    auto* header = new QHBoxLayout();
    m_foxFace = new QLabel("  ◢\n◢◣ FOX ◢◣\n  ◥", central);
    m_foxFace->setMinimumWidth(220);
    m_foxFace->setAlignment(Qt::AlignCenter);
    m_foxFace->setStyleSheet("QLabel { background:#101820; color:#64c8ff; border:2px solid #17628a; border-radius:14px; font-size:24px; font-weight:700; padding:18px; }");
    auto* titleBox = new QVBoxLayout();
    auto* title = new QLabel("CALL-VARS", central);
    title->setStyleSheet("font-size:28px;font-weight:800;");
    auto* subtitle = new QLabel("Full-duplex voice • camera perception • reasoning • FOX character", central);
    subtitle->setWordWrap(true);
    m_status = new QLabel("Offline", central);
    m_status->setStyleSheet("color:#b7791f;font-weight:700;");
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    titleBox->addWidget(m_status);
    header->addWidget(m_foxFace);
    header->addLayout(titleBox, 1);
    root->addLayout(header);

    auto* controls = new QGridLayout();
    m_key = new QLineEdit(central);
    m_key->setEchoMode(QLineEdit::Password);
    m_key->setPlaceholderText("OpenAI API key (kept in memory only; not saved)");
    m_connectButton = new QPushButton("Connect FOX", central);
    m_voice = new QComboBox(central);
    m_voice->addItems({"marin", "cedar", "alloy", "ash", "ballad", "coral", "echo", "sage", "shimmer", "verse"});
    m_cameraButton = new QPushButton("Start camera", central);
    controls->addWidget(new QLabel("API key:"), 0, 0);
    controls->addWidget(m_key, 0, 1, 1, 3);
    controls->addWidget(m_connectButton, 0, 4);
    controls->addWidget(new QLabel("Voice:"), 1, 0);
    controls->addWidget(m_voice, 1, 1);
    controls->addWidget(m_cameraButton, 1, 4);
    root->addLayout(controls);

    auto* body = new QHBoxLayout();
    m_transcript = new QPlainTextEdit(central);
    m_transcript->setReadOnly(true);
    m_transcript->setPlaceholderText("Conversation transcript and system events appear here...");
    m_cameraPreview = new QLabel("Camera stopped", central);
    m_cameraPreview->setAlignment(Qt::AlignCenter);
    m_cameraPreview->setMinimumSize(300, 220);
    m_cameraPreview->setStyleSheet("background:#111;color:#aaa;border:1px solid #444;border-radius:8px;");
    auto* right = new QVBoxLayout();
    right->addWidget(new QLabel("VISUAL PERCEPTION", central));
    right->addWidget(m_cameraPreview, 1);
    auto* mathBox = new QGroupBox("FOX MATH", central);
    auto* mathLayout = new QVBoxLayout(mathBox);
    auto* mathHint = new QLabel("Local commands — no key needed:\n/math 12 * 4 (Standard + FoxMath)\n/news — top stories right now\n/weather [city] — live forecast\n/remember <fact> — FOX keeps it\n/move <axis 0-6> <amount> · /rotate <a> <b> <deg> · /dims <3-7>", mathBox);
    mathHint->setWordWrap(true);
    mathLayout->addWidget(mathHint);
    right->addWidget(mathBox);
    body->addWidget(m_transcript, 2);
    body->addLayout(right, 1);
    root->addLayout(body, 1);

    auto* composer = new QHBoxLayout();
    m_message = new QLineEdit(central);
    m_message->setPlaceholderText("Talk to FOX or type a message...");
    auto* send = new QPushButton("Send", central);
    composer->addWidget(m_message, 1);
    composer->addWidget(send);
    root->addLayout(composer);
    setCentralWidget(central);

    connect(m_connectButton, &QPushButton::clicked, this, [this]() {
        if (m_connected) disconnectLive(); else connectLive();
    });
    connect(send, &QPushButton::clicked, this, &CallVarsWindow::sendText);
    connect(m_message, &QLineEdit::returnPressed, this, &CallVarsWindow::sendText);
    connect(m_cameraButton, &QPushButton::clicked, this, [this]() {
        if (m_camera) stopCamera(); else startCamera();
    });
    appendTranscript("FOX", m_fox.greeting(m_memory.name()));
    if (m_memory.hasMemory()) {
        appendTranscript("FOX", "I remember you: " + m_memory.recallSummary() + ".");
    }
}

QString CallVarsWindow::apiKey() const {
    const QString fromEnvironment = qEnvironmentVariable("OPENAI_API_KEY");
    return fromEnvironment.isEmpty() ? m_key->text().trimmed() : fromEnvironment;
}

void CallVarsWindow::connectLive() {
    const QString key = apiKey();
    if (key.isEmpty()) {
        QMessageBox::warning(this, "API key required", "Enter an OpenAI API key or set OPENAI_API_KEY in your Windows environment.");
        return;
    }
    QNetworkRequest request(QUrl("wss://api.openai.com/v1/realtime?model=gpt-realtime"));
    request.setRawHeader("Authorization", QByteArray("Bearer ") + key.toUtf8());
    request.setRawHeader("OpenAI-Safety-Identifier", "callvars-desktop-user");
    setStatus("Connecting...");
    m_socket->open(request);
}

void CallVarsWindow::disconnectLive() {
    stopAudio();
    m_socket->close();
}

void CallVarsWindow::sendJson(const QJsonObject& object) {
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState) return;
    m_socket->sendTextMessage(QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact)));
}

void CallVarsWindow::sendText() {
    const QString text = m_message->text().trimmed();
    if (text.isEmpty()) return;
    m_message->clear();
    appendTranscript("YOU", text);
    if (handleLocalCommand(text)) return;
    if (!m_connected) {
        appendTranscript("SYSTEM", "Connect FOX to send a live AI message.");
        return;
    }
    QJsonObject content{{"type", "input_text"}, {"text", text}};
    QJsonObject item{{"type", "message"}, {"role", "user"}, {"content", QJsonArray{content}}};
    sendJson(QJsonObject{{"type", "conversation.item.create"}, {"item", item}});
    sendJson(QJsonObject{{"type", "response.create"}});
    m_storage.appendLog("USER_TEXT", text);
}

// Local commands run without a key and without spending a model call.
// Returns true when the text was answered locally.
bool CallVarsWindow::handleLocalCommand(const QString& text) {
    const QString low = text.toLower();
    if (text.startsWith("/math ", Qt::CaseInsensitive)) {
        const QString result = m_math.calculate(text.mid(6));
        appendTranscript("FOX MATH", result);
        m_storage.appendLog("MATH", text + " = " + result);
        return true;
    }
    if (text.startsWith("/draft ", Qt::CaseInsensitive)) {
        const bool ok = m_mail.saveDraft(QStringLiteral("unspecified"), QStringLiteral("Call-Vars draft"), text.mid(7));
        appendTranscript("FOX MAIL", ok ? "Draft saved locally." : "Could not save draft.");
        return true;
    }
    // Memory: teach, recall, name.
    if (text.startsWith("/remember ", Qt::CaseInsensitive)) {
        m_memory.addFact(text.mid(10).trimmed());
        appendTranscript("FOX", "Kept. I will remember that.");
        return true;
    }
    if (text.startsWith("/name ", Qt::CaseInsensitive)) {
        m_memory.setName(text.mid(6).trimmed());
        appendTranscript("FOX", "Good to meet you, " + m_memory.name() + ". I will remember that.");
        return true;
    }
    if (text.compare("/memory", Qt::CaseInsensitive) == 0 ||
        low.contains("what do you remember") || low.contains("what do you know about me")) {
        appendTranscript("FOX", m_memory.hasMemory()
            ? "Here is what I am holding for you: " + m_memory.recallSummary() + "."
            : "You have not given me anything to remember yet. Say \"/remember ...\" or tell me your name.");
        return true;
    }
    if (low.startsWith("my name is ") || low.startsWith("call me ")) {
        const int skip = low.startsWith("my name is ") ? 11 : 8;
        QString name = text.mid(skip).trimmed().split(' ').first();
        if (!name.isEmpty()) {
            name[0] = name[0].toUpper();
            m_memory.setName(name);
            appendTranscript("FOX", "Good to meet you, " + name + ". I will remember that.");
            return true;
        }
    }
    if (low.contains("what is my name") || low.contains("who am i")) {
        appendTranscript("FOX", m_memory.name().isEmpty()
            ? "You have not told me your name yet. Say \"my name is ...\" and I will hold onto it."
            : "You are " + m_memory.name() + " — you told me yourself, and a fox does not forget a name given in his own den.");
        return true;
    }
    // Live news and weather.
    const bool wantsNews = (low.contains("news") &&
        (low.contains("top") || low.contains("today") || low.contains("latest") ||
         low.contains("headline") || low.contains("stories") || low.contains("happening"))) ||
        low.trimmed() == "news" || low.trimmed() == "what is the news";
    if (text.compare("/news", Qt::CaseInsensitive) == 0 || wantsNews) {
        appendTranscript("FOX", "Checking the news…");
        m_live->fetchNews();
        return true;
    }
    if (text.startsWith("/weather", Qt::CaseInsensitive) || low.contains("weather")) {
        const bool tomorrow = low.contains("tomorrow");
        QString city;
        const int inPos = low.indexOf("weather in ");
        const int forPos = low.indexOf("weather for ");
        if (inPos >= 0 || forPos >= 0) {
            const int start = (inPos >= 0 ? inPos + 11 : forPos + 12);
            QString rest = text.mid(start).trimmed();
            rest.remove(QRegularExpression("\\s+tomorrow\\s*$", QRegularExpression::CaseInsensitiveOption));
            city = rest.trimmed();
        }
        appendTranscript("FOX", "Checking the weather…");
        m_live->fetchWeather(city, tomorrow);
        return true;
    }
    // Ecosystem: Saul's world, answered locally.
    const QString eco = FoxKnowledge::answer(text);
    if (!eco.isEmpty()) {
        appendTranscript("FOX", eco);
        return true;
    }
    // Opinions: answered locally when offline; the live model handles
    // them with the same stances when connected.
    if (low.contains("what do you think") || low.contains("your opinion") ||
        low.contains("do you agree") || low.contains("better than")) {
        if (!m_connected) {
            appendTranscript("FOX", FoxCharacter::opinionReply(text));
            return true;
        }
    }
    // 3D-7D spatial commands (the console program's engine, ported).
    if (text.startsWith("/move ", Qt::CaseInsensitive)) {
        const QStringList parts = text.mid(6).split(' ', Qt::SkipEmptyParts);
        bool okAxis = false, okAmount = false;
        const int axis = parts.value(0).toInt(&okAxis);
        const double amount = parts.value(1).toDouble(&okAmount);
        if (okAxis && okAmount && axis >= 0 && axis < FoxSpatial::kMaxDimensions) {
            m_position[axis] += amount;
            appendTranscript("FOX", "Fox moved. " + spatialStatus());
        } else {
            appendTranscript("FOX", "Use /move <axis 0-6> <amount> — axes are 0=X 1=Y 2=Z 3=W 4=V 5=U 6=T.");
        }
        return true;
    }
    if (text.startsWith("/rotate ", Qt::CaseInsensitive)) {
        const QStringList parts = text.mid(8).split(' ', Qt::SkipEmptyParts);
        bool okA = false, okB = false, okD = false;
        const int a = parts.value(0).toInt(&okA);
        const int b = parts.value(1).toInt(&okB);
        const double deg = parts.value(2).toDouble(&okD);
        if (okA && okB && okD) {
            m_dims.rotatePlane(m_position, a, b, deg);
            appendTranscript("FOX", "Fox rotated. " + spatialStatus());
        } else {
            appendTranscript("FOX", "Use /rotate <axis A> <axis B> <degrees>.");
        }
        return true;
    }
    if (text.startsWith("/dims ", Qt::CaseInsensitive)) {
        bool ok = false;
        const int d = text.mid(6).trimmed().toInt(&ok);
        if (ok && m_dims.setDimensions(d)) {
            appendTranscript("FOX", "Dimensional space set to " + QString::number(d) + "D. " + spatialStatus());
        } else {
            appendTranscript("FOX", "Choose between 3D and 7D: /dims 3 to /dims 7.");
        }
        return true;
    }
    if (text.compare("/where", Qt::CaseInsensitive) == 0 || low.contains("where is the fox")) {
        appendTranscript("FOX", spatialStatus());
        return true;
    }
    return false;
}

QString CallVarsWindow::spatialStatus() const {
    QStringList coords;
    for (int i = 0; i < m_dims.getDimensions(); ++i)
        coords.push_back(QString::number(m_position[i], 'g', 4));
    const auto projected = m_dims.project(m_position);
    return QStringLiteral("Fox position (%1D): %2. Projected 3D: %3 %4 %5.")
        .arg(QString::number(m_dims.getDimensions()), coords.join(" "),
             QString::number(projected[0], 'g', 4),
             QString::number(projected[1], 'g', 4),
             QString::number(projected[2], 'g', 4));
}

void CallVarsWindow::onNewsReady(const QString& text) {
    appendTranscript("FOX", text);
    m_storage.appendLog("LIVE_NEWS", text.left(200));
}

void CallVarsWindow::onWeatherReady(const QString& text) {
    appendTranscript("FOX", text);
    m_storage.appendLog("LIVE_WEATHER", text);
}

void CallVarsWindow::onLiveFailed(const QString& what) {
    if (what == "news") {
        appendTranscript("FOX", "I could not reach the news just now. The feed did not answer — try again in a moment.");
    } else {
        appendTranscript("FOX", "I could not reach the weather just now. The forecast service did not answer — try again in a moment.");
    }
}

void CallVarsWindow::startAudio() {
    const auto format = pcmFormat();
    const auto input = QMediaDevices::defaultAudioInput();
    const auto output = QMediaDevices::defaultAudioOutput();
    if (input.isNull() || output.isNull()) {
        setStatus("Connected, but microphone or speaker is unavailable");
        return;
    }
    if (!input.isFormatSupported(format) || !output.isFormatSupported(format)) {
        setStatus("Audio device does not support 24 kHz mono PCM. Use a compatible device.");
        return;
    }
    m_audioSource = new QAudioSource(input, format, this);
    m_audioSink = new QAudioSink(output, format, this);
    m_micDevice = m_audioSource->start();
    m_speakerDevice = m_audioSink->start();
    if (m_micDevice) connect(m_micDevice, &QIODevice::readyRead, this, &CallVarsWindow::onMicReady);
    setStatus("Connected — microphone streaming; server VAD enabled");
}

void CallVarsWindow::stopAudio() {
    if (m_audioSource) { m_audioSource->stop(); m_audioSource->deleteLater(); m_audioSource = nullptr; }
    if (m_audioSink) { m_audioSink->stop(); m_audioSink->deleteLater(); m_audioSink = nullptr; }
    m_micDevice = nullptr;
    m_speakerDevice = nullptr;
}

void CallVarsWindow::onMicReady() {
    if (!m_connected || !m_micDevice) return;
    const QByteArray pcm = m_micDevice->readAll();
    if (pcm.isEmpty()) return;
    sendJson(QJsonObject{{"type", "input_audio_buffer.append"},
                         {"audio", QString::fromLatin1(pcm.toBase64())}});
}

void CallVarsWindow::playPcmChunk(const QByteArray& bytes) {
    if (!m_speakerDevice || bytes.isEmpty()) return;
    m_speakerDevice->write(bytes);
    m_playing = true;
    setFoxState("SPEAKING");
}

void CallVarsWindow::onSocketText(const QString& message) {
    const QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) return;
    const QJsonObject event = doc.object();
    const QString type = event.value("type").toString();

    if (type == "response.output_audio.delta") {
        playPcmChunk(QByteArray::fromBase64(event.value("delta").toString().toLatin1()));
    } else if (type == "response.output_audio_transcript.delta" || type == "response.output_text.delta") {
        const QString delta = event.value("delta").toString();
        if (!delta.isEmpty()) {
            m_transcript->moveCursor(QTextCursor::End);
            m_transcript->insertPlainText(delta);
        }
    } else if (type == "response.output_audio_transcript.done" || type == "response.output_text.done") {
        m_transcript->appendPlainText("");
        setFoxState("LISTENING");
        m_playing = false;
    } else if (type == "input_audio_buffer.speech_started") {
        // Barge-in: cancel current generation and clear queued playback when the user speaks.
        sendJson(QJsonObject{{"type", "response.cancel"}});
        sendJson(QJsonObject{{"type", "output_audio_buffer.clear"}});
        if (m_audioSink) m_audioSink->reset();
        setFoxState("LISTENING — INTERRUPTED");
    } else if (type == "conversation.item.input_audio_transcription.completed") {
        appendTranscript("YOU (VOICE)", event.value("transcript").toString());
    } else if (type == "error") {
        const QString error = event.value("error").toObject().value("message").toString();
        appendTranscript("API ERROR", error);
        setStatus("API error: " + error);
    } else if (type == "session.updated") {
        appendTranscript("SYSTEM", "Realtime session configuration accepted.");
    }
}

void CallVarsWindow::startCamera() {
    const auto cameras = QMediaDevices::videoInputs();
    if (cameras.isEmpty()) {
        setStatus("No camera detected");
        return;
    }
    m_camera = new QCamera(cameras.first(), this);
    m_captureSession = new QMediaCaptureSession(this);
    m_videoSink = new QVideoSink(this);
    m_captureSession->setCamera(m_camera);
    m_captureSession->setVideoSink(m_videoSink);
    connect(m_videoSink, &QVideoSink::videoFrameChanged, this, &CallVarsWindow::onVideoFrame);
    m_camera->start();
    m_cameraTimer->start();
    m_cameraButton->setText("Stop camera");
    setStatus("Camera active — frames are sent to FOX while connected");
}

void CallVarsWindow::stopCamera() {
    if (m_camera) { m_camera->stop(); m_camera->deleteLater(); m_camera = nullptr; }
    if (m_captureSession) { m_captureSession->deleteLater(); m_captureSession = nullptr; }
    if (m_videoSink) { m_videoSink->deleteLater(); m_videoSink = nullptr; }
    if (m_cameraTimer) m_cameraTimer->stop();
    m_cameraButton->setText("Start camera");
    m_cameraPreview->setText("Camera stopped");
}

void CallVarsWindow::onVideoFrame(const QVideoFrame& frame) {
    QVideoFrame copy(frame);
    if (!copy.map(QVideoFrame::ReadOnly)) return;
    m_latestFrame = copy.toImage().convertToFormat(QImage::Format_RGB888);
    copy.unmap();
    if (!m_latestFrame.isNull()) {
        m_cameraPreview->setPixmap(QPixmap::fromImage(m_latestFrame).scaled(
            m_cameraPreview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

QByteArray CallVarsWindow::imageAsDataUrl(const QImage& image) const {
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.scaled(768, 768, Qt::KeepAspectRatio, Qt::SmoothTransformation).save(&buffer, "JPEG", 75);
    return "data:image/jpeg;base64," + bytes.toBase64();
}

void CallVarsWindow::captureFrame() {
    if (!m_connected || m_latestFrame.isNull()) return;
    const QString dataUrl = QString::fromLatin1(imageAsDataUrl(m_latestFrame));
    QJsonObject imageContent{{"type", "input_image"}, {"image_url", dataUrl}, {"detail", "low"}};
    QJsonObject promptContent{{"type", "input_text"}, {"text", "Camera frame update. Describe only what is visibly supported; do not infer identity or hidden details."}};
    QJsonObject item{{"type", "message"}, {"role", "user"}, {"content", QJsonArray{promptContent, imageContent}}};
    sendJson(QJsonObject{{"type", "conversation.item.create"}, {"item", item}});
    m_storage.appendLog("VISION", "Camera frame transmitted to live session");
}

void CallVarsWindow::setStatus(const QString& status) { m_status->setText(status); }

void CallVarsWindow::setFoxState(const QString& state) {
    QString face = "◢◣\n FOX \n◥◤";
    if (state.startsWith("SPEAKING")) face = "◢◣\n F◡X \n◥◤";
    else if (state.startsWith("LISTENING")) face = "◢◣\n F◉X \n◥◤";
    m_foxFace->setText(face + "\n" + state);
}

void CallVarsWindow::appendTranscript(const QString& who, const QString& text) {
    m_transcript->appendPlainText(QString("[%1] %2: %3")
        .arg(QDateTime::currentDateTime().toString("HH:mm:ss"), who, text));
}
