#include "common.hpp"
#include "../Zaib/Module5/budget.hpp"
#include "../Zaib/Module4/refill.hpp"
#include "../Tayyab/Module6/ranges.hpp"
#include "../Tayyab/Module2/transfer.hpp"
#include "../Tayyab/Module5/state.hpp"
#include "../Tayyab/Module3/lifecycle.hpp"
#include "../Tayyab/Module1/launch.hpp"
#include "../Tayyab/Module4/pool.hpp"
#include "../Zara/Module6/cache.hpp"
#include "../Zara/Module5/guards.hpp"
#include "../Zara/Module2/retry.hpp"
#include "../Zara/Module3/merge.hpp"
#include "../Zara/Module4/check.hpp"
#include "../Zara/Module1/verifier.hpp"
#include "../Zaib/Module1/children.hpp"
#include "../Zaib/Module6/scheduler.hpp"
#include "../extra-feature/checkpoint.hpp"
#include "../Zaib/Module2/queue.hpp"
#include "../Zaib/Module3/service.hpp"
#include "window.hpp"
int main(int argc, char **argv) {
  umask(0077);
  handlers();
  curl_global_init(CURL_GLOBAL_DEFAULT);
  QString mode = argc > 1 ? argv[1] : "gui";
  if (argc == 5) {
    QString id = argv[2];
    int a = atoi(argv[3]), b = atoi(argv[4]);
    if (mode == "worker")
      return worker(id, a, b);
    if (mode == "engine")
      return engine(id, a, b);
    if (mode == "verify")
      return verifier(id, a, b);
    if (mode == "monitor")
      return watchQueue();
  }
  if (mode == "--cache") {
    for (int limit = 1; limit <= 6; limit++)
      for (bool lru : {false, true}) {
        Cache c;
        c.capacity = limit;
        c.lru = lru;
        for (int key :
             {1, 2, 3, 1, 4, 1, 2, 5, 2, 3, 1, 4, 5, 2, 3, 2, 1, 6, 2, 1})
          c.access(key);
        printf("%d,%s,%d\n", limit, lru ? "LRU" : "FIFO", c.misses);
      }
    return 0;
  }
  QApplication app(argc, argv);
  QCoreApplication::setApplicationName("relay-download-manager");
  QCoreApplication::setApplicationVersion("2.1.0");
  QGuiApplication::setApplicationDisplayName("Relay Download Manager");
  QGuiApplication::setDesktopFileName("relay-download-manager");
  const auto sourceRoot=QCoreApplication::applicationDirPath()+"/..";
  QIcon icon=QIcon::fromTheme("relay-download-manager");
  if(icon.isNull()) {
    auto file=sourceRoot+"/share/icons/hicolor/256x256/apps/relay-download-manager.png";
    if(!QFileInfo::exists(file))file=sourceRoot+"/packaging/relay-download-manager.png";
    icon=QIcon(file);
  }
  app.setWindowIcon(icon);
  auto dir = qEnvironmentVariable(
      "B5_HOME", QDir::homePath() + "/Downloads/Relay/.runtime-v2");
  if (!QDir().mkpath(dir) || !QDir::setCurrent(dir))
    return 2;
  if (!QDir().mkpath(outputDir()) || !QDir().mkpath(piecesDir()))
    return 2;
  int fd = open("lock", O_CREAT | O_RDWR | O_CLOEXEC, 0600);
  if (flock(fd, LOCK_EX | LOCK_NB)) {
    QMessageBox::information(nullptr,"Relay Download Manager","Relay is already open. Switch to the existing window, or close it before starting another session.");
    return 3;
  }
  QProcess demo;
  if(mode=="--demo"){
    QString fixture=sourceRoot+"/share/relay-download-manager/tests/server.py";
    if(!QFileInfo::exists(fixture))fixture=sourceRoot+"/tests/server.py";
    demo.start("/usr/bin/python3",QStringList{fixture});
    if(!demo.waitForStarted(3000)||demo.waitForFinished(700)){
      QMessageBox::warning(nullptr,"Relay demo","Could not start the local demo. Check that port 8765 is free.");
      return 4;
    }
    qputenv("B5_DEMO","1");
  }
  int bootstrap = fifo("commands");
  commandWriter = writer("commands");
  commands = open("commands", O_RDONLY | O_NONBLOCK | O_CLOEXEC);
  close(bootstrap);
  events = fifo("events");
  mapBudget(true);
  auto thread = startService();
  Window window;
  if (qEnvironmentVariableIsSet("B5_DEMO")) {
    window.url.setPlainText(
        "http://127.0.0.1:8765/Relay-Report.pdf\nhttp://127.0.0.1:8765/"
        "Experiment.csv\nhttp://127.0.0.1:8765/Performance.png");
    window.loaded = true;
    window.limit.setValue(48);
    window.count.setValue(4);
    window.interval.setValue(2);
  }
  window.show();
  if (mode == "--test" && qEnvironmentVariableIsSet("B5_CLICK")) {
    QTimer::singleShot(450, &window, [&] { window.submit(); });
  }
  if (mode == "--test") {
    auto timer = new QTimer(&app);
    QObject::connect(timer, &QTimer::timeout, &app, [&] {
      J x;
      {
        Lock l(queueMutex);
        x = snapshot;
      }
      save("view.json", x);
      if (QFile::exists("capture")) {
        window.resize(1120, 800);
        window.grab().save("window.png");
        QFile::remove("capture");
      }
    });
    timer->start(100);
  }
  int code = app.exec();
  quitting = 1;
  pthread_join(thread, nullptr);
  unlink("commands");
  unlink("events");
  for (auto j : jobs)
    unlink(path(str(j, "id") + "/ready"));
  if(demo.state()!=QProcess::NotRunning){
    demo.terminate();
    if(!demo.waitForFinished(2000)){demo.kill();demo.waitForFinished(2000);}
  }
  close(fd);
  return code;
}
