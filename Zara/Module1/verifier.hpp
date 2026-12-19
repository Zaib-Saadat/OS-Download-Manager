int verifier(QString id, int ready, int retry) {
  jobid = id;
  retryfd = retry;
  events = writer("events");
  Reader r;
  long long start = now();
  while (!quitting && now() - start < 3000) {
    auto messages = r.get(ready);
    if (!messages.empty() && str(messages.first(), "id") == id) {
      spec = readj(str(messages.first(), "metadata"));
      break;
    }
    usleep(5000);
  }
  if (spec.isEmpty())
    return 1;
  cache.capacity = std::max(1, int(num(spec, "capacity")));
  cache.lru = str(spec, "cache") == "LRU";
  sem_init(&checks, 0, 1);
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 2 * 1024 * 1024);
  pthread_t t;
  if (pthread_create(&t, &attr, check, nullptr))
    return 2;
  pthread_attr_destroy(&attr);
  std::thread merge(mergeChunks);
  pthread_join(t, nullptr);
  merge.join();
  return 0;
}
