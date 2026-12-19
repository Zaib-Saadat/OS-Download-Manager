struct Transfer {
  QFile file;
  QCryptographicHash hash{QCryptographicHash::Sha256};
  int result;
  qint64 bytes = 0, length = 0, credit = 0, last = 0;
  QByteArray range;
};
size_t headers(char *data, size_t n, size_t m, void *ctx) {
  QByteArray h(data, int(n * m));
  if (h.toLower().startsWith("content-range:"))
    ((Transfer *)ctx)->range = h.mid(14).trimmed();
  return n * m;
}
size_t receive(char *data, size_t n, size_t m, void *ctx) {
  Transfer &t = *(Transfer *)ctx;
  int size = int(n * m);
  if (t.bytes + size > t.length)
    return 0;
  while (cap() && t.credit < size && !quitting) {
    if (sem_trywait(&budget->tokens) == 0)
      t.credit += 1024;
    else
      usleep(2000);
  }
  if (quitting || t.file.write(data, size) != size)
    return 0;
  if (cap())
    t.credit -= size;
  t.hash.addData(data, size);
  t.bytes += size;
  if (now() - t.last > 100) {
    sendj(t.result, {{"bytes", t.bytes}});
    t.last = now();
  }
  return size;
}
int abortCurl(void *, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
  return quitting;
}
void options(CURL *c, const QByteArray &url) {
  curl_easy_setopt(c, CURLOPT_URL, url.constData());
  curl_easy_setopt(c,CURLOPT_USERAGENT,"Relay/2.0 (Linux; Qt)");
  auto certs=qgetenv("SSL_CERT_FILE");
  if(!certs.isEmpty())curl_easy_setopt(c,CURLOPT_CAINFO,certs.constData());
  curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(c, CURLOPT_MAXREDIRS, 5L);
#if LIBCURL_VERSION_NUM >= 0x075500
  curl_easy_setopt(c, CURLOPT_PROTOCOLS_STR, "http,https");
  curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS_STR, "http,https");
#else
  curl_easy_setopt(c, CURLOPT_PROTOCOLS,
                   long(CURLPROTO_HTTP | CURLPROTO_HTTPS));
  curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS,
                   long(CURLPROTO_HTTP | CURLPROTO_HTTPS));
#endif
  curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L);
  curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
  curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 10L);
  curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, abortCurl);
  curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
}
int worker(QString id, int in, int out) {
  mapBudget(false);
  Reader reader;
  J j;
  while (!quitting && j.isEmpty()) {
    auto a = reader.get(in);
    if (!a.empty())
      j = a.first();
    else
      usleep(2000);
  }
  if (quitting)
    return 1;
  Transfer t;
  t.result = out;
  t.length = num(j, "length");
  QString name = part(id, num(j, "index"));
  t.file.setFileName(name + ".tmp");
  if (!t.file.open(QFile::WriteOnly))
    return 2;
  auto url = str(j, "url").toUtf8();
  auto range = QByteArray::number(num(j, "first")) + "-" +
               QByteArray::number(num(j, "first") + t.length - 1);
  CURL *c = curl_easy_init();
  options(c, url);
  if (t.length != num(j, "size"))
    curl_easy_setopt(c, CURLOPT_RANGE, range.constData());
  curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, receive);
  curl_easy_setopt(c, CURLOPT_WRITEDATA, &t);
  curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, headers);
  curl_easy_setopt(c, CURLOPT_HEADERDATA, &t);
  auto tag = str(j, "etag").toUtf8();
  curl_slist *list = nullptr;
  if (tag.startsWith('"')) {
    list = curl_slist_append(list, ("If-Match: " + tag).constData());
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, list);
  }
  curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1L);
  curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 90L);
  auto rc = curl_easy_perform(c);
  long code = 0;
  curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
  curl_easy_cleanup(c);
  curl_slist_free_all(list);
  bool ok =
      !rc && t.bytes == t.length &&
      ((code == 200 && t.length == num(j, "size")) ||
       (code == 206 && t.range == "bytes " + range + "/" +
                                      QByteArray::number(num(j, "size"))));
  if (!ok || !t.file.flush() || fsync(t.file.handle()))
    return 3;
  t.file.close();
  if (rename(path(name + ".tmp"), path(name)))
    return 4;
  return sendj(out,
               {{"bytes", t.bytes}, {"hash", QString(t.hash.result().toHex())}})
             ? 0
             : 5;
}
