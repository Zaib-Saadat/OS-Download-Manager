struct Process {
  Channel grants, retries;
  int ready = -1;
  pid_t enginePid = -1, verifyPid = -1;
  bool granted = false;
  int lastCap = -1;
  void stop(pid_t &pid) {
    if (pid <= 0)
      return;
    kill(pid, SIGTERM);
    for (int i = 0; i < 100; i++) {
      if (waitpid(pid, nullptr, WNOHANG) == pid) {
        pid = -1;
        return;
      }
      usleep(20000);
    }
    kill(pid, SIGKILL);
    waitpid(pid, nullptr, 0);
    pid = -1;
  }
  ~Process() {
    stop(verifyPid);
    stop(enginePid);
    grants.shut();
    retries.shut();
    close(ready);
  }
};
QMap<QString, Process *> processes;
int watchQueue() {
  while (!quitting) {
    auto sample = readj("queue-sample");
    sample["pid"] = getpid();
    sample["time"] = now();
    save("heartbeat", sample);
    usleep(500000);
  }
  return 0;
}
void launch(J &j) {
  auto id = str(j, "id");
  auto p = new Process;
  processes[id] = p;
  save(id + "/job", j);
  p->ready = fifo(id + "/ready");
  p->enginePid = spawn("engine", id.toUtf8(), p->grants.r, p->retries.r);
  if (p->enginePid <= 0)
    j["state"] = "Failed";
}
void verify(J &j, Process *p) {
  auto id = str(j, "id");
  p->stop(p->verifyPid);
  j["state"] = "Verifying";
  j["merged"] = 0;
  if (!save(id + "/job", j)) {
    j["state"] = "Disk error";
    return;
  }
  p->verifyPid = spawn("verify", id.toUtf8(), p->ready, p->retries.w);
  if (p->verifyPid <= 0 ||
      !sendj(p->ready, {{"id", id},
                        {"metadata", id + "/job"},
                        {"prefix", partFolder(id) + "/part-"}}))
    j["state"] = "Verifier failed";
}
