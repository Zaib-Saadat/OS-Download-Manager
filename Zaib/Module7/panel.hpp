void queueRows(QTableWidget *t, A a) {
  t->setRowCount(a.size());
  int i = 0;
  for (auto v : a) {
    auto j = v.toObject();
    row(t, i,
        {number(i + 1), str(j, "name"), str(j, "state"),
         number(100 * total(j) / qMax<qint64>(1, num(j, "size"))) + "%",
         number(num(j, "rate") / 1024) + " KiB/s",
         number(num(j, "wait")) + " ms"});
    i++;
  }
}
