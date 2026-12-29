#pragma once

#include <QImage>
#include <QThread>
#include <QString>

#include <atomic>

class VncWorker final : public QThread {
  Q_OBJECT

 public:
  VncWorker(QString host, quint16 port, QString ssh_user, QString password,
            QObject* parent = nullptr);
  ~VncWorker() override;

  void Stop() noexcept;
  [[nodiscard]] bool TryQueueFrame() noexcept {
    return !frame_queued_.exchange(true);
  }
  void AllowNextFrame() noexcept { frame_queued_.store(false); }
  [[nodiscard]] char* PasswordCopyForVnc() const;

 signals:
  void frameReady(const QImage& frame);
  void statusChanged(const QString& message);
  void connectionFailed(const QString& message);

 protected:
  void run() override;

 private:
  QString host_;
  quint16 port_;
  QString ssh_user_;
  QString password_;
  std::atomic_bool stop_requested_{false};
  std::atomic_bool frame_queued_{false};
};
