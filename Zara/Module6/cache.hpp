struct Cache {
  QList<int> pages;
  int capacity;
  bool lru;
  int misses = 0, hits = 0;
  void access(int key) {
    if (pages.contains(key)) {
      hits++;
      if (!lru)
        return;
      pages.removeOne(key);
    } else {
      misses++;
      if (pages.size() >= capacity)
        pages.removeFirst();
    }
    pages.append(key);
  }
};
