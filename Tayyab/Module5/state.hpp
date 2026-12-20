std::mutex engineMutex;
sem_t slotsFree, monitorDone;
std::atomic<bool> running{false};
std::deque<int> pending;
QString jobid;
J spec;
int events;
QSet<pid_t> active;
void eventFor(int i, J j) {
  j["id"] = jobid;
  j["index"] = i;
  sendj(events, j);
}
