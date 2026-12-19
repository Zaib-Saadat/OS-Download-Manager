void *check(void *) {
  auto a = spec["parts"].toArray();
  for (int i = 0; i < a.size() && !quitting; i++) {
    if (sem_wait(&checks))
      return nullptr;
    auto p = a[i].toObject();
    auto file = part(jobid, i);
    bool ok = QFileInfo(file).size() == num(p, "length") &&
              digest(file) == str(p, "hash");
    sem_post(&checks);
    if (!ok) {
      reject(i);
      break;
    }
    {
      Lock lock(mergeMutex);
      cache.access(i);
      verified.insert(i);
      verifiedCV.notify_all();
    }
    eventFor(i, {{"status", "Verified"}});
  }
  return nullptr;
}
