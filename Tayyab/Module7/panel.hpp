void segmentRows(QTableWidget *t, J j) {
  auto a = j["parts"].toArray();
  t->setRowCount(a.size());
  int i = 0;
  for (auto v : a) {
    auto p = v.toObject();
    auto x = num(p, "first"), n = num(p, "length");
    row(t, i,
        {number(i + 1), number(x) + " – " + number(x + n - 1),
         number(num(p, "pid")), number(num(p, "bytes")),
         number(100 * num(p, "bytes") / qMax<qint64>(1, n)) + "%",
         str(p, "status")});
    i++;
  }
}
