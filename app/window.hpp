#include <cmath>
class Banner : public QWidget {
public:
  Banner() { setFixedHeight(104); }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient bg(0, 0, width(), 0);
    bg.setColorAt(0, QColor("#0c100f"));
    bg.setColorAt(.57, QColor("#112319"));
    bg.setColorAt(.83, QColor("#344c1c"));
    bg.setColorAt(1, QColor("#111a10"));
    p.fillRect(rect(), bg);
    for (int x = width() / 3; x < width(); x += 5)
      for (int y = 1; y < height(); y += 5) {
        double k = double(x - width() / 3) / (width() * 2 / 3);
        double a =
            std::sin(x * .015 + y * .039) + std::cos(y * .084 - x * .009);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(191, 246, 75, int((80 + 35 * a) * k)));
        p.drawEllipse(QPointF(x, y), 1., 1.);
      }
    p.save();
    p.translate(width() - 161, 51);
    for (int i = 0; i < 28; i++) {
      p.rotate(180. / 28);
      p.setPen(QPen(QColor(209, 255, 76, 130), .85));
      p.setBrush(Qt::NoBrush);
      p.drawEllipse(QRectF(-82, -29, 164, 58));
    }
    p.restore();
    p.setPen(QPen(QColor("#d2f865"), 3));
    p.drawLine(width() - 161, 38, width() - 161, 60);
    p.drawLine(width() - 169, 52, width() - 161, 60);
    p.drawLine(width() - 153, 52, width() - 161, 60);
    p.drawLine(width() - 172, 66, width() - 150, 66);
    p.setPen(QColor("#cefa55"));
    p.setFont(QFont("DejaVu Sans Mono", 9, QFont::Bold));
    p.drawText(26, 31, "R E L A Y     /     D O W N L O A D S");
    p.setPen(QColor("#f0f5ed"));
    p.setFont(QFont("DejaVu Sans", 21, QFont::DemiBold));
    p.drawText(24, 75, "Transfer center");
  }
};
class Cell : public QStyledItemDelegate {
public:
  using QStyledItemDelegate::QStyledItemDelegate;
  void paint(QPainter *p, const QStyleOptionViewItem &o,
             const QModelIndex &i) const override {
    if (i.column() != 2 && i.column() != 3) {
      QStyledItemDelegate::paint(p, o, i);
      return;
    }
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    auto r = o.rect;
    auto t = i.data().toString();
    if (o.state & QStyle::State_Selected)
      p->fillRect(r, QColor("#223423"));
    if (i.column() == 2) {
      QColor c = t == "Complete"    ? QColor("#71e4c2")
                 : t == "Running"   ? QColor("#cefc64")
                 : t == "Verifying" ? QColor("#a8caff")
                 : t.contains("fail", Qt::CaseInsensitive) ||
                         t.contains("error", Qt::CaseInsensitive) ||
                         t.contains("mismatch")
                     ? QColor("#ff9993")
                     : QColor("#bcc6bf");
      auto b = QRect(
          r.x() + 6, r.center().y() - 12,
          qMin(r.width() - 9, o.fontMetrics.horizontalAdvance(t) + 20), 25);
      p->setPen(Qt::NoPen);
      p->setBrush(QColor(c.red(), c.green(), c.blue(), 23));
      p->drawRoundedRect(b, 6, 6);
      p->setPen(c);
      p->drawText(b, Qt::AlignCenter,
                  o.fontMetrics.elidedText(t, Qt::ElideRight, b.width() - 6));
    } else {
      auto b =
          QRect(r.x() + 7, r.center().y() - 2, qMax(12, r.width() - 65), 5);
      p->setPen(Qt::NoPen);
      p->setBrush(QColor("#374038"));
      p->drawRoundedRect(b, 2, 2);
      b.setWidth(b.width() * t.chopped(1).toInt() / 100);
      p->setBrush(QColor("#cbf55a"));
      p->drawRoundedRect(b, 2, 2);
      p->setPen(QColor("#e6eddf"));
      p->drawText(r.adjusted(0, 0, -8, 0), Qt::AlignRight | Qt::AlignVCenter,
                  t);
    }
    p->restore();
  }
};
QString number(qint64 n) { return QString::number(n); }
void row(QTableWidget *t, int r, QStringList labels) {
  int c = 0;
  for (auto x : labels) {
    if (!t->item(r, c))
      t->setItem(r, c, new QTableWidgetItem);
    auto w = t->item(r, c++);
    w->setText(x);
    w->setToolTip(x);
  }
}
#include "../Tayyab/Module7/panel.hpp"
#include "../Zaib/Module7/panel.hpp"
#include "../Zara/Module7/panel.hpp"
class Selector : public QComboBox {
  void paintEvent(QPaintEvent *e) override {
    QComboBox::paintEvent(e);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#c7ee73"), 1.7));
    int x = width() - 15, y = height() / 2;
    p.drawLine(x - 4, y - 2, x, y + 2);
    p.drawLine(x, y + 2, x + 4, y - 2);
  }
};
class Stepper : public QSpinBox {
  void paintEvent(QPaintEvent *e) override {
    QSpinBox::paintEvent(e);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#c7ee73"), 1.55));
    int x = width() - 11;
    for (int d : {-1, 1}) {
      int y = height() / 2 + 7 * d;
      p.drawLine(x - 3, y - d, x, y + 2 * d);
      p.drawLine(x, y + 2 * d, x + 3, y - d);
    }
  }
};
struct Window : public QMainWindow {
  QDialog preferences{this};
  QPlainTextEdit url;
  QLineEdit sha;
  Stepper count, limit, interval, capacity;
  Selector policy, cachePolicy;
  QCheckBox automatic{"Save checkpoints"};
  QLabel message, details, summary, stamp, stats;
  QTabWidget tabs;
  QTableWidget queue, segments, integrity;
  QPushButton recover{"Recover session"}, dismiss{"Start fresh"},
      pauseButton{"Pause"}, cancel{"Cancel"}, folder{"Files folder"},
      parts{"Segments folder"}, openFile{"Open file"}, add{"↓   Download"},
      settingsBtn{"Settings"}, clearBtn{"Clear finished"};
  bool loaded = false;
  QString selected;
  J current;
  void sendCommand(J c) {
    if (!sendj(commandWriter, c))
      QMessageBox::warning(this, "Relay", "Queue busy. Please retry.");
  }
  void configure() {
    sendCommand({{"action", "settings"},
                 {"policy", policy.currentText()},
                 {"limit", limit.value()},
                 {"auto", automatic.isChecked()},
                 {"interval", interval.value()}});
  }
  QStringList links() {
    return url.toPlainText().split(QRegularExpression("\\s+"),
#if QT_VERSION >= QT_VERSION_CHECK(5,15,0)
                                   Qt::SkipEmptyParts);
#else
                                   QString::SkipEmptyParts);
#endif
  }
  void submit() {
    auto list = links();
    if (list.empty())
      return;
    if (list.size() + queue.rowCount() > 32) {
      QMessageBox::information(
          this, "Queue limit",
          "Up to 32 rows per session. Clear finished rows first.");
      return;
    }
    QString expected = sha.text().trimmed().toLower();
    if (!expected.isEmpty() &&
        (list.size() != 1 ||
         !QRegularExpression("^[a-f0-9]{64}$").match(expected).hasMatch())) {
      QMessageBox::warning(this, "SHA-256",
                           "Use one 64-character SHA-256 for one link, or "
                           "clear the digest in Settings.");
      return;
    }
    for (auto s : list)
      if (s.toUtf8().size() > 1800 ||
          !QRegularExpression("^https?://",
                              QRegularExpression::CaseInsensitiveOption)
               .match(s)
               .hasMatch()) {
        QMessageBox::warning(
            this, "Check links",
            "Use HTTP or HTTPS links up to 1,800 bytes each.\n" + s.left(120));
        return;
      }
    configure();
    for (auto s : list)
      sendCommand({{"action", "add"},
                   {"url", s},
                   {"expected", expected},
                   {"count", count.value()},
                   {"cache", cachePolicy.currentText()},
                   {"capacity", capacity.value()}});
    url.clear();
    sha.clear();
    tabs.setCurrentIndex(0);
  }
  void table(QTableWidget &t, QString title, QStringList fields) {
    t.setColumnCount(fields.size());
    t.setHorizontalHeaderLabels(fields);
    t.verticalHeader()->hide();
    t.setSelectionBehavior(QAbstractItemView::SelectRows);
    t.setSelectionMode(QAbstractItemView::SingleSelection);
    t.setEditTriggers(QAbstractItemView::NoEditTriggers);
    t.horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t.horizontalHeader()->setMinimumSectionSize(65);
    t.setMinimumHeight(151);
    t.verticalHeader()->setDefaultSectionSize(43);
    t.setShowGrid(false);
    t.setAlternatingRowColors(true);
    t.horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    tabs.addTab(&t, title);
  }
  void reveal(QString f) {
    if (!QFileInfo::exists(f) ||
        !QDesktopServices::openUrl(QUrl::fromLocalFile(f)))
      QMessageBox::information(
          this, "Relay",
          "Could not open this path. Check the file or desktop application.\n" +
              f);
  }
  Window() {
    setWindowTitle("Relay   /   Download Manager");
    resize(1100, 790);
    setStyleSheet(R"(
 QWidget{font:13px 'DejaVu Sans';color:#edf2eb;background:#0c100f;}
 QScrollArea,QTabWidget::pane{border:none}
 QDialog{background:#0c100f}
 QLabel#eyebrow{font:bold 12px 'DejaVu Sans Mono';color:#c8f65b;}
 QLabel#muted{color:#acb8b2;font:12px 'DejaVu Sans'}
 QLabel#summary{font:bold 14px 'DejaVu Sans';}
 QPushButton,QComboBox,QSpinBox,QLineEdit,QPlainTextEdit{background:#181f1c;border:1px solid #354139;border-radius:7px;padding:8px 11px;selection-background-color:#506a31;selection-color:white}
 QPlainTextEdit{font:13px 'DejaVu Sans Mono';padding:8px;background:#101713;}
 QComboBox{padding-right:26px;}QComboBox::drop-down{border:0;width:25px;}
 QComboBox QAbstractItemView{background:#1a251f;selection-background-color:#374e2b;color:#edf4ed;padding:6px}
 QSpinBox{padding-right:22px}
 QSpinBox::up-button,QSpinBox::down-button{width:20px;background:transparent;border:0}
 QSpinBox::up-arrow,QSpinBox::down-arrow,QComboBox::down-arrow{image:none}
 QPushButton:hover,QComboBox:hover,QSpinBox:hover,QPlainTextEdit:focus,QLineEdit:focus{border-color:#b6da61;background:#202b21}
 QPushButton:pressed{background:#42552e}
 QPushButton:disabled{color:#748278;background:#141916;border-color:#242d27}
 QPushButton#primary{background:#ccf85a;color:#162008;border:0;font:bold 13px 'DejaVu Sans';padding:10px 18px}
 QPushButton#primary:hover{background:#dfff89}
 QPushButton#primary:disabled{background:#38432a;color:#b0bf9a}
 QPushButton#cancel:enabled{color:#ffb8a7}
 QTabBar::tab{padding:12px 16px;color:#a9b8ad;background:#0c100f;border-bottom:2px solid #28312b}
 QTabBar::tab:selected{color:#d1fa6c;border-bottom:2px solid #cafa52}
 QTabBar::tab:hover{background:#1a241b}
 QTableWidget{border:1px solid #27332c;border-radius:6px;background:#111713;alternate-background-color:#141c17;selection-background-color:#223423;selection-color:#edf7ea;outline:0}
 QTableWidget::item{padding:5px;}
 QHeaderView::section{background:#1b251f;color:#abc0b2;padding:9px 8px;font:11px 'DejaVu Sans Mono';border:0;}
 QToolTip{background:#25342b;color:white;border:1px solid #41573d;}
 QScrollBar:vertical{width:11px;background:#121914}
 QScrollBar::handle:vertical{background:#465748;min-height:23px;border-radius:5px}
 QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0}
 )");
    auto scroll = new QScrollArea;
    setCentralWidget(scroll);
    scroll->setWidgetResizable(true);
    auto root = new QWidget;
    scroll->setWidget(root);
    auto outer = new QVBoxLayout(root);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    outer->addWidget(new Banner);
    auto layout = new QVBoxLayout;
    outer->addLayout(layout, 1);
    layout->setContentsMargins(24, 14, 24, 18);
    layout->setSpacing(10);
    auto line = [&]() {
      auto h = new QHBoxLayout;
      h->setSpacing(9);
      layout->addLayout(h);
      return h;
    };
    auto label = [](QString t, QString type = "muted") {
      auto l = new QLabel(t);
      l->setObjectName(type);
      return l;
    };
    for (auto l : {&message, &details, &stamp, &stats, &summary}) {
      l->setTextFormat(Qt::PlainText);
      l->setObjectName("muted");
    }
    summary.setObjectName("summary");
    stats.setObjectName("eyebrow");
    auto h = line();
    h->addWidget(label("01   /   NEW DOWNLOADS", "eyebrow"));
    h->addStretch();
    h->addWidget(&stamp);
    url.setPlaceholderText("Paste one direct file link per line…");
    url.setFixedHeight(84);
    url.setTabChangesFocus(true);
    layout->addWidget(&url);
    count.setRange(1, 8);
    count.setValue(4);
    count.setSuffix(" parts");
    policy.addItems({"Parallel", "FCFS", "Round Robin"});
    policy.setToolTip(
        "Parallel runs up to three files. Round Robin switches every second.");
    limit.setRange(0, 100000);
    limit.setSuffix(" KiB/s");
    limit.setSpecialValueText("Unlimited");
    add.setObjectName("primary");
    add.setMinimumWidth(165);
    cancel.setObjectName("cancel");
    h = line();
    h->addWidget(label("Mode"));
    h->addWidget(&policy);
    h->addWidget(&count);
    h->addWidget(label("Speed"));
    h->addWidget(&limit);
    h->addWidget(&settingsBtn);
    h->addStretch();
    h->addWidget(&add);
    cachePolicy.addItems({"FIFO", "LRU"});
    capacity.setRange(1, 64);
    capacity.setValue(3);
    capacity.setSuffix(" pages");
    automatic.setChecked(true);
    interval.setRange(1, 120);
    interval.setValue(5);
    interval.setSuffix(" seconds");
    sha.setPlaceholderText("Optional SHA-256 for one link");
    preferences.setWindowTitle("Relay  /  Settings");
    preferences.resize(520, 300);
    auto form = new QFormLayout(&preferences);
    form->setSpacing(13);
    form->setContentsMargins(22, 22, 22, 22);
    form->addRow(&automatic);
    form->addRow("Checkpoint interval", &interval);
    form->addRow("Metadata cache", &cachePolicy);
    form->addRow("Cache size", &capacity);
    form->addRow("Expected digest", &sha);
    auto done = new QPushButton("Apply settings");
    done->setObjectName("primary");
    form->addRow(done);
    connect(done, &QPushButton::clicked, this, [this] {
      configure();
      preferences.accept();
    });
    connect(&settingsBtn, &QPushButton::clicked, this,
            [this] { preferences.exec(); });
    h = line();
    h->addWidget(&message, 1);
    h->addWidget(&recover);
    h->addWidget(&dismiss);
    message.setWordWrap(true);
    recover.hide();
    dismiss.hide();
    h = line();
    h->addWidget(label("02   /   TRANSFERS", "eyebrow"));
    h->addStretch();
    h->addWidget(&stats);
    h->addWidget(&clearBtn);
    table(queue, "Queue", {"#", "FILE", "STATUS", "PROGRESS", "SPEED", "WAIT"});
    queue.setItemDelegate(new Cell(&queue));
    auto fixed = [](QTableWidget &t, int col, int width) {
      t.horizontalHeader()->setSectionResizeMode(col, QHeaderView::Fixed);
      t.setColumnWidth(col, width);
    };
    fixed(queue, 0, 65);
    fixed(queue, 2, 148);
    fixed(queue, 4, 119);
    fixed(queue, 5, 98);
    table(segments, "Segments",
          {"PART", "BYTE RANGE", "PID", "BYTES", "PROGRESS", "STATE"});
    fixed(segments, 0, 68);
    fixed(segments, 2, 89);
    table(integrity, "Integrity",
          {"PART", "VERIFICATION", "RETRIES", "SHA-256"});
    fixed(integrity, 0, 68);
    fixed(integrity, 1, 152);
    fixed(integrity, 2, 105);
    layout->addWidget(&tabs, 1);
    h = line();
    h->addWidget(&summary, 1);
    h->addWidget(&pauseButton);
    h->addWidget(&cancel);
    h->addWidget(&parts);
    h->addWidget(&folder);
    h->addWidget(&openFile);
    openFile.setObjectName("primary");
    details.setWordWrap(true);
    details.setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(&details);
    connect(&add, &QPushButton::clicked, this, [this] { submit(); });
    connect(&url, &QPlainTextEdit::textChanged, this, [this] {
      auto n = links().size();
      add.setEnabled(n > 0 && !recover.isVisible());
      add.setText(n > 1 ? QString("↓  Download %1 files").arg(n)
                        : "↓   Download");
    });
    connect(&policy, &QComboBox::currentTextChanged, this, [this] {
      if (loaded && policy.isEnabled())
        configure();
    });
    connect(&limit, &QSpinBox::editingFinished, this, [this] {
      if (loaded && limit.isEnabled())
        configure();
    });
    connect(&recover, &QPushButton::clicked, this, [this] {
      loaded = false;
      sendCommand({{"action", "recover"}});
    });
    connect(&dismiss, &QPushButton::clicked, this, [this] {
      if (QMessageBox::question(
              this, "Start fresh",
              "Discard the recovery queue? Files and parts stay on disk.") ==
          QMessageBox::Yes)
        sendCommand({{"action", "discard"}});
    });
    connect(&clearBtn, &QPushButton::clicked, this,
            [this] { sendCommand({{"action", "clear"}}); });
    connect(&pauseButton, &QPushButton::clicked, this,
            [this] { sendCommand({{"action", "pause"}, {"id", selected}}); });
    connect(&cancel, &QPushButton::clicked, this,
            [this] { sendCommand({{"action", "cancel"}, {"id", selected}}); });
    connect(&folder, &QPushButton::clicked, this,
            [this] { reveal(outputDir()); });
    connect(&parts, &QPushButton::clicked, this, [this] {
      auto dir = piecesDir() + "/" + str(current, "name");
      reveal(QFileInfo(dir).isDir() ? dir : piecesDir());
    });
    connect(&openFile, &QPushButton::clicked, this, [this] {
      if (str(current, "state") == "Complete")
        reveal(finalFile(current));
    });
    connect(&queue, &QTableWidget::cellClicked, this,
            [this](int, int) { refresh(); });
    connect(&queue, &QTableWidget::cellDoubleClicked, this, [this](int, int) {
      refresh();
      if (openFile.isEnabled())
        openFile.click();
    });
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] { refresh(); });
    timer->start(130);
  }
  void refresh() {
    if (quitting) {
      close();
      return;
    }
    J x;
    {
      Lock l(queueMutex);
      x = snapshot;
    }
    if (x.empty())
      return;
    bool can = x["recoverable"].toBool();
    recover.setVisible(can);
    dismiss.setVisible(can);
    auto s = x["settings"].toObject();
    if (!loaded && !can) {
      policy.setCurrentText(str(s, "policy"));
      limit.setValue(num(s, "limit"));
      interval.setValue(num(s, "interval"));
      automatic.setChecked(s["auto"].toBool());
      loaded = true;
    }
    for (QWidget *w :
         QList<QWidget *>{&policy, &limit, &settingsBtn, &clearBtn})
      w->setEnabled(!can);
    add.setEnabled(!can && !links().isEmpty());
    auto a = x["jobs"].toArray();
    int active = 0, finished = 0;
    qint64 rate = 0;
    for (auto v : a) {
      auto j = v.toObject();
      auto st = str(j, "state");
      active += st == "Running";
      finished += st == "Complete";
      rate += num(j, "rate");
    }
    message.setText(
        (x["paused"].toBool() ? QString("Paused   /   ") : QString()) +
        str(x, "note"));
    stamp.setText(automatic.isChecked()
                      ? "Checkpoint    " +
                            (str(x, "stamp").isEmpty() ? "—" : str(x, "stamp"))
                      : "Checkpoints off");
    stats.setText(QString("%1 active    %2 complete    %3 KiB/s")
                      .arg(active)
                      .arg(finished)
                      .arg(rate / 1024));
    queueRows(&queue, a);
    if (queue.currentRow() < 0 && !a.empty())
      queue.selectRow(0);
    current = queue.currentRow() < 0 ? J{} : a[queue.currentRow()].toObject();
    auto j = current;
    selected = str(j, "id");
    auto st = str(j, "state");
    segmentRows(&segments, j);
    integrityRows(&integrity, j);
    pauseButton.setText(st == "Paused" ? "Resume" : "Pause");
    pauseButton.setEnabled(ongoing(st) && st != "Verifying");
    cancel.setEnabled(ongoing(st));
    openFile.setEnabled(st == "Complete");
    summary.setText(j.empty()
                        ? "No file selected"
                        : QFontMetrics(summary.font())
                              .elidedText(str(j, "name"), Qt::ElideMiddle,
                                          qMax(126, summary.width() - 4)));
    summary.setToolTip(str(j, "name"));
    if (st == "Link failed") {
      details.setText(str(j, "reason") + "   •   " + str(j, "url").left(90));
      return;
    }
    details.setText(
        j.empty()
            ? "Select a file in the queue to inspect its segments and "
              "integrity."
            : QString("%1 / %2 KiB     •     %3 cache    %4 hits    %5 misses  "
                      "   •     %6 retries     •     Merged %7 / %8")
                      .arg(total(j) / 1024)
                      .arg(num(j, "size") / 1024)
                      .arg(str(j, "cache"))
                      .arg(num(j, "hits"))
                      .arg(num(j, "misses"))
                      .arg(num(j, "retries"))
                      .arg(num(j, "merged"))
                      .arg(j["parts"].toArray().size()) +
                  (st == "Complete" ? "\nSHA-256   " + str(j, "sha") : ""));
  }
};
