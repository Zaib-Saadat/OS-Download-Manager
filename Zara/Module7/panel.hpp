void integrityRows(QTableWidget *t, J j) {
  auto a = j["parts"].toArray();
  t->setRowCount(a.size());
  int i = 0;
  for (auto v : a) {
    auto p = v.toObject();
    row(t, i,
        {number(i + 1), str(p, "status"), number(num(p, "retry")),
         str(p, "hash")});
    i++;
  }
}
