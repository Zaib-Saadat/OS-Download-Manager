struct Scheduler {
  QString selected;
  long long since = 0;
  QString choose(QStringList ids, bool rr, long long t) {
    if (ids.isEmpty()) {
      selected.clear();
      return {};
    }
    if (!rr || !ids.contains(selected)) {
      selected = ids.first();
      since = t;
    } else if (t - since >= 1000) {
      selected = ids[(ids.indexOf(selected) + 1) % ids.size()];
      since = t;
    }
    return selected;
  }
};
Scheduler scheduler;
QList<J> jobs;
J settings{
    {"policy", "Parallel"}, {"limit", 0}, {"interval", 5}, {"auto", true}};
std::mutex queueMutex;
J snapshot;
QString note = "Ready";
bool paused = false;
bool ongoing(QString s) {
  return s == "Queued" || s == "Running" || s == "Paused" || s == "Verifying";
}
qint64 total(J j) {
  qint64 sum = 0;
  for (auto v : j["parts"].toArray())
    sum += num(v.toObject(), "bytes");
  return sum;
}
J state() {
  A a;
  for (auto j : jobs)
    a.append(j);
  return {
      {"jobs", a}, {"settings", settings}, {"note", note}, {"paused", paused}};
}
