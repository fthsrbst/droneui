#include "mainwindow.h"

#include <QAction>
#include <QCoreApplication>
#include <QFile>
#include <QGroupBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QFrame>
#include <QFont>
#include <cmath>

namespace {
constexpr int kStatusRefreshMs = 2000;
constexpr int kRosRefreshMs = 2500;
constexpr int kTelemetryRefreshMs = 500;
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUi();
    setupMenus();

    statusTimer_ = new QTimer(this);
    connect(statusTimer_, &QTimer::timeout, this, &MainWindow::updateStatuses);
    statusTimer_->start(kStatusRefreshMs);

    rosTimer_ = new QTimer(this);
    connect(rosTimer_, &QTimer::timeout, this, &MainWindow::refreshRosTopics);
    rosTimer_->start(kRosRefreshMs);

    telemetryTimer_ = new QTimer(this);
    connect(telemetryTimer_, &QTimer::timeout, this, &MainWindow::updateTelemetry);
    telemetryTimer_->start(kTelemetryRefreshMs);

    updateStatuses();
    refreshRosTopics();
    updateTelemetry();
}

void MainWindow::setupUi() {
    auto *central = new QWidget(this);
    auto *mainLayout = new QHBoxLayout(central);
    
    // Left panel - Quick Actions and Status
    auto *leftPanel = new QWidget(central);
    leftPanel->setFixedWidth(280);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    
    // Quick Actions
    leftLayout->addWidget(createQuickActionsPanel());
    
    // Telemetry Summary
    auto *telemetrySummary = new QGroupBox(tr("Telemetry"), leftPanel);
    auto *telGrid = new QGridLayout(telemetrySummary);
    
    armStatusLabel_ = new QLabel(tr("DISARMED"), telemetrySummary);
    armStatusLabel_->setStyleSheet("font-weight: bold; color: #c0392b; font-size: 14px;");
    armStatusLabel_->setAlignment(Qt::AlignCenter);
    
    flightModeLabel_ = new QLabel(tr("---"), telemetrySummary);
    flightModeLabel_->setStyleSheet("font-weight: bold; font-size: 12px;");
    flightModeLabel_->setAlignment(Qt::AlignCenter);
    
    auto addTelRow = [&](int row, const QString &label, QLabel *&valueLabel) {
        auto *lbl = new QLabel(label, telemetrySummary);
        lbl->setStyleSheet("color: #666;");
        valueLabel = new QLabel("---", telemetrySummary);
        valueLabel->setAlignment(Qt::AlignRight);
        telGrid->addWidget(lbl, row, 0);
        telGrid->addWidget(valueLabel, row, 1);
    };
    
    telGrid->addWidget(new QLabel(tr("Status:"), telemetrySummary), 0, 0);
    telGrid->addWidget(armStatusLabel_, 0, 1);
    telGrid->addWidget(new QLabel(tr("Mode:"), telemetrySummary), 1, 0);
    telGrid->addWidget(flightModeLabel_, 1, 1);
    
    auto *sep1 = new QFrame(telemetrySummary);
    sep1->setFrameShape(QFrame::HLine);
    telGrid->addWidget(sep1, 2, 0, 1, 2);
    
    addTelRow(3, tr("Position X:"), posXLabel_);
    addTelRow(4, tr("Position Y:"), posYLabel_);
    addTelRow(5, tr("Altitude:"), posZLabel_);
    addTelRow(6, tr("Velocity:"), velLabel_);
    addTelRow(7, tr("Heading:"), headingLabel_);
    
    auto *sep2 = new QFrame(telemetrySummary);
    sep2->setFrameShape(QFrame::HLine);
    telGrid->addWidget(sep2, 8, 0, 1, 2);
    
    addTelRow(9, tr("GPS:"), gpsLabel_);
    addTelRow(10, tr("Satellites:"), satellitesLabel_);
    
    telGrid->addWidget(new QLabel(tr("Battery:"), telemetrySummary), 11, 0);
    batteryLabel_ = new QLabel("---", telemetrySummary);
    batteryLabel_->setAlignment(Qt::AlignRight);
    telGrid->addWidget(batteryLabel_, 11, 1);
    
    batteryBar_ = new QProgressBar(telemetrySummary);
    batteryBar_->setRange(0, 100);
    batteryBar_->setValue(0);
    batteryBar_->setTextVisible(true);
    batteryBar_->setFormat("%p%");
    telGrid->addWidget(batteryBar_, 12, 0, 1, 2);
    
    leftLayout->addWidget(telemetrySummary);
    leftLayout->addStretch();
    
    mainLayout->addWidget(leftPanel);
    
    // Right panel - Tabs
    tabWidget_ = new QTabWidget(central);
    tabWidget_->addTab(createServicesTab(), tr("Services"));
    tabWidget_->addTab(createTelemetryTab(), tr("Telemetry Log"));
    tabWidget_->addTab(createRosTab(), tr("ROS 2"));
    
    mainLayout->addWidget(tabWidget_, 1);

    setCentralWidget(central);
    setWindowTitle(tr("Drone Control Panel"));
    resize(1000, 700);
    statusBar()->showMessage(tr("Ready"));
}

