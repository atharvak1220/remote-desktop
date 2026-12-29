#include "viewer/vnc_worker.h"

#include <QApplication>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QColor>
#include <QPaintEvent>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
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
                       QStringLiteral("Connect to your Mac to view its display"));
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
    resize(1000, 700);

    auto* root = new QWidget(this);
    auto* layout = new QVBoxLayout(root);
    auto* form = new QFormLayout();
    host_ = new QLineEdit(root);
    host_->setPlaceholderText(QStringLiteral("Mac IP address, e.g. 192.168.1.20"));
    port_ = new QSpinBox(root);
    port_->setRange(1, 65535);
    port_->setValue(5900);
    password_ = new QLineEdit(root);
    password_->setEchoMode(QLineEdit::Password);
    password_->setPlaceholderText(QStringLiteral("VNC password"));
    form->addRow(QStringLiteral("Mac address"), host_);
    form->addRow(QStringLiteral("Port"), port_);
    form->addRow(QStringLiteral("Password"), password_);
    layout->addLayout(form);
    auto* notice = new QLabel(
        QStringLiteral("Read-only viewer. Uses the Mac’s VNC compatibility password."), root);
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

    QObject::connect(connect_, &QPushButton::clicked, this, [this] { ConnectToMac(); });
    QObject::connect(disconnect_, &QPushButton::clicked, this, [this] { StopWorker(); });
  }

  ~ViewerWindow() override { StopWorker(); }

 private:
  void ConnectToMac() {
    if (worker_ != nullptr) return;
    const QString host = host_->text().trimmed();
    if (host.isEmpty()) {
      QMessageBox::information(this, QStringLiteral("Mac address required"),
                               QStringLiteral("Enter the Mac’s local Wi-Fi IP address."));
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

    worker_ = new VncWorker(host, static_cast<quint16>(port_->value()), password, this);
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
    QObject::connect(worker_, &QThread::finished, this, [this] {
      connect_->setEnabled(true);
      disconnect_->setEnabled(false);
      worker_->deleteLater();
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

  QLineEdit* host_ = nullptr;
  QSpinBox* port_ = nullptr;
  QLineEdit* password_ = nullptr;
  QPushButton* connect_ = nullptr;
  QPushButton* disconnect_ = nullptr;
  QLabel* status_ = nullptr;
  DisplayWidget* display_ = nullptr;
  VncWorker* worker_ = nullptr;
};

int main(int argc, char* argv[]) {
  QApplication application(argc, argv);
  ViewerWindow window;
  window.show();
  return application.exec();
}
