#include <iostream>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

void fill_array(int a[20], unsigned seed) {
    std::srand(seed);
    for (int i = 0; i < 20; ++i) a[i] = std::rand() % 100;
}

int min_range(const int a[20], int L, int R) {
    int m = a[L];
    for (int i = L + 1; i <= R; ++i) m = (a[i] < m ? a[i] : m);
    return m;
}

int main() {
    unsigned seed = static_cast<unsigned>(std::time(nullptr));
    int a[20]; fill_array(a, seed);

    std::cout << "Array: [";
    for (int i = 0; i < 20; ++i) std::cout << a[i] << (i + 1 < 20 ? ", " : "");
    std::cout << "]\n";

    int fd[2];
    if (pipe(fd) == -1) { perror("pipe"); return 1; }

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }

    if (pid == 0) {
        close(fd[0]);
        int childMin = min_range(a, 10, 19);
        if (write(fd[1], &childMin, sizeof(childMin)) != sizeof(childMin)) perror("write");
        close(fd[1]);
        std::cout << "[Child  PID " << getpid() << "] min(second half 10..19) = " << childMin << "\n";
        _exit(0);
    }
    else {
        close(fd[1]);
        int parentMin = min_range(a, 0, 9);
        int childMin = 0;
        if (read(fd[0], &childMin, sizeof(childMin)) != sizeof(childMin)) perror("read");
        close(fd[0]);
        int status = 0; waitpid(pid, &status, 0);

        std::cout << "[Parent PID " << getpid() << "] min(first half 0..9)  = " << parentMin << "\n";
        int overall = (parentMin < childMin ? parentMin : childMin);
        std::cout << "Final result:\n"
            << "  Child PID:  " << pid << ", child min = " << childMin << "\n"
            << "  Parent PID: " << getpid() << ", parent min = " << parentMin << "\n"
            << "  Array minimum = " << overall << "\n";
    }
    return 0;
}
