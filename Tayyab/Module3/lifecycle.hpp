void control(bool enabled) {
  Lock lock(engineMutex);
  running = enabled;
  for (auto pid : active) {
    kill(pid, enabled ? SIGCONT : SIGSTOP);
    if (quitting) {
      kill(pid, SIGCONT);
      kill(pid, SIGTERM);
    }
  }
}
bool reaped(pid_t pid, int &status) {
  int r = waitpid(pid, &status, WNOHANG);
  return r == pid || (r < 0 && errno == ECHILD);
}
