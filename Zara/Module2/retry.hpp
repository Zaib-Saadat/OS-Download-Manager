int retryfd;
void reject(int i) {
  Lock lock(mergeMutex);
  if (!invalid && !quitting)
    sendj(retryfd, {{"retry", i}});
  invalid = true;
  verifiedCV.notify_all();
}
