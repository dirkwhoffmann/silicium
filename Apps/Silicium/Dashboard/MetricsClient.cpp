// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "MetricsClient.h"
#include "Logger.h"

#include <QHostAddress>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTcpServer>
#include <cmath>

MetricsClient::MetricsClient(QObject *parent) : QObject(parent)
{
    // The emulators run on this computer
    m_network.setProxy(QNetworkProxy::NoProxy);

    connect(&m_timer, &QTimer::timeout, this, &MetricsClient::tick);
}

MetricsClient::~MetricsClient()
{
    stop();
}

void
MetricsClient::start()
{
    stop();

    m_attempts = 0;
    m_isFirst = true;
    m_timer.start(portInterval);
    requestPort();
}

void
MetricsClient::stop()
{
    m_timer.stop();
    m_port = 0;

    if (auto *reply = m_reply) {

        // Forget the reply first, because abort() emits finished()
        m_reply = nullptr;
        reply->abort();
    }
}

void
MetricsClient::setPort(int port)
{
    if (!m_timer.isActive() || m_port == port || port <= 0 || port > 65535) return;

    qCDebug(siLog) << "Metrics: Reading from port" << port;

    m_port = port;
    m_timer.start(dataInterval);
}

int
MetricsClient::findFreePort()
{
    // The system chooses the port
    QTcpServer server;
    return server.listen(QHostAddress::LocalHost, 0) ? server.serverPort() : 0;
}

void
MetricsClient::tick()
{
    if (m_port) requestData(); else requestPort();
}

void
MetricsClient::requestPort()
{
    if (m_attempts++ == maxAttempts) {

        qCWarning(siLog) << "Metrics: The emulator does not provide any data.";
        m_timer.stop();
        return;
    }
    if (const auto port = findFreePort()) emit portNeeded(port);
}

void
MetricsClient::requestData()
{
    // Skip this turn if the emulator hasn't answered yet
    if (m_reply) return;

    QNetworkRequest request(QUrl(QString("http://127.0.0.1:%1/metrics").arg(m_port)));
    request.setTransferTimeout(2000);

    // An open connection would occupy a thread of the server all the time
    request.setRawHeader("Connection", "close");

    m_reply = m_network.get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this, reply = m_reply] { processReply(reply); });
}

void
MetricsClient::processReply(QNetworkReply *reply)
{
    reply->deleteLater();

    // Ignore requests that have been cancelled
    if (reply != m_reply) return;
    m_reply = nullptr;

    if (reply->error() != QNetworkReply::NoError) {

        qCDebug(siLog).noquote() << "Metrics: Connection lost:" << reply->errorString();

        // The server may have been turned off or moved to another port
        m_port = 0;
        m_timer.start(portInterval);
        return;
    }

    const auto text = reply->readAll();
    const auto metrics = parse(text);

    m_attempts = 0;
    log(text, metrics);
    emit received(metrics);
}

void
MetricsClient::log(const QByteArray &text, const Metrics &metrics)
{
    // Show the first packet in full
    if (m_isFirst) {

        m_isFirst = false;
        m_lastLog.start();
        qCDebug(siLog).noquote() << "Metrics: Received\n" + QString::fromUtf8(text);
        return;
    }

    // Summarize the other packets once per second
    if (m_lastLog.elapsed() < 1000) return;
    m_lastLog.start();

    QStringList items;
    for (const auto &metric : metrics) {
        for (const auto *suffix : { "_cpu_load", "_fps", "_audio_fill_level" }) {

            if (metric.name.endsWith(QLatin1String(suffix))) {
                items << metric.name + " = " + QString::number(metric.value, 'f', 2);
            }
        }
    }
    qCDebug(siLog).noquote() << "Metrics:" << items.join(", ") << QString("(%1 values)").arg(metrics.size());
}

Metrics
MetricsClient::parse(const QByteArray &text)
{
    // <name>{<label>="<value>",...} <number>
    static const QRegularExpression line(
        R"(^([a-zA-Z_:][a-zA-Z0-9_:]*)\s*(?:\{((?:[^"}]|"(?:[^"\\]|\\.)*")*)\})?\s+(\S+))");
    static const QRegularExpression label(
        R"lit(([a-zA-Z_][a-zA-Z0-9_]*)\s*=\s*"((?:[^"\\]|\\.)*)")lit");

    Metrics result;

    for (const auto &row : QString::fromUtf8(text).split('\n')) {

        // Comments start with '#' and don't match, too
        const auto match = line.match(row.trimmed());
        if (!match.hasMatch()) continue;

        bool ok;
        Metric metric { .name = match.captured(1), .value = match.captured(3).toDouble(&ok) };
        if (!ok || !std::isfinite(metric.value)) continue;

        for (auto it = label.globalMatch(match.captured(2)); it.hasNext(); ) {

            const auto item = it.next();
            metric.labels[item.captured(1)] = item.captured(2);
        }
        result << metric;
    }
    return result;
}
