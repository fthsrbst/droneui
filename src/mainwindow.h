#pragma once

#include <QMainWindow>
#include <QVector>

class QLabel;
class QLineEdit;
class QPushButton;
class QPlainTextEdit;
class QTimer;
class QGridLayout;
class QWidget;
class QTabWidget;
class QProgressBar;

struct CommandRow {
    QString name;
    QString defaultCommand;
    QString processPattern;
    QLineEdit *commandEdit{nullptr};
    QLabel *statusLabel{nullptr};
    QPushButton *runButton{nullptr};
    QPushButton *stopButton{nullptr};
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void refreshRosTopics();
    void updateStatuses();
    void onAddCommand();
    void runCommanderAction(const QString &command);
    void updateTelemetry();
    void quickArm();
    void quickDisarm();
    void quickTakeoff();
    void quickLand();

private:
    void setupUi();
    void setupMenus();
    void addDefaultCommands();
    void addCommandRow(const QString &name, const QString &command, const QString &pattern);
    bool startInTerminal(const QString &command);
    QString pickTerminal() const;
    bool isProcessRunning(const QString &pattern) const;
    void setStatusLabel(QLabel *label, bool running) const;
    void setupCommanderMenu();
    void stopProcess(const QString &pattern);
    void setupToolsMenu();
    void runRos2Command(const QString &command);
    void publishVehicleCommand(int command, float param1 = 0, float param2 = 0);
    void sendMavlinkCommand(const QString &command);
    QWidget* createServicesTab();
    QWidget* createTelemetryTab();
    QWidget* createRosTab();
    QWidget* createQuickActionsPanel();

    QVector<CommandRow> commands_;
    QWidget *commandsPanel_{nullptr};
    QGridLayout *commandsLayout_{nullptr};
    int nextCommandRow_{0};
    QLineEdit *newNameEdit_{nullptr};
    QLineEdit *newCmdEdit_{nullptr};
    QLineEdit *newPatternEdit_{nullptr};
    QTimer *statusTimer_{nullptr};
    QTimer *rosTimer_{nullptr};
    QTimer *telemetryTimer_{nullptr};
    QPlainTextEdit *rosTopics_{nullptr};
    QTabWidget *tabWidget_{nullptr};
    
    // Telemetry labels
    QLabel *armStatusLabel_{nullptr};
    QLabel *flightModeLabel_{nullptr};
    QLabel *posXLabel_{nullptr};
    QLabel *posYLabel_{nullptr};
    QLabel *posZLabel_{nullptr};
    QLabel *velLabel_{nullptr};
    QLabel *headingLabel_{nullptr};
    QLabel *batteryLabel_{nullptr};
    QProgressBar *batteryBar_{nullptr};
    QLabel *gpsLabel_{nullptr};
    QLabel *satellitesLabel_{nullptr};
    QPlainTextEdit *telemetryLog_{nullptr};
    
    // Quick action buttons
    QPushButton *armBtn_{nullptr};
    QPushButton *disarmBtn_{nullptr};
    QPushButton *takeoffBtn_{nullptr};
    QPushButton *landBtn_{nullptr};
    QPushButton *rtlBtn_{nullptr};
};
