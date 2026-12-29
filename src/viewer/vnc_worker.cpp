#include "viewer/vnc_worker.h"

#include <rfb/rfbclient.h>

#include <QByteArray>

#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <utility>

namespace {

char kWorkerClientDataTag;

VncWorker* WorkerFor(rfbClient* client) {
  return static_cast<VncWorker*>(rfbClientGetClientData(client, &kWorkerClientDataTag));
}

char* GetVncPassword(rfbClient* client) {
  VncWorker* worker = WorkerFor(client);
  if (worker == nullptr) return nullptr;
  return worker->PasswordCopyForVnc();
}

void FramebufferUpdated(rfbClient* client, int, int, int, int) {
  VncWorker* worker = WorkerFor(client);
  if (worker == nullptr || client->frameBuffer == nullptr || client->width <= 0 ||
      client->height <= 0 || client->width > 8192 || client->height > 8192 ||
      static_cast<int64_t>(client->width) * client->height > 33554432 ||
      !worker->TryQueueFrame()) {
    return;
  }

  QImage frame(client->width, client->height, QImage::Format_RGB32);
  if (frame.isNull()) {
    worker->AllowNextFrame();
    return;
  }

  const auto* source = reinterpret_cast<const uchar*>(client->frameBuffer);
  const qsizetype row_bytes = static_cast<qsizetype>(client->width) * 4;
  for (int y = 0; y < client->height; ++y) {
    std::memcpy(frame.scanLine(y), source + static_cast<qsizetype>(y) * row_bytes,
                static_cast<size_t>(row_bytes));
  }
  emit worker->frameReady(frame);
}

}  // namespace

VncWorker::VncWorker(QString host, quint16 port, QString password, QObject* parent)
    : QThread(parent), host_(std::move(host)), port_(port), password_(std::move(password)) {
}

VncWorker::~VncWorker() {
  Stop();
  wait();
  password_.fill(QChar());
}

void VncWorker::Stop() noexcept { stop_requested_.store(true); }

char* VncWorker::PasswordCopyForVnc() const {
  const QByteArray password = password_.toUtf8();
  return ::strdup(password.constData());
}

void VncWorker::run() {
  emit statusChanged(QStringLiteral("Connecting to %1:%2…").arg(host_).arg(port_));
  rfbClient* client = rfbGetClient(8, 3, 4);
  if (client == nullptr) {
    emit connectionFailed(QStringLiteral("Could not allocate a VNC client."));
    return;
  }

  rfbClientSetClientData(client, &kWorkerClientDataTag, this);
  client->connectTimeout = 5;
  client->readTimeout = 5;
  client->GetPassword = GetVncPassword;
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

  const QByteArray host_bytes = host_.toUtf8();
  const QByteArray port_bytes = QByteArray::number(port_);
  char program[] = "remote-desktop-viewer";
  QByteArray address = host_bytes + ':' + port_bytes;
  char* argv[] = {program, address.data(), nullptr};
  int argc = 2;

  if (!rfbInitClient(client, &argc, argv)) {
    std::free(client->frameBuffer);
    rfbClientCleanup(client);
    emit connectionFailed(QStringLiteral("Could not connect or authenticate. Check the Mac address, Screen Sharing, and password."));
    return;
  }

  emit statusChanged(QStringLiteral("Connected to %1:%2 (view only)").arg(host_).arg(port_));
  while (!stop_requested_.load()) {
    const int ready = WaitForMessage(client, 500000);
    if (ready < 0 || (ready > 0 && !HandleRFBServerMessage(client))) {
      if (!stop_requested_.load()) {
        emit connectionFailed(QStringLiteral("The Mac ended the screen-sharing connection."));
      }
      break;
    }
  }

  std::free(client->frameBuffer);
  rfbClientCleanup(client);
  emit statusChanged(QStringLiteral("Disconnected"));
}
