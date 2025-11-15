#pragma once

#include "core/TelemetryClient.h"

#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>

namespace oasc::host {

/**
 * @brief Minimal operator console window that surfaces telemetry counters.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    /** @brief Creates widgets and wires telemetry subscriptions. */
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    /** @brief Reads UI fields and starts the telemetry client. */
    void handleConnect();
    /** @brief Stops telemetry capture. */
    void handleDisconnect();

private:
    /** @brief Updates UI text describing connection state. */
    void updateConnectionLabel(bool connected);
    /** @brief Appends formatted log lines into the console view. */
    void appendLog(const QString& message);
    /** @brief Wires TelemetryClient signals to UI slots. */
    void setupTelemetryBindings();

    TelemetryClient telemetry_;
    QLineEdit* port_edit_;
    QPushButton* connect_button_;
    QPushButton* disconnect_button_;
    QLabel* connection_label_;
    QLabel* heartbeat_label_;
    QLabel* health_label_;
    QLabel* imu_label_;
    QPlainTextEdit* log_view_;
};

}  // namespace oasc::host
