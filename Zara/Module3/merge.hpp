void mergeChunks() {
  QSaveFile out(jobid + "/assembled");
  if (!out.open(QFile::WriteOnly)) {
    eventFor(-1, {{"error", "Output unavailable"}});
    return;
  }
  auto a = spec["parts"].toArray();
  QCryptographicHash full(QCryptographicHash::Sha256);
  for (int i = 0; i < a.size(); i++) {
    std::unique_lock<std::mutex> lock(mergeMutex);
    while (!verified.contains(i) && !invalid && !quitting)
      verifiedCV.wait_for(lock, milliseconds(100));
    if (invalid || quitting)
      return;
    cache.access(i);
    lock.unlock();
    QFile f(part(jobid, i));
    if (!f.open(QFile::ReadOnly)) {
      reject(i);
      return;
    }
    QCryptographicHash h(QCryptographicHash::Sha256);
    while (!f.atEnd() && !quitting) {
      auto b = f.read(65536);
      if (b.isEmpty() || out.write(b) != b.size()) {
        eventFor(-1, {{"error", "Merge I/O error"}});
        return;
      }
      h.addData(b);
      full.addData(b);
    }
    if (quitting)
      return;
    if (h.result().toHex() != str(a[i].toObject(), "hash").toUtf8()) {
      reject(i);
      return;
    }
    {
      Lock guard(mergeMutex);
      eventFor(-1, {{"merged", i + 1},
                    {"hits", cache.hits},
                    {"misses", cache.misses},
                    {"offset", out.pos()}});
    }
  }
  auto sha = QString(full.result().toHex());
  if (!str(spec, "expected").isEmpty() && sha != str(spec, "expected")) {
    eventFor(-1, {{"error", "SHA-256 mismatch"}});
    return;
  }
  if (!quitting && out.pos() == num(spec, "size") && out.flush() &&
      fsync(out.handle()) == 0 && out.commit()) {
    // Publish without replacing an existing file, even if one appeared during
    // transfer.
    if (link(path(jobid + "/assembled"), path(finalFile(spec))) != 0) {
      eventFor(-1, {{"error", "Cannot publish file"}});
      return;
    }
    unlink(path(jobid + "/assembled"));
    eventFor(-1, {{"complete", sha}});
  } else
    eventFor(-1, {{"error", "Output commit failed"}});
}