QWidget* MainWindow::createQuickActionsPanel() {
    auto *group = new QGroupBox(tr("Quick Actions"));
    auto *layout = new QGridLayout(group);
    
    armBtn_ = new QPushButton(tr("ARM"), group);
    armBtn_->setStyleSheet("QPushButton { background-color: #27ae60; color: white; font-weight: bold; padding: 10px; } QPushButton:hover { background-color: #2ecc71; }");
    connect(armBtn_, &QPushButton::clicked, this, &MainWindow::quickArm);
    
    disarmBtn_ = new QPushButton(tr("DISARM"), group);
    disarmBtn_->setStyleSheet("QPushButton { background-color: #c0392b; color: white; font-weight: bold; padding: 10px; } QPushButton:hover { background-color: #e74c3c; }");
    connect(disarmBtn_, &QPushButton::clicked, this, &MainWindow::quickDisarm);
    
    takeoffBtn_ = new QPushButton(tr("TAKEOFF"), group);
    takeoffBtn_->setStyleSheet("QPushButton { background-color: #2980b9; color: white; font-weight: bold; padding: 10px; } QPushButton:hover { background-color: #3498db; }");
    connect(takeoffBtn_, &QPushButton::clicked, this, &MainWindow::quickTakeoff);
    
    landBtn_ = new QPushButton(tr("LAND"), group);
    landBtn_->setStyleSheet("QPushButton { background-color: #8e44ad; color: white; font-weight: bold; padding: 10px; } QPushButton:hover { background-color: #9b59b6; }");
    connect(landBtn_, &QPushButton::clicked, this, &MainWindow::quickLand);
    
    rtlBtn_ = new QPushButton(tr("RTL"), group);
    rtlBtn_->setStyleSheet("QPushButton { background-color: #d35400; color: white; font-weight: bold; padding: 10px; } QPushButton:hover { background-color: #e67e22; }");
    connect(rtlBtn_, &QPushButton::clicked, this, [this]() { sendMavlinkCommand("rtl"); });
    
    layout->addWidget(armBtn_, 0, 0);
    layout->addWidget(disarmBtn_, 0, 1);
    layout->addWidget(takeoffBtn_, 1, 0);
    layout->addWidget(landBtn_, 1, 1);
    layout->addWidget(rtlBtn_, 2, 0, 1, 2);
    
    return group;
}

QWidget* MainWindow::createServicesTab() {
    auto *widget = new QWidget();
    auto *layout = new QVBoxLayout(widget);
    
    auto *commandsGroup = new QGroupBox(tr("Service Controls"), widget);
    commandsPanel_ = commandsGroup;
    auto *commandsOuter = new QVBoxLayout(commandsGroup);
    commandsLayout_ = new QGridLayout();
    commandsLayout_->setColumnStretch(1, 1);
    commandsLayout_->setColumnStretch(2, 0);
    commandsLayout_->setColumnStretch(3, 0);
    commandsOuter->addLayout(commandsLayout_);

    addDefaultCommands();

    auto *addBox = new QGroupBox(tr("Add Custom Command"), commandsGroup);
    auto *addGrid = new QGridLayout(addBox);
    newNameEdit_ = new QLineEdit(addBox);
    newCmdEdit_ = new QLineEdit(addBox);
    newPatternEdit_ = new QLineEdit(addBox);
    newNameEdit_->setPlaceholderText(tr("Name"));
    newCmdEdit_->setPlaceholderText(tr("Command"));
    newPatternEdit_->setPlaceholderText(tr("Process pattern (for status)"));
    auto *addBtn = new QPushButton(tr("Add"), addBox);
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddCommand);

    addGrid->addWidget(new QLabel(tr("Name"), addBox), 0, 0);
    addGrid->addWidget(newNameEdit_, 0, 1);
    addGrid->addWidget(new QLabel(tr("Command"), addBox), 1, 0);
    addGrid->addWidget(newCmdEdit_, 1, 1);
    addGrid->addWidget(new QLabel(tr("Status pattern"), addBox), 2, 0);
    addGrid->addWidget(newPatternEdit_, 2, 1);
    addGrid->addWidget(addBtn, 0, 2, 3, 1);
    addBox->setLayout(addGrid);
    commandsOuter->addWidget(addBox);

    auto *hint = new QLabel(tr("You can edit command lines and run any terminal command."), commandsGroup);
    hint->setStyleSheet("color: #777; font-size: 11px;");
    commandsOuter->addWidget(hint);

    commandsGroup->setLayout(commandsOuter);
    layout->addWidget(commandsGroup);
    layout->addStretch();
    
    return widget;
}

