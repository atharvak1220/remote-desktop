#include <QApplication>
#include <QFrame>
#include <QFont>
#include <QLabel>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);

  QMainWindow window;
  window.setWindowTitle(QStringLiteral("Remote Desktop Viewer"));
  window.resize(1100, 700);
  window.setMinimumSize(720, 480);

  auto* page = new QWidget(&window);
  auto* layout = new QVBoxLayout(page);
  layout->setContentsMargins(24, 20, 24, 18);
  layout->setSpacing(14);

  auto* title = new QLabel(QStringLiteral("Remote Desktop"), page);
  QFont titleFont = title->font();
  titleFont.setPointSize(titleFont.pointSize() + 5);
  titleFont.setWeight(QFont::DemiBold);
  title->setFont(titleFont);

  auto* status = new QLabel(QStringLiteral("Not connected"), page);
  status->setAccessibleName(QStringLiteral("Session status: not connected"));

  auto* display = new QFrame(page);
  display->setFrameShape(QFrame::StyledPanel);
  display->setMinimumSize(480, 320);
  auto* displayLayout = new QVBoxLayout(display);
  auto* placeholder = new QLabel(
      QStringLiteral("Remote display will appear here"), display);
  placeholder->setAlignment(Qt::AlignCenter);
  displayLayout->addWidget(placeholder);

  auto* note = new QLabel(
      QStringLiteral("Viewer shell only — capture and network transport are not implemented."),
      page);
  note->setWordWrap(true);

  layout->addWidget(title);
  layout->addWidget(status);
  layout->addWidget(display, 1);
  layout->addWidget(note);
  window.setCentralWidget(page);
  window.show();

  return app.exec();
}
