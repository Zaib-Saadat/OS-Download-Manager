void poolThread() {
  while (!quitting) {
    int i = -1;
    {
      Lock lock(engineMutex);
      if (running && !pending.empty() && !sem_trywait(&slotsFree)) {
        i = pending.front();
        pending.pop_front();
      }
    }
    if (i < 0) {
      usleep(20000);
      continue;
    }
    oneRange(i);
    sem_post(&slotsFree);
  }
}
void *monitor(void *) {
  while (!quitting) {
    {
      Lock lock(engineMutex);
      eventFor(-1,
               {{"workers", active.size()}, {"pending", int(pending.size())}});
    }
    usleep(200000);
  }
  sem_post(&monitorDone);
  return nullptr;
}
int engine(QString id, int dispatch, int retry) {
  jobid = id;
  spec = readj(id + "/job");
  events = writer("events");
  sem_init(&slotsFree, 0, 4);
  sem_init(&monitorDone, 0, 0);
  for (auto v : spec["parts"].toArray())
    if (str(v.toObject(), "status") != "Ready")
      pending.push_back(num(v.toObject(), "index"));
  std::vector<std::thread> pool;
  for (int i = 0; i < 4; i++)
    pool.emplace_back(poolThread);
  pthread_t thread;
  bool started = !pthread_create(&thread, nullptr, monitor, nullptr);
  if (started)
    pthread_detach(thread);
  Reader grants, retries;
  while (!quitting) {
    for (auto j : grants.get(dispatch)) {
      if (j.contains("run"))
        control(j["run"].toBool());
      if (j.contains("retry")) {
        Lock l(engineMutex);
        pending.push_back(num(j, "retry"));
      }
    }
    for (auto j : retries.get(retry)) {
      int i = num(j, "retry");
      eventFor(i, {{"status", "Corrupt"}});
    }
    usleep(12000);
  }
  control(true);
  for (auto &t : pool)
    t.join();
  if (started)
    while (sem_wait(&monitorDone) && errno == EINTR) {
    }
  return 0;
}