QWidget* MainWindow::createTelemetryTab() {
    auto *widget = new QWidget();
    auto *layout = new QVBoxLayout(widget);
    
    auto *infoLabel = new QLabel(tr("Real-time telemetry data from the drone. Updates every 500ms."), widget);
    infoLabel->setStyleSheet("color: #666; font-size: 11px;");
    layout->addWidget(infoLabel);
    
    telemetryLog_ = new QPlainTextEdit(widget);
    telemetryLog_->setReadOnly(true);
    telemetryLog_->setPlaceholderText(tr("Telemetry data will appear here..."));
    telemetryLog_->setFont(QFont("Monospace", 9));
    layout->addWidget(telemetryLog_);
    
    auto *btnLayout = new QHBoxLayout();
    auto *clearBtn = new QPushButton(tr("Clear Log"), widget);
    connect(clearBtn, &QPushButton::clicked, telemetryLog_, &QPlainTextEdit::clear);
    btnLayout->addStretch();
    btnLayout->addWidget(clearBtn);
    layout->addLayout(btnLayout);
    
    return widget;
}

QWidget* MainWindow::createRosTab() {
    auto *widget = new QWidget();
    auto *layout = new QVBoxLayout(widget);
    
    auto *rosInfo = new QLabel(tr("Automatically refreshes \"ros2 topic list\" after sourcing /opt/ros/jazzy/setup.bash."), widget);
    rosInfo->setStyleSheet("color: #777; font-size: 11px;");

    rosTopics_ = new QPlainTextEdit(widget);
    rosTopics_->setReadOnly(true);
    rosTopics_->setPlaceholderText(tr("ros2 topic list output will appear here..."));
    rosTopics_->setFont(QFont("Monospace", 9));

    auto *rosButton = new QPushButton(tr("Refresh Now"), widget);
    connect(rosButton, &QPushButton::clicked, this, &MainWindow::refreshRosTopics);

    layout->addWidget(rosInfo);
    layout->addWidget(rosTopics_);
    
    auto *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    btnLayout->addWidget(rosButton);
    layout->addLayout(btnLayout);
    
    return widget;
}

void MainWindow::setupMenus() {
    auto *rosMenu = menuBar()->addMenu(tr("ROS 2"));
    auto *refreshAction = new QAction(tr("Refresh Topic List"), this);
    connect(refreshAction, &QAction::triggered, this, &MainWindow::refreshRosTopics);
    rosMenu->addAction(refreshAction);

    setupCommanderMenu();
    setupToolsMenu();
}

void MainWindow::setupCommanderMenu() {
    auto *cmdMenu = menuBar()->addMenu(tr("Commander"));
    
    // Direct MAVLink commands
    auto addMavCmd = [this, cmdMenu](const QString &title, const QString &mavCmd) {
        auto *act = new QAction(title, this);
        connect(act, &QAction::triggered, this, [this, mavCmd]() { 
            sendMavlinkCommand(mavCmd); 
        });
        cmdMenu->addAction(act);
    };

    // Basic flight commands using direct MAVLink
    addMavCmd(tr("Arm"), "arm");
    addMavCmd(tr("Disarm"), "disarm");
    cmdMenu->addSeparator();
    addMavCmd(tr("Takeoff (10m)"), "takeoff");
    addMavCmd(tr("Land"), "land");
    addMavCmd(tr("Return to Launch"), "rtl");
    cmdMenu->addSeparator();
    
    // Flight modes
    auto *modesMenu = cmdMenu->addMenu(tr("Flight Modes"));
    auto addMode = [this, modesMenu](const QString &title, const QString &mode) {
        auto *act = new QAction(title, this);
        connect(act, &QAction::triggered, this, [this, mode]() { 
            sendMavlinkCommand("mode:" + mode);
        });
        modesMenu->addAction(act);
    };
    
    addMode(tr("Manual"), "manual");
    addMode(tr("Altitude Hold"), "altitude");
    addMode(tr("Position Hold"), "posctl");
    addMode(tr("Offboard"), "offboard");
    addMode(tr("Mission"), "mission");
    addMode(tr("Loiter"), "loiter");
    addMode(tr("Stabilized"), "stabilized");
    
    cmdMenu->addSeparator();
    
    // Terminal-based commands for interactive shell
    auto *terminalCmd = new QAction(tr("Open PX4 Console (in terminal)"), this);
    connect(terminalCmd, &QAction::triggered, this, [this]() {
        startInTerminal("cd ~/PX4-Autopilot && ./Tools/mavlink_shell.py 0.0.0.0:14550");
    });
    cmdMenu->addAction(terminalCmd);
}

