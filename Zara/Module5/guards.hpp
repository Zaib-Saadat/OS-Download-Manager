sem_t checks;
std::mutex mergeMutex;
#include <condition_variable>
std::condition_variable verifiedCV;
QSet<int> verified;
bool invalid = false;
Cache cache;
