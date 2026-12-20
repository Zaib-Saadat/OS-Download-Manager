// One process-shared semaphore. One token permits up to 1024 bytes.
struct Budget {
  sem_t tokens;
  int limit;
};
Budget *budget;
void mapBudget(bool init) {
  int fd = open("budget", O_RDWR | O_CREAT | O_CLOEXEC, 0600);
  if (fd < 0 || ftruncate(fd, sizeof(Budget)))
    throw std::runtime_error("budget file");
  budget = (Budget *)mmap(nullptr, sizeof(Budget), PROT_READ | PROT_WRITE,
                          MAP_SHARED, fd, 0);
  close(fd);
  if (budget == MAP_FAILED)
    throw std::runtime_error("mmap");
  if (init) {
    memset(budget, 0, sizeof(Budget));
    if (sem_init(&budget->tokens, 1, 0))
      throw std::runtime_error("sem_init");
  }
}
int cap() { return __atomic_load_n(&budget->limit, __ATOMIC_RELAXED); }
void setCap(int v) { __atomic_store_n(&budget->limit, v, __ATOMIC_RELAXED); }