void MainWindow::addDefaultCommands() {
    addCommandRow(tr("PX4 SITL"), QStringLiteral("cd ~/PX4-Autopilot && make px4_sitl none_iris"), QStringLiteral("px4_sitl"));
    addCommandRow(tr("Micro XRCE Agent"), QStringLiteral("MicroXRCEAgent udp4 -p 8888"), QStringLiteral("MicroXRCEAgent"));
    addCommandRow(tr("QGroundControl"), QStringLiteral("env LD_LIBRARY_PATH= ~/QGroundControl.AppImage"), QStringLiteral("QGroundControl"));
    addCommandRow(tr("Isaac Sim"), QStringLiteral("~/isaacsim/isaac-sim.sh"), QStringLiteral("isaac-sim.sh"));
}

void MainWindow::addCommandRow(const QString &name, const QString &command, const QString &pattern) {
    if (!commandsLayout_) return;

    CommandRow entry{name, command, pattern};
    entry.commandEdit = new QLineEdit(command, commandsPanel_);
    entry.runButton = new QPushButton(tr("Start"), commandsPanel_);
    entry.stopButton = new QPushButton(tr("Stop"), commandsPanel_);
    entry.statusLabel = new QLabel(tr("Unknown"), commandsPanel_);
    entry.statusLabel->setMinimumWidth(90);
    entry.statusLabel->setAlignment(Qt::AlignCenter);
    entry.statusLabel->setStyleSheet("color: #777;");

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setContentsMargins(0, 0, 0, 0);
    btnLayout->addWidget(entry.runButton);
    btnLayout->addWidget(entry.stopButton);
    auto *btnWidget = new QWidget(commandsPanel_);
    btnWidget->setLayout(btnLayout);

    const int row = nextCommandRow_++;
    commandsLayout_->addWidget(new QLabel(name, commandsPanel_), row, 0);
    commandsLayout_->addWidget(entry.commandEdit, row, 1);
    commandsLayout_->addWidget(btnWidget, row, 2);
    commandsLayout_->addWidget(entry.statusLabel, row, 3);

    commands_.push_back(entry);
    const int idx = commands_.size() - 1;
    connect(entry.runButton, &QPushButton::clicked, this, [this, idx]() {
        if (idx < commands_.size()) {
            startInTerminal(commands_[idx].commandEdit->text());
        }
    });
    connect(entry.stopButton, &QPushButton::clicked, this, [this, idx]() {
        if (idx < commands_.size()) {
            stopProcess(commands_[idx].processPattern);
        }
    });
}

void MainWindow::onAddCommand() {
    const QString name = newNameEdit_ ? newNameEdit_->text().trimmed() : QString();
    const QString cmd = newCmdEdit_ ? newCmdEdit_->text().trimmed() : QString();
    const QString pattern = newPatternEdit_ ? newPatternEdit_->text().trimmed() : QString();

    if (name.isEmpty() || cmd.isEmpty()) {
        statusBar()->showMessage(tr("Name and command are required."), 3000);
        return;
    }

    addCommandRow(name, cmd, pattern);
    updateStatuses();

    if (newNameEdit_) newNameEdit_->clear();
    if (newCmdEdit_) newCmdEdit_->clear();
    if (newPatternEdit_) newPatternEdit_->clear();
    statusBar()->showMessage(tr("Command added."), 2000);
}

