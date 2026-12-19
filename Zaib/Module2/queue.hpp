int commands;
int commandWriter;
std::map<QString, std::future<J>> probes;
QString reserveName(QString base, QString id) {
  base = cleanName(base);
  QFileInfo info(base);
  for (int i = 0; i < 9999; i++) {
    QString name =
        i ? info.completeBaseName() + " (" + QString::number(i) + ")" +
                (info.suffix().isEmpty() ? QString() : "." + info.suffix())
          : base;
    bool held = false;
    for (auto other : jobs)
      if (str(other, "id") != id && str(other, "name") == name) {
        held = true;
        break;
      }
    if (held || QFileInfo::exists(outputDir() + "/" + name) ||
        QFileInfo::exists(piecesDir() + "/" + name))
      continue;
    if (QDir().mkdir(piecesDir() + "/" + name))
      return name;
    return {};
  }
  return {};
}
// Only the scheduler touches jobs. Bounded background probes keep other
// transfers responsive.
void checkSources() {
  for (auto &j : jobs) {
    auto id = str(j, "id");
    if (str(j, "state") != "Checking")
      continue;
    auto it = probes.find(id);
    if (it == probes.end()) {
      if (probes.size() >= 4)
        continue;
      probes.emplace(id,
                     std::async(std::launch::async, [item = J(j)]() mutable {
                       if (!probe(item))
                         item["state"] = "Link failed";
                       return item;
                     }));
      continue;
    }
    if (it->second.wait_for(milliseconds(0)) != std::future_status::ready)
      continue;
    j = it->second.get();
    probes.erase(it);
    if (str(j, "state") == "Link failed") {
      note = "Check the failed URL or server permissions.";
      continue;
    }
    auto name = reserveName(
        str(j, "filename").isEmpty() ? str(j, "name") : str(j, "filename"), id);
    if (name.isEmpty()) {
      j["state"] = "Folder error";
      continue;
    }
    j["name"] = name;
    j["parts"] =
        ranges(num(j, "size"),
               j["ranges"].toBool() ? qBound(1, int(num(j, "count")), 8) : 1);
    j["state"] = "Queued";
    j["started"] = now();
    if (!save(id + "/job", j))
      j["state"] = "Disk error";
    checkpoint();
  }
}
void command(J c) {
  auto action = str(c, "action");
  QString id = str(c, "id");
  if (action == "exit") {
    quitting = 1;
    return;
  }
  if (action == "recover" && recoverable) {
    jobs.clear();
    restore();
    if (recoverable)
      jobs.clear();
    return;
  }
  if (action == "discard" && recoverable) {
    QFile::remove("session.json");
    QFile::remove("previous.json");
    recoverable = false;
    note = "Ready";
    return;
  }
  if (recoverable) {
    note = "Recover or dismiss the saved session first";
    return;
  }
  if (action == "settings") {
    settings = c;
    setCap(num(c, "limit"));
    if (!settings["auto"].toBool()) {
      QFile::remove("session.json");
      QFile::remove("previous.json");
      stamp.clear();
    }
    return;
  }
  if (action == "clear") {
    for (int i = jobs.size() - 1; i >= 0; --i)
      if (!ongoing(str(jobs[i], "state")) &&
          str(jobs[i], "state") != "Checking" &&
          !processes.contains(str(jobs[i], "id")))
        jobs.removeAt(i);
    note = "Finished rows cleared. Files kept.";
    checkpoint();
    return;
  }
  if (action == "add") {
    J j = c;
    QString expected = str(j, "expected");
    if (!expected.isEmpty() &&
        !QRegularExpression("^[0-9a-f]{64}$").match(expected).hasMatch()) {
      note = "Invalid expected SHA-256";
      return;
    }
    if (jobs.size() >= 32) {
      note = "Session limit reached. Start a new queue.";
      return;
    }
    QString key = QUuid::createUuid().toString(QUuid::Id128).left(12);
    if (!QDir().mkdir(key)) {
      note = "Cannot create job directory";
      return;
    }
    j["id"] = key;
    j["state"] = "Checking";
    j["name"] = cleanName(QUrl(str(j, "url")).fileName(QUrl::FullyDecoded));
    j["started"] = now();
    jobs.append(j);
    note = "Job added";
    checkpoint();
    return;
  }
  for (auto &j : jobs)
    if (str(j, "id") == id && ongoing(str(j, "state"))) {
      if (action == "cancel") {
        j["state"] = "Cancelled";
        delete processes.take(id);
      }
      if (action == "pause" && str(j, "state") != "Verifying")
        j["state"] = str(j, "state") == "Paused" ? "Queued" : "Paused";
    }
}
void handleEvent(J e) {
  auto id = str(e, "id");
  auto p = processes.value(id);
  if (!p)
    return;
  for (auto &j : jobs)
    if (str(j, "id") == id && ongoing(str(j, "state"))) {
      int i = num(e, "index");
      auto a = j["parts"].toArray();
      if (i < 0) {
        for (auto k : {"workers", "hits", "misses", "merged", "offset"})
          if (e.contains(k))
            j[k] = e[k];
        if (e.contains("error"))
          j["state"] = e["error"];
        if (e.contains("complete")) {
          j["state"] = "Complete";
          j["sha"] = e["complete"];
          j["elapsed"] = now() - num(j, "started");
          checkpoint();
          // Only remove our known parts after verified publication.
          for (int k = 0; k < a.size(); ++k) {
            auto file = part(id, k);
            QFile::remove(file);
            QFile::remove(file + ".tmp");
          }
          QDir().rmdir(partFolder(id));
        }
      } else if (i < a.size()) {
        auto z = a[i].toObject();
        for (auto k : {"status", "bytes", "hash", "pid"})
          if (e.contains(k))
            z[k] = e[k];
        if (str(e, "status") == "Failed" || str(e, "status") == "Corrupt") {
          int n = num(z, "retry") + 1;
          z["retry"] = n;
          j["retries"] = num(j, "retries") + 1;
          if (n > 3)
            j["state"] = "Retry limit";
          else {
            z["bytes"] = 0;
            z["status"] = "Retry";
            z.remove("hash");
            if (str(j, "state") != "Paused")
              j["state"] = "Queued";
            sendj(p->grants.w, {{"retry", i}});
          }
        }
        a[i] = z;
        j["parts"] = a;
      }
      break;
    }
}
void schedule() {
  checkSources();
  static QMap<QString, qint64> lastBytes;
  static long long last = now(), tick = now();
  auto t = now();
  QStringList ids;
  for (auto &j : jobs) {
    auto id = str(j, "id"), s = str(j, "state");
    if (!ongoing(s)) {
      delete processes.take(id);
      j["rate"] = 0;
      continue;
    }
    if (t - last >= 500) {
      auto b = total(j);
      j["rate"] = qMax<qint64>(0, (b - lastBytes[id]) * 1000 / (t - last));
      lastBytes[id] = b;
    }
    auto child = processes.value(id);
    if (child) {
      int st = 0;
      if (child->enginePid > 0 &&
          waitpid(child->enginePid, &st, WNOHANG) == child->enginePid) {
        child->enginePid = -1;
        j["state"] = "Engine stopped";
        continue;
      }
      if (child->verifyPid > 0 &&
          waitpid(child->verifyPid, &st, WNOHANG) == child->verifyPid) {
        child->verifyPid = -1;
        if (st != 0 && s == "Verifying") {
          j["state"] = "Verifier stopped";
          continue;
        }
      }
    }
    if (s == "Verifying")
      continue;
    bool ready = true;
    for (auto v : j["parts"].toArray()) {
      auto x = str(v.toObject(), "status");
      if (x != "Ready" && x != "Verified")
        ready = false;
    }
    if (ready && s != "Paused" && !paused) {
      if (!processes.contains(id))
        launch(j);
      verify(j, processes[id]);
      continue;
    }
    if (!paused && s != "Paused")
      ids << id;
  }
  auto chosen =
      scheduler.choose(ids, str(settings, "policy") == "Round Robin", t);
  for (auto &j : jobs) {
    auto id = str(j, "id"), s = str(j, "state");
    if (!ongoing(s) || s == "Verifying")
      continue;
    bool enable = str(settings, "policy") == "Parallel"
                      ? ids.mid(0, 3).contains(id)
                      : chosen == id;
    if (s != "Paused")
      j["state"] = enable ? "Running" : "Queued";
    if (!enable && s != "Paused" && !paused)
      j["wait"] =
          num(j, "wait") + t - std::max<qint64>(tick, num(j, "started"));
    if (enable && !processes.contains(id))
      launch(j);
    auto p = processes.value(id);
    if (p && (p->granted != enable || p->lastCap != cap())) {
      p->lastCap = cap();
      p->granted = enable;
      sendj(p->grants.w,
            {{"run", enable}, {"priority", ids.indexOf(id)}, {"limit", cap()}});
    }
  }
  tick = t;
  if (t - last >= 500)
    last = t;
}
