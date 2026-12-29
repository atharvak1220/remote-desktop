#include "viewer/vnc_worker.h"

#include <rfb/rfbclient.h>

#include <QByteArray>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QProcess>
#include <QTcpServer>
#include <QTcpSocket>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <utility>

namespace {

char kWorkerClientDataTag;
constexpr std::uint64_t kMaximumPixels = 16U * 1024U * 1024U;

VncWorker* WorkerFor(rfbClient* client) {
  return static_cast<VncWorker*>(
      rfbClientGetClientData(client, &kWorkerClientDataTag));
}

char* GetVncPassword(rfbClient* client) {
  VncWorker* worker = WorkerFor(client);
  return worker == nullptr ? nullptr : worker->PasswordCopyForVnc();
}

rfbBool AllocateFrameBuffer(rfbClient* client) {
  if (client == nullptr || client->width <= 0 || client->height <= 0 ||
      client->width > 8192 || client->height > 8192 ||
      static_cast<std::uint64_t>(client->width) *
              static_cast<std::uint64_t>(client->height) >
          kMaximumPixels ||
      client->format.bitsPerPixel != 32) {
    return FALSE;
  }
  const std::size_t size = static_cast<std::size_t>(client->width) *
                           static_cast<std::size_t>(client->height) * 4U;
  void* buffer = std::realloc(client->frameBuffer, size);
  if (buffer == nullptr) return FALSE;
  client->frameBuffer = static_cast<std::uint8_t*>(buffer);
  return TRUE;
}

void FramebufferUpdated(rfbClient* client, int, int, int, int) {
  VncWorker* worker = WorkerFor(client);
  if (worker == nullptr || client->frameBuffer == nullptr || client->width <= 0 ||
      client->height <= 0 || client->width > 8192 || client->height > 8192 ||
      static_cast<std::uint64_t>(client->width) *
              static_cast<std::uint64_t>(client->height) >
          kMaximumPixels ||
      !worker->TryQueueFrame()) {
    return;
  }

  QImage frame(client->width, client->height, QImage::Format_RGB32);
  if (frame.isNull()) {
    worker->AllowNextFrame();
    return;
  }

  const auto* source = reinterpret_cast<const uchar*>(client->frameBuffer);
  const auto row_bytes = static_cast<std::size_t>(client->width) * 4U;
  for (int y = 0; y < client->height; ++y) {
    std::memcpy(frame.scanLine(y), source + static_cast<std::size_t>(y) * row_bytes,
                row_bytes);
  }
  emit worker->frameReady(frame);
}

bool OpenSshTunnel(QProcess& ssh, const QString& user, const QString& host,
                   quint16 remote_port, quint16* local_port, QString* error) {
  QTcpServer reservation;
  if (!reservation.listen(QHostAddress::LocalHost, 0)) {
    *error = QStringLiteral("Could not reserve a local SSH tunnel port.");
    return false;
  }
  *local_port = reservation.serverPort();
  reservation.close();

  const QString destination = user + QLatin1Char('@') + host;
  const QString forward =
      QStringLiteral("127.0.0.1:%1:127.0.0.1:%2").arg(*local_port).arg(remote_port);
  ssh.setProcessChannelMode(QProcess::MergedChannels);
  ssh.start(QStringLiteral("ssh"),
            {QStringLiteral("-N"), QStringLiteral("-o"),
             QStringLiteral("BatchMode=yes"), QStringLiteral("-o"),
             QStringLiteral("StrictHostKeyChecking=yes"), QStringLiteral("-o"),
             QStringLiteral("ExitOnForwardFailure=yes"), QStringLiteral("-o"),
             QStringLiteral("ClearAllForwardings=yes"), QStringLiteral("-o"),
             QStringLiteral("ConnectTimeout=5"), QStringLiteral("-o"),
             QStringLiteral("ServerAliveInterval=10"), QStringLiteral("-o"),
             QStringLiteral("ServerAliveCountMax=2"), QStringLiteral("-L"),
             forward, destination});
  if (!ssh.waitForStarted(5000)) {
    *error = QStringLiteral("Could not start OpenSSH. Install openssh-client.");
    return false;
  }

  QElapsedTimer timer;
  timer.start();
  while (timer.elapsed() < 7000) {
    if (ssh.state() == QProcess::NotRunning) {
      *error = QStringLiteral(
                   "SSH tunnel failed. Check Remote Login, the SSH key, and known_hosts.") +
               QLatin1Char(' ') + QString::fromLocal8Bit(ssh.readAll()).trimmed();
      return false;
    }

    QTcpSocket probe;
    probe.connectToHost(QHostAddress::LocalHost, *local_port);
    if (probe.waitForConnected(150)) {
      probe.disconnectFromHost();
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  *error = QStringLiteral("Timed out waiting for the SSH tunnel.");
  return false;
}

void StopSsh(QProcess& ssh) {
  if (ssh.state() == QProcess::NotRunning) return;
  ssh.terminate();
  if (!ssh.waitForFinished(1500)) {
    ssh.kill();
    ssh.waitForFinished(1500);
  }
}

}  // namespace

VncWorker::VncWorker(QString host, quint16 port, QString ssh_user,
                     QString password, QObject* parent)
    : QThread(parent),
      host_(std::move(host)),
      port_(port),
      ssh_user_(std::move(ssh_user)),
      password_(std::move(password)) {}

VncWorker::~VncWorker() {
  Stop();
  wait();
  password_.detach();
  password_.fill(QChar());
}

void VncWorker::Stop() noexcept { stop_requested_.store(true); }

char* VncWorker::PasswordCopyForVnc() const {
  const QByteArray password = password_.toUtf8();
  const auto size = static_cast<std::size_t>(password.size());
  auto* copy = static_cast<char*>(std::malloc(size + 1U));
  if (copy == nullptr) return nullptr;
  std::memcpy(copy, password.constData(), size + 1U);
  return copy;
}

void VncWorker::run() {
  emit statusChanged(QStringLiteral("Starting encrypted SSH tunnel…"));
  QProcess ssh;
  quint16 local_port = 0;
  QString tunnel_error;
  if (!OpenSshTunnel(ssh, ssh_user_, host_, port_, &local_port, &tunnel_error)) {
    StopSsh(ssh);
    if (!stop_requested_.load()) emit connectionFailed(tunnel_error);
    return;
  }

  emit statusChanged(QStringLiteral("Connecting to the Mac over SSH…"));
  rfbClient* client = rfbGetClient(8, 3, 4);
  if (client == nullptr) {
    StopSsh(ssh);
    emit connectionFailed(QStringLiteral("Could not allocate a VNC client."));
    return;
  }

  rfbClientSetClientData(client, &kWorkerClientDataTag, this);
  client->connectTimeout = 5;
  client->readTimeout = 2;
  client->GetPassword = GetVncPassword;
  client->MallocFrameBuffer = AllocateFrameBuffer;
  client->canHandleNewFBSize = TRUE;
  client->GotFrameBufferUpdate = FramebufferUpdated;
  client->format.bitsPerPixel = 32;
  client->format.depth = 24;
  client->format.bigEndian = FALSE;
  client->format.trueColour = TRUE;
  client->format.redMax = 255;
  client->format.greenMax = 255;
  client->format.blueMax = 255;
  client->format.redShift = 16;
  client->format.greenShift = 8;
  client->format.blueShift = 0;

  const QByteArray local_address =
      QByteArray("127.0.0.1:") + QByteArray::number(local_port);
  char program[] = "remote-desktop-viewer";
  char* argv[] = {program, local_address.data(), nullptr};
  int argc = 2;

  if (!rfbInitClient(client, &argc, argv)) {
    // LibVNCClient frees the client on rfbInitClient failure.
    StopSsh(ssh);
    emit connectionFailed(QStringLiteral(
        "VNC connection failed. Check Screen Sharing and the dedicated VNC password."));
    return;
  }

  emit statusChanged(QStringLiteral("Connected to %1 (view only, SSH encrypted)").arg(host_));
  while (!stop_requested_.load()) {
    const int ready = WaitForMessage(client, 250000);
    if (ready < 0 || (ready > 0 && !HandleRFBServerMessage(client))) {
      if (!stop_requested_.load()) {
        emit connectionFailed(QStringLiteral("The Mac ended the screen-sharing connection."));
      }
      break;
    }
  }

  std::free(client->frameBuffer);
  rfbClientCleanup(client);
  StopSsh(ssh);
  emit statusChanged(QStringLiteral("Disconnected"));
}
