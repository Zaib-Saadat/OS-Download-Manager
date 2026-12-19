void oneRange(int i) {
  Channel request, response;
  auto j = spec["parts"].toArray()[i].toObject();
  for (auto k : {"url", "etag", "size"})
    j[k] = spec[k];
  pid_t p = spawn("worker", jobid.toUtf8(), request.r, response.w);
  close(request.r);
  close(response.w);
  if (p > 0) {
    {
      Lock lock(engineMutex);
      active.insert(p);
      if (!running)
        kill(p, SIGSTOP);
    }
    eventFor(i, {{"status", "Fetching"}, {"pid", p}, {"bytes", 0}});
    if (!sendj(request.w, j))
      kill(p, SIGKILL);
    Reader reader;
    int status = -1;
    QString hash;
    long long stop = 0;
    for (;;) {
      bool done = reaped(p, status);
      for (auto msg : reader.get(response.r)) {
        if (msg.contains("hash"))
          hash = str(msg, "hash");
        else
          eventFor(i, msg);
      }
      if (done)
        break;
      if (quitting) {
        kill(p, SIGCONT);
        kill(p, SIGTERM);
        if (!stop)
          stop = now();
        if (now() - stop > 700)
          kill(p, SIGKILL);
      }
      usleep(childEvent ? 1000 : 15000);
      childEvent = 0;
    }
    {
      Lock lock(engineMutex);
      active.remove(p);
    }
    if (!quitting && status == 0 && !hash.isEmpty()) {
      eventFor(i,
               {{"status", "Ready"}, {"bytes", j["length"]}, {"hash", hash}});
      close(request.w);
      close(response.r);
      return;
    }
  }
  close(request.w);
  close(response.r);
  if (!quitting)
    eventFor(i, {{"status", "Failed"}});
}
