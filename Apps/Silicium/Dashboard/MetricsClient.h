// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QMap>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>

class QNetworkReply;

// A single value provided by an emulator
struct Metric {

    QString name;
    QMap<QString, QString> labels;
    double value = 0.0;
};

using Metrics = QList<Metric>;

/* Receives live data from the Prometheus server of a running emulator
 *
 * Every emulator needs a port of its own. After start(), the client proposes a
 * free one (portNeeded) and waits until the emulator has reported the port it
 * actually uses (setPort). From then on, it fetches the data periodically. If
 * the server disappears, the client asks for a port again.
 */
class MetricsClient : public QObject {

    Q_OBJECT

    // Time between two port requests and between two data requests
    static constexpr int portInterval = 1000;
    static constexpr int dataInterval = 200;

    // Number of unanswered port requests before the client gives up
    static constexpr int maxAttempts = 30;

    QNetworkAccessManager m_network;
    QNetworkReply *m_reply = nullptr;
    QTimer m_timer;

    // The port of the server (0 if unknown)
    int m_port = 0;
    int m_attempts = 0;

    // Limits the log output
    bool m_isFirst = true;
    QElapsedTimer m_lastLog;

  public:

    explicit MetricsClient(QObject *parent = nullptr);
    ~MetricsClient();

    void start();
    void stop();
    void setPort(int port);

    // Translates the Prometheus text format. Malformed lines are ignored.
    static Metrics parse(const QByteArray &text);

    // Returns a port that is currently not in use (0 on failure)
    static int findFreePort();

  signals:

    // The emulator should start its server, using this port if it has none yet
    void portNeeded(int proposal);

    // New data has arrived
    void received(const Metrics &metrics);

  private:

    void tick();
    void requestPort();
    void requestData();
    void processReply(QNetworkReply *reply);
    void log(const QByteArray &text, const Metrics &metrics);
};
