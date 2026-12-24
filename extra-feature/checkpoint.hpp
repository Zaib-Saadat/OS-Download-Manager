QString stamp;
bool recoverable = false;
void checkpoint() {
  if (!settings["auto"].toBool() || recoverable)
    return;
  auto j = state();
  j["schema"] = 1;
  j["time"] = QDateTime::currentDateTime().toString("hh:mm:ss");
  if (readj("session.json")["schema"].toInt() == 1)
    save("previous.json", readj("session.json"));
  if (save("session.json", j)) {
    stamp = str(j, "time");
    int fd = open(".", O_DIRECTORY | O_RDONLY);
    if (fd >= 0) {
      fsync(fd);
      close(fd);
    }
  } else
    note = "Cannot write checkpoint";
}
J saved() {
  auto j = readj("session.json");
  if (num(j, "schema") != 1 || !j["jobs"].isArray())
    j = readj("previous.json");
  return j;
}
size_t probeHeader(char *p, size_t n, size_t m, void *data) {
  QByteArray h(p, int(n * m));
  auto &j = *(J *)data;
  if (h.startsWith("HTTP/")) {
    j.remove("etag");
    j.remove("modified");
    j.remove("ranges");
    j.remove("rangeSize");
    j.remove("filename");
  }
  if (h.toLower().startsWith("content-disposition:")) {
    QString text = QString::fromUtf8(h);
    auto ext =
        QRegularExpression("(?i)filename\\*\\s*=\\s*UTF-8'[^']*'([^;\\r\\n]+)")
            .match(text);
    auto plain = QRegularExpression(
                     "(?i)filename\\s*=\\s*(?:\"([^\"]+)\"|([^;\\r\\n]+))")
                     .match(text);
    if (ext.hasMatch())
      j["filename"] = cleanName(
          QUrl::fromPercentEncoding(ext.captured(1).trimmed().toUtf8()));
    else if (plain.hasMatch())
      j["filename"] = cleanName(plain.captured(1) + plain.captured(2));
  }
  if (h.toLower().startsWith("content-range: bytes 0-0/")) {
    j["rangeSize"] = h.trimmed().split('/').last().toLongLong();
    j["ranges"] = true;
  }
  if (h.toLower().startsWith("etag:"))
    j["etag"] = QString::fromLatin1(h.mid(5).trimmed());
  if (h.toLower().startsWith("last-modified:"))
    j["modified"] = QString::fromLatin1(h.mid(14).trimmed());
  if (h.toLower().startsWith("accept-ranges:"))
    j["ranges"] = h.toLower().contains("bytes");
  return n * m;
}
size_t stopAfterHeaders(char *, size_t, size_t, void *) { return 0; }
bool probe(J &j) {
  auto url = str(j, "url").toUtf8();
  auto u = QUrl::fromEncoded(url);
  if (!(u.scheme() == "http" || u.scheme() == "https") || u.host().isEmpty() ||
      !u.userInfo().isEmpty() || url.size() > 1800)
    return false;
  auto c = curl_easy_init();
  options(c, url);
  curl_easy_setopt(c, CURLOPT_NOBODY, 1L);
  curl_easy_setopt(c, CURLOPT_TIMEOUT, 12L);
  curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, probeHeader);
  curl_easy_setopt(c, CURLOPT_HEADERDATA, &j);
  auto r = curl_easy_perform(c);
  curl_off_t size = -1;
  curl_easy_getinfo(c, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &size);
  long status = 0;
  curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
  if (!quitting &&
      (status == 405 || status == 403 || status == 501 || (!r && size <= 0))) {
    curl_easy_setopt(c, CURLOPT_NOBODY, 0L);
    curl_easy_setopt(c, CURLOPT_RANGE, "0-0");
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, stopAfterHeaders);
    r = curl_easy_perform(c);
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
    if (status == 206)
      size = num(j, "rangeSize");
    else {
      curl_easy_getinfo(c, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &size);
      j["ranges"] = false;
    }
    if (r == CURLE_WRITE_ERROR && (status == 200 || status == 206) && size > 0)
      r = CURLE_OK;
  }
  curl_easy_cleanup(c);
  if (r || size < 1 || size > 9007199254740991LL) {
    j["reason"] = status >= 400 ? QString("Server returned HTTP %1").arg(status)
                  : r           ? QString(curl_easy_strerror(r))
                                : QString("Server gave no usable file size");
    return false;
  }
  j["size"] = qint64(size);
  return true;
}
void restore() {
  if (!recoverable)
    return;
  auto old = saved();
  settings = old["settings"].toObject();
  setCap(num(settings, "limit"));
  int reused = 0;
  for (auto v : old["jobs"].toArray()) {
    auto j = v.toObject();
    QString id = str(j, "id");
    if (!QRegularExpression("^[a-f0-9]{12}$").match(id).hasMatch() ||
        !QFileInfo(id).isDir() || QFileInfo(id).isSymLink())
      continue;
    if (ongoing(str(j, "state"))) {
      if (!QDir().mkpath(partFolder(id))) {
        j["state"] = "Folder error";
        jobs.append(j);
        continue;
      }
      J meta{{"url", j["url"]}};
      if (!probe(meta)) {
        j["state"] = "Link failed";
        jobs.append(j);
        continue;
      }
      bool same =
          meta["size"] == j["size"] && meta["etag"] == j["etag"] &&
          meta["modified"] == j["modified"] &&
          (str(j, "etag").startsWith('"') || !str(j, "modified").isEmpty() ||
           !str(j, "expected").isEmpty());
      auto oldparts = j["parts"].toArray();
      auto a = ranges(num(meta, "size"),
                      meta["ranges"].toBool() ? oldparts.size() : 1);
      for (int i = 0; i < a.size() && same && a.size() == oldparts.size();
           i++) {
        auto p = oldparts[i].toObject();
        auto f = part(id, i);
        if (num(p, "first") == num(a[i].toObject(), "first") &&
            num(p, "length") == num(a[i].toObject(), "length") &&
            str(p, "hash").size() == 64 &&
            QFileInfo(f).size() == num(p, "length") &&
            digest(f) == str(p, "hash")) {
          p["status"] = "Ready";
          p["pid"] = 0;
          a[i] = p;
          reused++;
        }
      }
      for (auto k : {"etag", "modified", "size"})
        j[k] = meta.value(k);
      j["started"] = now();
      j["parts"] = a;
      j["state"] = "Queued";
      j["merged"] = 0;
      j["rate"] = 0;
    }
    jobs.append(j);
  }
  recoverable = false;
  note = QString("Recovery validated • %1 chunks reused").arg(reused);
}