void MainWindow::refreshRosTopics() {
    QProcess proc;
    // Use bash to source ROS 2 and query topics. Timeout keeps UI responsive.
    proc.start("bash", {"-lc", "source /opt/ros/jazzy/setup.bash >/dev/null 2>&1 && ros2 topic list"});
    if (!proc.waitForFinished(2000)) {
        proc.kill();
        rosTopics_->setPlainText(tr("(Timed out)"));
        return;
    }

    QString output = proc.readAllStandardOutput();
    QString error = proc.readAllStandardError();

    if (!error.trimmed().isEmpty()) {
        output.append("\n[stderr]\n" + error);
    }

    output = output.trimmed();
    if (output.isEmpty()) {
        output = tr("(No output)");
    }

    rosTopics_->setPlainText(output);
}

void MainWindow::runCommanderAction(const QString &command) {
    // If it's the interactive shell, open in terminal; otherwise run silently
    if (!command.contains("echo '")) {
        startInTerminal(command);
    } else {
        QProcess *proc = new QProcess(this);
        proc->setStandardOutputFile(QProcess::nullDevice());
        proc->setStandardErrorFile(QProcess::nullDevice());
        connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                proc, &QProcess::deleteLater);
        proc->start("bash", {"-lc", command});
        statusBar()->showMessage(tr("Command sent."), 2000);
    }
}

void MainWindow::updateStatuses() {
    for (auto &entry : commands_) {
        const bool running = isProcessRunning(entry.processPattern);
        setStatusLabel(entry.statusLabel, running);
    }
}

bool MainWindow::startInTerminal(const QString &command) {
    const QString terminal = pickTerminal();
    const QString shellCommand = command + " ; exec bash";
    const QString tabTitle = command.section(' ', 0, 0);

    QStringList args;
    if (terminal.contains("gnome-terminal")) {
        args << "--tab";
        if (!tabTitle.isEmpty()) {
            args << "-t" << tabTitle;
        }
        args << "--" << "bash" << "-lc" << shellCommand;
    } else if (terminal.contains("konsole")) {
        args << "--new-tab" << "--hold";
        if (!tabTitle.isEmpty()) {
            args << "-p" << QStringLiteral("tabtitle=%1").arg(tabTitle);
        }
        args << "-e" << "bash" << "-lc" << shellCommand;
    } else if (terminal.contains("xfce4-terminal")) {
        args << "--hold" << "-e" << "bash" << "-lc" << shellCommand;
    } else if (terminal.contains("x-terminal-emulator")) {
        args << "-e" << "bash" << "-lc" << shellCommand;
    } else if (terminal.contains("xterm")) {
        args << "-hold" << "-e" << "bash" << "-lc" << shellCommand;
    } else {
        // Fallback to a detached shell (no terminal window).
        return QProcess::startDetached("bash", {"-lc", command});
    }

    return QProcess::startDetached(terminal, args);
}

QString MainWindow::pickTerminal() const {
    const QStringList candidates = {
        QStringLiteral("gnome-terminal"),
        QStringLiteral("konsole"),
        QStringLiteral("xfce4-terminal"),
        QStringLiteral("x-terminal-emulator"),
        QStringLiteral("xterm")
    };

    for (const auto &term : candidates) {
        QProcess proc;
        proc.setStandardOutputFile(QProcess::nullDevice());
        proc.setStandardErrorFile(QProcess::nullDevice());
        proc.start("which", {term});
        if (proc.waitForFinished(500) && proc.exitCode() == 0) {
            return term;
        }
    }
    return {};
}

bool MainWindow::isProcessRunning(const QString &pattern) const {
    if (pattern.trimmed().isEmpty()) {
        return false;
    }
    QProcess proc;
    proc.setStandardOutputFile(QProcess::nullDevice());
    proc.setStandardErrorFile(QProcess::nullDevice());
    proc.start("bash", {"-lc", QStringLiteral("pgrep -f \"%1\"").arg(pattern)});
    if (!proc.waitForFinished(500)) {
        proc.kill();
        return false;
    }
    return proc.exitCode() == 0;
}

void MainWindow::setStatusLabel(QLabel *label, bool running) const {
    if (!label) {
        return;
    }
    if (running) {
        label->setText(tr("Running"));
        label->setStyleSheet("color: #14854f; font-weight: 600;");
    } else {
        label->setText(tr("Stopped"));
        label->setStyleSheet("color: #c0392b; font-weight: 600;");
    }
}

