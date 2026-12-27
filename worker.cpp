#include <iostream>
#include <unistd.h>

int main(int argc, char* argv[]) {
    std::cout << "[Worker Binary] Started successfully. PID: " << getpid()
              << ", PPID: " << getppid() << std::endl;

    if (argc > 1) {
        std::cout << "[Worker Binary] Argument received: " << argv[1] << std::endl;
    }

    std::cout << "[Worker Binary] Processing task..." << std::endl;
    sleep(1);
    std::cout << "[Worker Binary] Task finished cleanly." << std::endl;
    return 0;
}
