#include <QAbstractItemView>
#include <QApplication>
#include <QByteArray>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QList>
#include <QMainWindow>
#include <QMap>
#include <QMessageBox>
#include <QModelIndex>
#include <QObject>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QPlainTextEdit>
#include <QPointF>
#include <QProcess>
#include <QPushButton>
#include <QRect>
#include <QRectF>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QSpinBox>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QToolTip>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <vector>
#include <stdexcept>
#include <atomic>
#include <future>
#include <map>
#include <chrono>
#include <curl/curl.h>
#include <deque>
#include <fcntl.h>
#include <mutex>
#include <poll.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
using J = QJsonObject;
using A = QJsonArray;
using Lock = std::lock_guard<std::mutex>;
using namespace std::chrono;
long long now() {
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
      .count();
}
QByteArray pack(J j) {
  return QJsonDocument(j).toJson(QJsonDocument::Compact) + '\n';
}
J unpack(QByteArray b) { return QJsonDocument::fromJson(b).object(); }
QString str(J j, QString k) { return j[k].toString(); }
qint64 num(J j, QString k) { return qint64(j[k].toDouble()); }
QByteArray path(QString s) { return QFile::encodeName(s); }
J readj(QString f) {
  QFile q(f);
  return q.open(QFile::ReadOnly) ? unpack(q.readAll()) : J{};
}
bool save(QString name, J j) {
  QSaveFile f(name);
  auto b = pack(j);
  return f.open(QFile::WriteOnly) && f.write(b) == b.size() && f.flush() &&
         fsync(f.handle()) == 0 && f.commit();
}
volatile sig_atomic_t quitting = 0, togglePause = 0, childEvent = 0;
void handler(int s) {
  if (s == SIGUSR1)
    togglePause = 1;
  else if (s == SIGCHLD)
    childEvent = 1;
  else
    quitting = 1;
}
void handlers() {
  signal(SIGPIPE, SIG_IGN);
  for (int s : {SIGINT, SIGTERM, SIGUSR1, SIGCHLD})
    signal(s, handler);
}
int fifo(QString name) {
  auto p = path(name);
  unlink(p);
  if (mkfifo(p, 0600))
    throw std::runtime_error("FIFO creation failed");
  return open(p, O_RDWR | O_NONBLOCK | O_CLOEXEC);
}
int writer(QString name) {
  return open(path(name), O_WRONLY | O_NONBLOCK | O_CLOEXEC);
}
bool sendj(int fd, J j) {
  auto b = pack(j);
  if (b.size() > 4096)
    return false;
  for (int i = 0; i < 100 && !quitting; i++) {
    if (write(fd, b, b.size()) == b.size())
      return true;
    if (errno != EAGAIN && errno != EINTR)
      break;
    usleep(5000);
  }
  return false;
}
struct Reader {
  QByteArray buf;
  QList<J> get(int fd) {
    char b[8192];
    int n;
    QList<J> a;
    while ((n = read(fd, b, sizeof b)) > 0)
      buf.append(b, n);
    while ((n = buf.indexOf('\n')) >= 0) {
      a << unpack(buf.left(n));
      buf.remove(0, n + 1);
    }
    return a;
  }
};
struct Channel {
  int r = -1, w = -1;
  Channel() {
    int p[2];
    if (pipe2(p, O_NONBLOCK | O_CLOEXEC))
      throw std::runtime_error("pipe");
    r = p[0];
    w = p[1];
  }
  void shut() {
    close(r);
    close(w);
    r = w = -1;
  }
};
pid_t spawn(QByteArray role, QByteArray id, int a = -1, int b = -1) {
  auto x = QByteArray::number(a), y = QByteArray::number(b);
  pid_t parent = getpid();
  const char *args[] = {"download-manager", role.constData(), id.constData(),
                        x.constData(),      y.constData(),    nullptr};
  pid_t pid = fork();
  if (!pid) {
    prctl(PR_SET_PDEATHSIG, SIGKILL);
    if (getppid() != parent)
      _exit(125);
    if (a >= 0)
      fcntl(a, F_SETFD, 0);
    if (b >= 0)
      fcntl(b, F_SETFD, 0);
    execv("/proc/self/exe", const_cast<char **>(args));
    _exit(127);
  }
  return pid;
}
QString digest(QString file) {
  QFile f(file);
  QCryptographicHash h(QCryptographicHash::Sha256);
  if (!f.open(QFile::ReadOnly) || !h.addData(&f))
    return {};
  return h.result().toHex();
}
// Reserve a readable name per job. Never let URL paths escape the download
// directory.
QString cleanName(QString n) {
  n = n.normalized(QString::NormalizationForm_C).trimmed();
  n.replace(
      QRegularExpression(
          R"([/\\:*?"<>|\x00-\x1f\x7f\x{202a}-\x{202e}\x{2066}-\x{2069}])"),
      "_");
  while (n.startsWith('.'))
    n.remove(0, 1);
  if (n.trimmed().isEmpty())
    n = "download";
  if (n.toUtf8().size() > 185) {
    QString ext = QFileInfo(n).suffix().left(16);
    n = n.left(40) + (ext.isEmpty() ? QString() : "." + ext);
  }
  return n;
}
QString outputDir() {
  return QDir::cleanPath(QDir::currentPath() + "/../Files");
}
QString piecesDir() {
  return QDir::cleanPath(QDir::currentPath() + "/../Segments");
}
QString partFolder(QString id) {
  return piecesDir() + "/" + cleanName(str(readj(id + "/job"), "name"));
}
QString part(QString id, int i) {
  return partFolder(id) + "/part-" + QString::number(i);
}
QString finalFile(J j) { return outputDir() + "/" + cleanName(str(j, "name")); }
QString exeDir() { return QDir::currentPath(); }