void MainWindow::stopProcess(const QString &pattern) {
    if (pattern.trimmed().isEmpty()) {
        statusBar()->showMessage(tr("No process pattern defined for this command."), 3000);
        return;
    }
    QProcess proc;
    proc.setStandardOutputFile(QProcess::nullDevice());
    proc.setStandardErrorFile(QProcess::nullDevice());
    proc.start("bash", {"-lc", QStringLiteral("pkill -f \"%1\"").arg(pattern)});
    proc.waitForFinished(2000);
    updateStatuses();
    statusBar()->showMessage(tr("Stop signal sent."), 2000);
}

void MainWindow::setupToolsMenu() {
    auto *toolsMenu = menuBar()->addMenu(tr("Tools"));
    
    // ROS2 utilities
    auto *ros2Echo = new QAction(tr("Echo Vehicle Status"), this);
    connect(ros2Echo, &QAction::triggered, this, [this]() {
        startInTerminal("source /opt/ros/jazzy/setup.bash && ros2 topic echo /fmu/out/vehicle_status");
    });
    toolsMenu->addAction(ros2Echo);
    
    auto *ros2Odom = new QAction(tr("Echo Odometry"), this);
    connect(ros2Odom, &QAction::triggered, this, [this]() {
        startInTerminal("source /opt/ros/jazzy/setup.bash && ros2 topic echo /fmu/out/vehicle_odometry");
    });
    toolsMenu->addAction(ros2Odom);
    
    auto *ros2Attitude = new QAction(tr("Echo Attitude"), this);
    connect(ros2Attitude, &QAction::triggered, this, [this]() {
        startInTerminal("source /opt/ros/jazzy/setup.bash && ros2 topic echo /fmu/out/vehicle_attitude");
    });
    toolsMenu->addAction(ros2Attitude);
    
    toolsMenu->addSeparator();
    
    auto *ros2Nodes = new QAction(tr("List ROS2 Nodes"), this);
    connect(ros2Nodes, &QAction::triggered, this, [this]() {
        startInTerminal("source /opt/ros/jazzy/setup.bash && ros2 node list && echo '--- Press Enter to close ---' && read");
    });
    toolsMenu->addAction(ros2Nodes);
    
    auto *ros2Services = new QAction(tr("List ROS2 Services"), this);
    connect(ros2Services, &QAction::triggered, this, [this]() {
        startInTerminal("source /opt/ros/jazzy/setup.bash && ros2 service list && echo '--- Press Enter to close ---' && read");
    });
    toolsMenu->addAction(ros2Services);
    
    toolsMenu->addSeparator();
    
    // System info
    auto *sysInfo = new QAction(tr("System Monitor (htop)"), this);
    connect(sysInfo, &QAction::triggered, this, [this]() {
        startInTerminal("htop");
    });
    toolsMenu->addAction(sysInfo);
}

void MainWindow::sendMavlinkCommand(const QString &command) {
    // Use pymavlink script for direct MAVLink communication
    QString scriptPath = QCoreApplication::applicationDirPath() + "/../scripts/mavlink_cmd.py";
    
    // Check if script exists, fallback to project directory
    if (!QFile::exists(scriptPath)) {
        scriptPath = "/home/fatih/Desktop/droneui/scripts/mavlink_cmd.py";
    }
    
    QProcess *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, command](int exitCode, QProcess::ExitStatus) {
        QString output = proc->readAllStandardOutput();
        QString error = proc->readAllStandardError();
        
        if (exitCode == 0 && (output.contains("success", Qt::CaseInsensitive) || 
                               output.contains("sent", Qt::CaseInsensitive) ||
                               output.contains("Result:", Qt::CaseInsensitive))) {
            statusBar()->showMessage(tr("Command '%1' sent successfully!").arg(command), 3000);
            if (telemetryLog_) {
                telemetryLog_->appendPlainText(QString("[MAVLink] %1: %2").arg(command, output.trimmed()));
            }
        } else {
            statusBar()->showMessage(tr("Command '%1' failed: %2").arg(command, error.isEmpty() ? output : error), 5000);
            if (telemetryLog_) {
                telemetryLog_->appendPlainText(QString("[MAVLink ERROR] %1: %2").arg(command, error.isEmpty() ? output : error));
            }
        }
        proc->deleteLater();
    });
    
    proc->start("python3", {scriptPath, command});
    statusBar()->showMessage(tr("Sending MAVLink command: %1...").arg(command), 2000);
}

