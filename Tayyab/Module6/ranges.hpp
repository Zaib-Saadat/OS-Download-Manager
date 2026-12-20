A ranges(qint64 bytes, int count) {
  A a;
  if (bytes < 1 || count < 1)
    return a;
  count = int(std::min<qint64>(bytes, count));
  for (int i = 0; i < count; i++) {
    qint64 first = bytes / count * i + std::min<qint64>(i, bytes % count);
    qint64 len = bytes / count + (i < bytes % count);
    a.append(J{{"index", i},
               {"first", first},
               {"length", len},
               {"bytes", 0},
               {"status", "Pending"}});
  }
  return a;
}
