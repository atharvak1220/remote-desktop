#include "viewer/vnc_worker.h"

#include <QApplication>
#include <QComboBox>
#include <QColor>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPaintEvent>
#include <QPainter>
#include <QProcess>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>

class DisplayWidget final : public QWidget {
 public:
  explicit DisplayWidget(QWidget* parent = nullptr) : QWidget(parent) {
    setMinimumSize(640, 360);
    setStyleSheet(QStringLiteral("background: #15171a; color: #aab0b8;"));
  }

  void SetFrame(const QImage& frame) {
    frame_ = frame;
    update();
  }

  void ClearFrame() {
    frame_ = QImage();
    update();
  }

 protected:
  void paintEvent(QPaintEvent*) override {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(QStringLiteral("#15171a")));
    if (frame_.isNull()) {
      painter.setPen(QColor(QStringLiteral("#aab0b8")));
      painter.drawText(rect(), Qt::AlignCenter,
                       QStringLiteral("Discover or enter your Mac to view its display"));
      return;
    }
    const QSize scaled = frame_.size().scaled(size(), Qt::KeepAspectRatio);
    const QRect target(QPoint((width() - scaled.width()) / 2,
                              (height() - scaled.height()) / 2), scaled);
    painter.drawImage(target, frame_);
  }

 private:
  QImage frame_;
};

class ViewerWindow final : public QMainWindow {
 public:
  ViewerWindow() {
    setWindowTitle(QStringLiteral("Remote Desktop Viewer"));
    resize(1040, 720);
    setMinimumSize(760, 520);

    auto* root = new QWidget(this);
    auto* layout = new QVBoxLayout(root);
    auto* form = new QFormLayout();

    auto* discoveryRow = new QWidget(root);
    auto* discoveryLayout = new QHBoxLayout(discoveryRow);
    discoveryLayout->setContentsMargins(0, 0, 0, 0);
    discovered_ = new QComboBox(discoveryRow);
    discovered_->setMinimumContentsLength(22);
    discovered_->setPlaceholderText(QStringLiteral("Discovered Macs"));
    host_ = new QLineEdit(discoveryRow);
    host_->setPlaceholderText(QStringLiteral("Or enter macbook.local"));
    discover_ = new QPushButton(QStringLiteral("Find Macs"), discoveryRow);
    discoveryLayout->addWidget(discovered_);
    discoveryLayout->addWidget(host_, 1);
    discoveryLayout->addWidget(discover_);

    ssh_user_ = new QLineEdit(root);
    ssh_user_->setPlaceholderText(QStringLiteral("macOS account name"));
    port_ = new QSpinBox(root);
    port_->setRange(1, 65535);
    port_->setValue(5900);
    password_ = new QLineEdit(root);
    password_->setEchoMode(QLineEdit::Password);
    password_->setPlaceholderText(QStringLiteral("Dedicated VNC password"));
    form->addRow(QStringLiteral("Mac host"), discoveryRow);
    form->addRow(QStringLiteral("SSH account"), ssh_user_);
    form->addRow(QStringLiteral("Screen Sharing port"), port_);
    form->addRow(QStringLiteral("VNC password"), password_);
    layout->addLayout(form);

    auto* notice = new QLabel(
        QStringLiteral("Read-only. Screen traffic uses an SSH tunnel and your trusted SSH key. "
                       "The Mac host key must already be in known_hosts."),
        root);
    notice->setWordWrap(true);
    layout->addWidget(notice);

    auto* buttons = new QHBoxLayout();
    connect_ = new QPushButton(QStringLiteral("Connect (view only)"), root);
    disconnect_ = new QPushButton(QStringLiteral("Disconnect"), root);
    disconnect_->setEnabled(false);
    buttons->addWidget(connect_);
    buttons->addWidget(disconnect_);
    layout->addLayout(buttons);

    status_ = new QLabel(QStringLiteral("Not connected"), root);
    layout->addWidget(status_);
    display_ = new DisplayWidget(root);
    layout->addWidget(display_, 1);
    setCentralWidget(root);

    QObject::connect(discover_, &QPushButton::clicked, this,
                     [this] { DiscoverMacs(); });
    QObject::connect(discovered_, &QComboBox::currentIndexChanged, this,
                     [this](int index) { SelectDiscoveredMac(index); });
    QObject::connect(connect_, &QPushButton::clicked, this,
                     [this] { ConnectToMac(); });
    QObject::connect(disconnect_, &QPushButton::clicked, this,
                     [this] { StopWorker(); });
  }

  ~ViewerWindow() override { StopWorker(); }

