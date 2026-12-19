std::atomic<bool> online{false};
void *service(void *) {
  auto monitorPid = spawn("monitor", "0");
  Reader cr, er;
  auto old = saved();
  recoverable = !old["jobs"].toArray().empty();
  stamp = str(old, "time");
  if (recoverable) {
    bool pendingWork = false;
    for (auto v : old["jobs"].toArray()) {
      auto s = str(v.toObject(), "state");
      if (ongoing(s) || s == "Checking")
        pendingWork = true;
    }
    if (pendingWork)
      note = "Resume unfinished downloads or start a fresh queue.";
    else
      restore();
  }
  std::thread bandwidth(refill);
  long long last = now();
  online = true;
  while (!quitting) {
    if (togglePause) {
      togglePause = 0;
      paused = !paused;
    }
    pollfd pf{commands, POLLIN, 0};
    poll(&pf, 1, 0);
    if ((pf.revents & (POLLERR | POLLHUP)) || !QFileInfo::exists("commands")) {
      fprintf(stderr, "Command FIFO disconnected. Saving state.\n");
      note = "Command FIFO disconnected";
      quitting = 1;
      break;
    }
    for (auto c : cr.get(commands))
      command(c);
    for (auto e : er.get(events))
      handleEvent(e);
    schedule();
    if (now() - last >= num(settings, "interval") * 1000) {
      checkpoint();
      last = now();
    }
    static long long lastSample = 0;
    if (now() - lastSample >= 500) {
      save("queue-sample", {{"count", jobs.size()},
                            {"selected", scheduler.selected},
                            {"policy", settings["policy"]}});
      lastSample = now();
    }
    auto current = state();
    current["stamp"] = stamp;
    current["recoverable"] = recoverable;
    current["monitor"] = monitorPid;
    {
      Lock l(queueMutex);
      snapshot = current;
    }
    if (monitorPid > 0 && waitpid(monitorPid, nullptr, WNOHANG) == monitorPid)
      monitorPid = spawn("monitor", "0");
    usleep(30000);
  }
  checkpoint();
  qDeleteAll(processes);
  processes.clear();
  if (monitorPid > 0) {
    kill(monitorPid, SIGTERM);
    waitpid(monitorPid, nullptr, 0);
  }
  bandwidth.join();
  return nullptr;
}
pthread_t startService() {
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED);
  pthread_attr_setschedpolicy(&a, SCHED_RR);
  sched_param sp{};
  sp.sched_priority = sched_get_priority_min(SCHED_RR);
  pthread_attr_setschedparam(&a, &sp);
  pthread_t t;
  if (pthread_create(&t, &a, service, nullptr)) {
    fprintf(stderr,
            "Real-time scheduling unavailable. Using normal scheduling.\n");
    if (pthread_create(&t, nullptr, service, nullptr))
      throw std::runtime_error("scheduler");
  }
  pthread_attr_destroy(&a);
  return t;
}