void MainWindow::publishVehicleCommand(int command, float param1, float param2) {
    // Legacy function - redirect to MAVLink commands
    Q_UNUSED(param1);
    Q_UNUSED(param2);
    
    // Map command IDs to mavlink_cmd.py commands
    QString mavCmd;
    switch (command) {
        case 400:  // MAV_CMD_COMPONENT_ARM_DISARM
            mavCmd = (param1 > 0.5f) ? "arm" : "disarm";
            break;
        case 22:   // MAV_CMD_NAV_TAKEOFF
            mavCmd = "takeoff";
            break;
        case 21:   // MAV_CMD_NAV_LAND
            mavCmd = "land";
            break;
        case 20:   // MAV_CMD_NAV_RETURN_TO_LAUNCH (RTL)
            mavCmd = "rtl";
            break;
        default:
            statusBar()->showMessage(tr("Unknown command: %1").arg(command), 3000);
            return;
    }
    sendMavlinkCommand(mavCmd);
}

void MainWindow::runRos2Command(const QString &command) {
    QProcess *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            proc, &QProcess::deleteLater);
    proc->start("bash", {"-lc", "source /opt/ros/jazzy/setup.bash && " + command});
}

void MainWindow::quickArm() {
    sendMavlinkCommand("arm");
}

void MainWindow::quickDisarm() {
    sendMavlinkCommand("disarm");
}

void MainWindow::quickTakeoff() {
    sendMavlinkCommand("takeoff");
}

void MainWindow::quickLand() {
    sendMavlinkCommand("land");
}

