void refill() {
  long long last = now();
  double credit = 0;
  while (!quitting) {
    auto t = now();
    int rate = cap(), available = 0;
    credit += rate * (t - last) / 1000.;
    last = t;
    sem_getvalue(&budget->tokens, &available);
    int amount = std::min(int(credit), std::max(0, rate / 8 + 1 - available));
    credit -= int(credit);
    while (amount-- > 0)
      sem_post(&budget->tokens);
    usleep(20000);
  }
}
