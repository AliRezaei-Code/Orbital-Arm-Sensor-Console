#pragma once

#include "comms/Protocol.h"
#include "comms/TelemetryMessages.h"
#include "core/TelemetryDispatcher.h"

#include <QObject>
#include <QUdpSocket>

namespace oasc::host {

Q_DECLARE_METATYPE(oasc::comms::Heartbeat)
Q_DECLARE_METATYPE(oasc::comms::HealthStatus)
Q_DECLARE_METATYPE(oasc::comms::JointState)
Q_DECLARE_METATYPE(oasc::comms::ImuSample)
Q_DECLARE_METATYPE(oasc::comms::CameraFrameHeader)
Q_DECLARE_METATYPE(oasc::comms::DepthFrameHeader)

/**
 * @brief Owns a UDP socket and surfaces telemetry via Qt signals.
 */
class TelemetryClient : public QObject {
    Q_OBJECT

public:
    /** @brief Constructs the client with a dispatcher hook. */
    explicit TelemetryClient(QObject* parent = nullptr);

    /** @brief Binds the UDP socket to the desired port. */
    bool start(quint16 port);

    /** @brief Stops listening and releases the socket. */
    void stop();

signals:
    /** @brief Emitted when socket bind state changes. */
    void connectionStatusChanged(bool connected);
    /** @brief Latest heartbeat payload. */
    void heartbeatReceived(const oasc::comms::Heartbeat& hb);
    /** @brief Latest health readings. */
    void healthReceived(const oasc::comms::HealthStatus& status);
    /** @brief Latest joint sample. */
    void jointReceived(const oasc::comms::JointState& state);
    /** @brief Latest IMU sample payload. */
    void imuReceived(const oasc::comms::ImuSample& sample);
    /** @brief Latest camera header. */
    void cameraReceived(const oasc::comms::CameraFrameHeader& header);
    /** @brief Latest depth header. */
    void depthReceived(const oasc::comms::DepthFrameHeader& header);

private slots:
    /** @brief Processes incoming UDP datagrams. */
    void handleReadyRead();

private:
    QUdpSocket socket_;
    bool bound_;
    oasc::comms::FrameStreamParser parser_;
    TelemetryDispatcher dispatcher_;
};

}  // namespace oasc::host