void MainWindow::updateTelemetry() {
    // Fetch vehicle status
    QProcess *statusProc = new QProcess(this);
    connect(statusProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, statusProc](int exitCode, QProcess::ExitStatus) {
        if (exitCode == 0) {
            QString output = statusProc->readAllStandardOutput();
            
            // Parse arming state
            if (output.contains("arming_state: 2")) {
                armStatusLabel_->setText(tr("ARMED"));
                armStatusLabel_->setStyleSheet("font-weight: bold; color: #27ae60; font-size: 14px;");
            } else {
                armStatusLabel_->setText(tr("DISARMED"));
                armStatusLabel_->setStyleSheet("font-weight: bold; color: #c0392b; font-size: 14px;");
            }
            
            // Parse nav state (flight mode)
            if (output.contains("nav_state: 0")) flightModeLabel_->setText(tr("Manual"));
            else if (output.contains("nav_state: 1")) flightModeLabel_->setText(tr("Altitude"));
            else if (output.contains("nav_state: 2")) flightModeLabel_->setText(tr("Position"));
            else if (output.contains("nav_state: 3")) flightModeLabel_->setText(tr("Mission"));
            else if (output.contains("nav_state: 4")) flightModeLabel_->setText(tr("Loiter"));
            else if (output.contains("nav_state: 5")) flightModeLabel_->setText(tr("RTL"));
            else if (output.contains("nav_state: 6")) flightModeLabel_->setText(tr("Land"));
            else if (output.contains("nav_state: 14")) flightModeLabel_->setText(tr("Offboard"));
            else if (output.contains("nav_state: 17")) flightModeLabel_->setText(tr("Takeoff"));
        }
        statusProc->deleteLater();
    });
    statusProc->start("bash", {"-lc", "source /opt/ros/jazzy/setup.bash && timeout 0.3 ros2 topic echo --once /fmu/out/vehicle_status 2>/dev/null"});
    
    // Fetch odometry for position
    QProcess *odomProc = new QProcess(this);
    connect(odomProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, odomProc](int exitCode, QProcess::ExitStatus) {
        if (exitCode == 0) {
            QString output = odomProc->readAllStandardOutput();
            
            // Parse position (x, y, z) from the output
            QRegularExpression posRegex("position:\\s*-\\s*x:\\s*([\\d.-]+)\\s*-\\s*y:\\s*([\\d.-]+)\\s*-\\s*z:\\s*([\\d.-]+)", 
                                         QRegularExpression::MultilineOption);
            auto match = posRegex.match(output);
            if (match.hasMatch()) {
                posXLabel_->setText(QString("%1 m").arg(match.captured(1).toDouble(), 0, 'f', 2));
                posYLabel_->setText(QString("%1 m").arg(match.captured(2).toDouble(), 0, 'f', 2));
                posZLabel_->setText(QString("%1 m").arg(-match.captured(3).toDouble(), 0, 'f', 2));  // NED to altitude
            }
            
            // Parse velocity
            QRegularExpression velRegex("velocity:\\s*-\\s*x:\\s*([\\d.-]+)\\s*-\\s*y:\\s*([\\d.-]+)\\s*-\\s*z:\\s*([\\d.-]+)",
                                         QRegularExpression::MultilineOption);
            auto velMatch = velRegex.match(output);
            if (velMatch.hasMatch()) {
                double vx = velMatch.captured(1).toDouble();
                double vy = velMatch.captured(2).toDouble();
                double vz = velMatch.captured(3).toDouble();
                double speed = std::sqrt(vx*vx + vy*vy + vz*vz);
                velLabel_->setText(QString("%1 m/s").arg(speed, 0, 'f', 2));
            }
            
            // Log to telemetry tab
            if (telemetryLog_ && !output.isEmpty()) {
                telemetryLog_->appendPlainText("--- Odometry ---");
                telemetryLog_->appendPlainText(output.left(500));
            }
        }
        odomProc->deleteLater();
    });
    odomProc->start("bash", {"-lc", "source /opt/ros/jazzy/setup.bash && timeout 0.3 ros2 topic echo --once /fmu/out/vehicle_odometry 2>/dev/null"});
    
    // Fetch battery status
    QProcess *battProc = new QProcess(this);
    connect(battProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, battProc](int exitCode, QProcess::ExitStatus) {
        if (exitCode == 0) {
            QString output = battProc->readAllStandardOutput();
            
            QRegularExpression voltRegex("voltage_v:\\s*([\\d.]+)");
            QRegularExpression remainingRegex("remaining:\\s*([\\d.]+)");
            
            auto voltMatch = voltRegex.match(output);
            auto remMatch = remainingRegex.match(output);
            
            if (voltMatch.hasMatch()) {
                double voltage = voltMatch.captured(1).toDouble();
                batteryLabel_->setText(QString("%1 V").arg(voltage, 0, 'f', 1));
            }
            
            if (remMatch.hasMatch()) {
                int percent = static_cast<int>(remMatch.captured(1).toDouble() * 100);
                batteryBar_->setValue(percent);
                if (percent > 50) {
                    batteryBar_->setStyleSheet("QProgressBar::chunk { background-color: #27ae60; }");
                } else if (percent > 20) {
                    batteryBar_->setStyleSheet("QProgressBar::chunk { background-color: #f39c12; }");
                } else {
                    batteryBar_->setStyleSheet("QProgressBar::chunk { background-color: #c0392b; }");
                }
            }
        }
        battProc->deleteLater();
    });
    battProc->start("bash", {"-lc", "source /opt/ros/jazzy/setup.bash && timeout 0.3 ros2 topic echo --once /fmu/out/battery_status 2>/dev/null"});
    
    // GPS info
    QProcess *gpsProc = new QProcess(this);
    connect(gpsProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, gpsProc](int exitCode, QProcess::ExitStatus) {
        if (exitCode == 0) {
            QString output = gpsProc->readAllStandardOutput();
            
            QRegularExpression fixRegex("fix_type:\\s*(\\d+)");
            QRegularExpression satRegex("satellites_used:\\s*(\\d+)");
            
            auto fixMatch = fixRegex.match(output);
            auto satMatch = satRegex.match(output);
            
            if (fixMatch.hasMatch()) {
                int fixType = fixMatch.captured(1).toInt();
                QString fixStr;
                switch(fixType) {
                    case 0: fixStr = tr("No Fix"); break;
                    case 1: fixStr = tr("Dead Reckoning"); break;
                    case 2: fixStr = tr("2D Fix"); break;
                    case 3: fixStr = tr("3D Fix"); break;
                    case 4: fixStr = tr("GNSS+DR"); break;
                    case 5: fixStr = tr("RTK Float"); break;
                    case 6: fixStr = tr("RTK Fixed"); break;
                    default: fixStr = tr("Unknown"); break;
                }
                gpsLabel_->setText(fixStr);
                if (fixType >= 3) {
                    gpsLabel_->setStyleSheet("color: #27ae60;");
                } else {
                    gpsLabel_->setStyleSheet("color: #c0392b;");
                }
            }
            
            if (satMatch.hasMatch()) {
                satellitesLabel_->setText(satMatch.captured(1));
            }
        }
        gpsProc->deleteLater();
    });
    gpsProc->start("bash", {"-lc", "source /opt/ros/jazzy/setup.bash && timeout 0.3 ros2 topic echo --once /fmu/out/vehicle_gps_position 2>/dev/null"});
}
