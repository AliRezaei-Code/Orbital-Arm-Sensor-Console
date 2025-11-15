#include "core/TelemetryClient.h"

#include <QHostAddress>

namespace oasc::host {

TelemetryClient::TelemetryClient(QObject* parent)
    : QObject(parent),
      socket_(this),
      bound_(false),
      dispatcher_({
          [this](const oasc::comms::Heartbeat& hb) { emit heartbeatReceived(hb); },
          [this](const oasc::comms::HealthStatus& hs) { emit healthReceived(hs); },
          [this](const oasc::comms::JointState& js) { emit jointReceived(js); },
          [this](const oasc::comms::ImuSample& imu) { emit imuReceived(imu); },
          [this](const oasc::comms::CameraFrameHeader& cam) { emit cameraReceived(cam); },
          [this](const oasc::comms::DepthFrameHeader& depth) { emit depthReceived(depth); },
      }) {
    connect(&socket_, &QUdpSocket::readyRead, this, &TelemetryClient::handleReadyRead);
}

bool TelemetryClient::start(quint16 port) {
    if (bound_) {
        return true;
    }
    if (!socket_.bind(QHostAddress::AnyIPv4, port, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        emit connectionStatusChanged(false);
        return false;
    }
    bound_ = true;
    emit connectionStatusChanged(true);
    return true;
}

void TelemetryClient::stop() {
    if (!bound_) {
        return;
    }
    socket_.close();
    bound_ = false;
    emit connectionStatusChanged(false);
}

void TelemetryClient::handleReadyRead() {
    while (socket_.hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(static_cast<int>(socket_.pendingDatagramSize()));
        socket_.readDatagram(datagram.data(), datagram.size());

        const auto frames = parser_.ingest(oasc::comms::ByteSpan(
            reinterpret_cast<const std::uint8_t*>(datagram.constData()),
            static_cast<std::size_t>(datagram.size())));
        for (const auto& frame : frames) {
            dispatcher_.dispatch(frame);
        }
    }
}

}  // namespace oasc::host
