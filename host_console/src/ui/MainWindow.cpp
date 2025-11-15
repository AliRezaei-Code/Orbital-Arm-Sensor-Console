#include "ui/MainWindow.h"

#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

namespace oasc::host {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), telemetry_(this) {
    qRegisterMetaType<oasc::comms::Heartbeat>();
    qRegisterMetaType<oasc::comms::HealthStatus>();
    qRegisterMetaType<oasc::comms::JointState>();
    qRegisterMetaType<oasc::comms::ImuSample>();
    qRegisterMetaType<oasc::comms::CameraFrameHeader>();
    qRegisterMetaType<oasc::comms::DepthFrameHeader>();

    auto* central = new QWidget(this);
    auto* root_layout = new QVBoxLayout(central);

    auto* form_layout = new QFormLayout();
    port_edit_ = new QLineEdit("5566", central);
    connect_button_ = new QPushButton("Connect", central);
    disconnect_button_ = new QPushButton("Disconnect", central);
    connection_label_ = new QLabel("Disconnected", central);
    heartbeat_label_ = new QLabel("Heartbeat: --", central);
    health_label_ = new QLabel("Health: --", central);
    imu_label_ = new QLabel("IMU: --", central);
    log_view_ = new QPlainTextEdit(central);
    log_view_->setReadOnly(true);

    form_layout->addRow("Listen Port", port_edit_);
    form_layout->addRow("Connection", connection_label_);

    auto* button_row = new QHBoxLayout();
    button_row->addWidget(connect_button_);
    button_row->addWidget(disconnect_button_);

    root_layout->addLayout(form_layout);
    root_layout->addLayout(button_row);
    root_layout->addWidget(heartbeat_label_);
    root_layout->addWidget(health_label_);
    root_layout->addWidget(imu_label_);
    root_layout->addWidget(log_view_);

    setCentralWidget(central);
    setWindowTitle("Orbital Arm Sensor Console");

    connect(connect_button_, &QPushButton::clicked, this, &MainWindow::handleConnect);
    connect(disconnect_button_, &QPushButton::clicked, this, &MainWindow::handleDisconnect);

    setupTelemetryBindings();
}

void MainWindow::handleConnect() {
    const bool ok = telemetry_.start(static_cast<quint16>(port_edit_->text().toUShort()));
    appendLog(ok ? "Listening for telemetry" : "Failed to bind listening socket");
}

void MainWindow::handleDisconnect() {
    telemetry_.stop();
    appendLog("Telemetry capture stopped");
}

void MainWindow::updateConnectionLabel(bool connected) {
    connection_label_->setText(connected ? "Connected" : "Disconnected");
}

void MainWindow::appendLog(const QString& message) {
    const auto timestamp = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    log_view_->appendPlainText(QString("[%1] %2").arg(timestamp, message));
}

void MainWindow::setupTelemetryBindings() {
    connect(&telemetry_, &TelemetryClient::connectionStatusChanged, this,
            &MainWindow::updateConnectionLabel);

    connect(&telemetry_, &TelemetryClient::heartbeatReceived, this,
            [this](const oasc::comms::Heartbeat& hb) {
                heartbeat_label_->setText(
                    QString("Heartbeat: %1 ms, fw 0x%2").arg(hb.uptime_ms).arg(hb.firmware_version, 8, 16, QChar('0')));
            });

    connect(&telemetry_, &TelemetryClient::healthReceived, this,
            [this](const oasc::comms::HealthStatus& status) {
                health_label_->setText(QString("Health: %1 C / %2 V / flags 0x%3")
                                           .arg(status.temperature_c, 0, 'f', 1)
                                           .arg(status.supply_voltage_v, 0, 'f', 1)
                                           .arg(status.error_flags, 0, 16));
            });

    connect(&telemetry_, &TelemetryClient::imuReceived, this,
            [this](const oasc::comms::ImuSample& sample) {
                imu_label_->setText(QString("IMU: gy=(%1, %2, %3)")
                                        .arg(sample.gx, 0, 'f', 2)
                                        .arg(sample.gy, 0, 'f', 2)
                                        .arg(sample.gz, 0, 'f', 2));
            });

    connect(&telemetry_, &TelemetryClient::jointReceived, this,
            [this](const oasc::comms::JointState& state) {
                appendLog(QString("Joint %1 pos=%.2f vel=%.2f")
                              .arg(state.joint_id)
                              .arg(state.position_rad)
                              .arg(state.velocity_rad_s));
            });

    connect(&telemetry_, &TelemetryClient::cameraReceived, this,
            [this](const oasc::comms::CameraFrameHeader& header) {
                appendLog(QString("Camera frame %1 %2x%3")
                              .arg(header.frame_id)
                              .arg(header.width)
                              .arg(header.height));
            });

    connect(&telemetry_, &TelemetryClient::depthReceived, this,
            [this](const oasc::comms::DepthFrameHeader& header) {
                appendLog(QString("Depth frame %1 %2x%3")
                              .arg(header.frame_id)
                              .arg(header.width)
                              .arg(header.height));
            });
}

}  // namespace oasc::host