 private:
  void DiscoverMacs() {
    if (discovery_ != nullptr) return;
    discovered_->clear();
    discovery_ = new QProcess(this);
    discover_->setEnabled(false);
    status_->setText(QStringLiteral("Looking for Mac Screen Sharing services…"));

    QObject::connect(discovery_, &QProcess::errorOccurred, this,
                     [this](QProcess::ProcessError error) {
                       if (error != QProcess::FailedToStart) return;
                       status_->setText(QStringLiteral(
                           "Install avahi-utils to discover Macs; you can enter an address manually."));
                       FinishDiscovery();
                     });
    QObject::connect(discovery_, &QProcess::finished, this,
                     [this](int exit_code, QProcess::ExitStatus) {
                       const QString output = QString::fromLocal8Bit(
                           discovery_->readAllStandardOutput());
                       const QString errors = QString::fromLocal8Bit(
                           discovery_->readAllStandardError());
                       int found = 0;
                       QSet<QString> seen;
                       for (const QString& line : output.split(QLatin1Char('\n'))) {
                         const QStringList fields = line.split(QLatin1Char(';'));
                         if (fields.size() < 9 || fields[0] != QStringLiteral("=")) continue;
                         bool port_ok = false;
                         const uint service_port = fields[8].toUInt(&port_ok);
                         if (!port_ok || service_port == 0 || service_port > 65535 ||
                             fields[6].isEmpty() || fields[7].isEmpty()) {
                           continue;
                         }
                         const QString service_key =
                             fields[6] + QLatin1Char(':') + QString::number(service_port);
                         if (seen.contains(service_key)) continue;
                         seen.insert(service_key);
                         const QString label = QStringLiteral("%1 (%2:%3)")
                                                   .arg(fields[3], fields[7])
                                                   .arg(service_port);
                         discovered_->addItem(label, fields[6]);
                         discovered_->setItemData(discovered_->count() - 1,
                                                  static_cast<int>(service_port),
                                                  Qt::UserRole + 1);
                         ++found;
                       }
                       if (found == 0) {
                         status_->setText(exit_code == 0
                             ? QStringLiteral("No Mac found. Check Wi-Fi and Screen Sharing, or enter its address.")
                             : QStringLiteral("Discovery failed: %1").arg(errors.trimmed()));
                       } else {
                         discovered_->setCurrentIndex(0);
                         SelectDiscoveredMac(0);
                         status_->setText(QStringLiteral("Found %1 Mac display(s). Choose one or connect.")
                                              .arg(found));
                       }
                       FinishDiscovery();
                     });
    discovery_->start(QStringLiteral("avahi-browse"),
                      {QStringLiteral("--parsable"), QStringLiteral("--resolve"),
                       QStringLiteral("--terminate"), QStringLiteral("_rfb._tcp")});
  }

  void SelectDiscoveredMac(int index) {
    if (index < 0) return;
    host_->setText(discovered_->itemData(index, Qt::UserRole).toString());
    const int discovered_port =
        discovered_->itemData(index, Qt::UserRole + 1).toInt();
    if (discovered_port > 0 && discovered_port <= 65535) {
      port_->setValue(discovered_port);
    }
  }

  void FinishDiscovery() {
    if (discovery_ == nullptr) return;
    discovery_->deleteLater();
    discovery_ = nullptr;
    discover_->setEnabled(true);
  }

  void ConnectToMac() {
    if (worker_ != nullptr) return;
    const QString host = host_->text().trimmed();
    const QString ssh_user = ssh_user_->text().trimmed();
    if (host.isEmpty() || ssh_user.isEmpty()) {
      QMessageBox::information(
          this, QStringLiteral("Connection details required"),
          QStringLiteral("Enter or discover the Mac address and enter your macOS SSH account name."));
      return;
    }
    const QString password = password_->text();
    if (password.isEmpty() || password.size() > 8 ||
        std::any_of(password.cbegin(), password.cend(),
                    [](QChar character) { return character.unicode() > 0x7f; })) {
      QMessageBox::information(
          this, QStringLiteral("VNC password required"),
          QStringLiteral("Enter the dedicated Mac VNC password (1–8 ASCII characters)."));
      return;
    }

    worker_ = new VncWorker(host, static_cast<quint16>(port_->value()),
                            ssh_user, password, this);
    password_->clear();
    display_->ClearFrame();
    connect_->setEnabled(false);
    disconnect_->setEnabled(true);
    QObject::connect(worker_, &VncWorker::frameReady, display_,
                     [this](const QImage& frame) {
                       display_->SetFrame(frame);
                       if (worker_ != nullptr) worker_->AllowNextFrame();
                     });
    QObject::connect(worker_, &VncWorker::statusChanged, status_, &QLabel::setText);
    QObject::connect(worker_, &VncWorker::connectionFailed, this,
                     [this](const QString& message) {
                       status_->setText(message);
                       QMessageBox::warning(this, QStringLiteral("Connection failed"), message);
                     });
    VncWorker* active_worker = worker_;
    QObject::connect(active_worker, &QThread::finished, this,
                     [this, active_worker] {
                       if (worker_ != active_worker) return;
                       connect_->setEnabled(true);
                       disconnect_->setEnabled(false);
                       active_worker->deleteLater();
                       worker_ = nullptr;
                     });
    worker_->start();
  }

  void StopWorker() {
    if (worker_ == nullptr) return;
    worker_->Stop();
    worker_->wait();
    delete worker_;
    worker_ = nullptr;
    connect_->setEnabled(true);
    disconnect_->setEnabled(false);
  }

  QComboBox* discovered_ = nullptr;
  QLineEdit* host_ = nullptr;
  QLineEdit* ssh_user_ = nullptr;
  QSpinBox* port_ = nullptr;
  QLineEdit* password_ = nullptr;
  QPushButton* discover_ = nullptr;
  QPushButton* connect_ = nullptr;
  QPushButton* disconnect_ = nullptr;
  QLabel* status_ = nullptr;
  DisplayWidget* display_ = nullptr;
  QProcess* discovery_ = nullptr;
  VncWorker* worker_ = nullptr;
};

int main(int argc, char* argv[]) {
  QApplication application(argc, argv);
  ViewerWindow window;
  window.show();
  return application.exec();
}
