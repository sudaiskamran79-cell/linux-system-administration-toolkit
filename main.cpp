#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <errno.h>
#include <fcntl.h>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace fs_util {

// Ensure any relative target stays strictly inside the current working directory.
bool isSafeRelativeName(const std::string& name, std::string& cleanRelPath) {
    if (name.empty()) {
        return false;
    }
    if (name[0] == '/' || name.find("..") != std::string::npos) {
        return false;
    }
    cleanRelPath = name;
    if (cleanRelPath.rfind("./", 0) == 0) {
        cleanRelPath = cleanRelPath.substr(2);
    }
    return !cleanRelPath.empty();
}

std::string currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm tm_buf{};
    localtime_r(&now, &tm_buf);
    char buf[64];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm_buf);
    return std::string(buf);
}

void logAction(const std::string& action) {
    std::ofstream logFile("toolkit_execution.log", std::ios::app);
    if (logFile.is_open()) {
        logFile << "[" << currentTimestamp() << "] " << action << "\n";
    }
}

std::string runCommandCapture(const std::string& cmd) {
    std::string result;
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) {
        return "Error executing command: " + cmd;
    }
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }
    pclose(pipe);
    return result;
}

} // namespace fs_util

// Input validation helpers
int readIntInRange(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            // Input closed (e.g. Ctrl+D): exit instead of looping forever.
            std::cout << "\nInput closed. Exiting.\n";
            std::exit(0);
        }
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) {
            std::cout << "Invalid input! Please enter a number between "
                      << minVal << " and " << maxVal << ".\n";
            continue;
        }
        size_t end = line.find_last_not_of(" \t\r\n");
        std::string trimmed = line.substr(start, end - start + 1);

        bool allDigits = true;
        for (char c : trimmed) {
            if (!std::isdigit(static_cast<unsigned char>(c))) {
                allDigits = false;
                break;
            }
        }
        if (!allDigits) {
            std::cout << "Invalid input! Non-numeric characters are not allowed.\n";
            continue;
        }

        try {
            int val = std::stoi(trimmed);
            if (val < minVal || val > maxVal) {
                std::cout << "Choice out of range! Please enter a value from "
                          << minVal << " to " << maxVal << ".\n";
                continue;
            }
            return val;
        } catch (...) {
            std::cout << "Invalid number! Please try again.\n";
        }
    }
}

std::string readLinePrompt(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    size_t start = line.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = line.find_last_not_of(" \t\r\n");
    return line.substr(start, end - start + 1);
}

// ============================================================================
// Module 1: System Information and Monitoring
// ============================================================================
void moduleSystemInformation() {
    std::cout << "\n--- SYSTEM INFORMATION ---\n";

    std::string user = fs_util::runCommandCapture("whoami 2>/dev/null");
    std::string osInfo = fs_util::runCommandCapture("uname -s -r -o 2>/dev/null");
    std::string dateTime = fs_util::runCommandCapture("date '+%Y-%m-%d %H:%M:%S %Z' 2>/dev/null");
    std::string cpuModel = fs_util::runCommandCapture(
        "lscpu 2>/dev/null | grep -i 'Model name' | head -n 1 | sed 's/Model name:[[:space:]]*//'");
    if (cpuModel.empty()) {
        cpuModel = fs_util::runCommandCapture(
            "grep -m1 'model name' /proc/cpuinfo 2>/dev/null | cut -d: -f2 | sed 's/^[[:space:]]*//'");
    }
    std::string memUsage = fs_util::runCommandCapture(
        "free -h 2>/dev/null | awk '/^Mem:/ {print \"Used: \" $3 \" / Total: \" $2}'");
    std::string diskUsage = fs_util::runCommandCapture(
        "df -h . 2>/dev/null | awk 'NR==2 {print \"Used: \" $3 \" / \" $2 \" (\" $5 \")\"}'");
    std::string uptimeStr = fs_util::runCommandCapture("uptime -p 2>/dev/null");

    auto trimNL = [](std::string s) {
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        return s.empty() ? "N/A" : s;
    };

    std::cout << "Username: " << trimNL(user) << "\n";
    std::cout << "Operating System: " << trimNL(osInfo) << "\n";
    std::cout << "Current Date & Time: " << trimNL(dateTime) << "\n";
    std::cout << "CPU Information: " << trimNL(cpuModel) << "\n";
    std::cout << "Memory Usage: " << trimNL(memUsage) << "\n";
    std::cout << "Disk Usage (Current Dir): " << trimNL(diskUsage) << "\n";
    std::cout << "System Uptime: " << trimNL(uptimeStr) << "\n";
    std::cout << "System information displayed successfully!\n";

    fs_util::logAction("Viewed Module 1: System Information");
}

// ============================================================================
// Module 2: Process Monitoring and Management
// ============================================================================
void moduleProcessMonitoring() {
    while (true) {
        std::cout << "\n--- PROCESS MONITORING ---\n"
                  << "1. Display Running Processes\n"
                  << "2. Search for a Process by Name\n"
                  << "3. Terminate a Process by PID\n"
                  << "4. Back to Main Menu\n";
        int choice = readIntInRange("Enter choice: ", 1, 4);

        if (choice == 1) {
            std::cout << "\nRunning Processes (top 20):\n";
            std::string out = fs_util::runCommandCapture("ps -eo pid,ppid,stat,comm --sort=-pid | head -n 21");
            std::cout << out;
            fs_util::logAction("Displayed running processes");
        } else if (choice == 2) {
            std::string procName = readLinePrompt("Enter process name: ");
            if (procName.empty()) {
                std::cout << "Process name cannot be empty.\n";
                continue;
            }
            if (procName.find_first_of(";&|$`<>") != std::string::npos) {
                std::cout << "Invalid characters in process name.\n";
                continue;
            }
            // "exec" replaces the helper shell with pgrep, so the search does not match itself.
            std::string cmd = "exec pgrep -f -l \"" + procName + "\" 2>/dev/null";
            std::string matches = fs_util::runCommandCapture(cmd);
            if (matches.empty()) {
                std::cout << "No matching process found for '" << procName << "'.\n";
            } else {
                std::cout << "Process Found!\nMatching PIDs and names:\n" << matches;
            }
            fs_util::logAction("Searched for process: " + procName);
        } else if (choice == 3) {
            std::string pidStr = readLinePrompt("Enter PID to terminate: ");
            if (pidStr.empty() || !std::all_of(pidStr.begin(), pidStr.end(), ::isdigit)) {
                std::cout << "Please enter a valid numeric PID.\n";
                continue;
            }
            pid_t targetPid = static_cast<pid_t>(std::stoi(pidStr));
            if (targetPid <= 1 || targetPid == getpid()) {
                std::cout << "Refusing to terminate PID " << targetPid << " (unsafe or self).\n";
                continue;
            }
            if (kill(targetPid, 0) != 0) {
                if (errno == ESRCH) {
                    std::cout << "Process with PID " << targetPid << " does not exist.\n";
                } else if (errno == EPERM) {
                    std::cout << "Permission denied to signal PID " << targetPid << ".\n";
                } else {
                    std::cout << "Unable to check PID " << targetPid << ": " << strerror(errno) << "\n";
                }
                continue;
            }
            if (kill(targetPid, SIGTERM) == 0) {
                std::cout << "SIGTERM sent successfully to PID " << targetPid << ".\n";
                fs_util::logAction("Terminated process PID " + std::to_string(targetPid));
            } else {
                std::cout << "Failed to terminate PID " << targetPid << ": " << strerror(errno) << "\n";
            }
        } else {
            break;
        }
    }
}

// ============================================================================
// Module 3: File and Directory Management (Restricted to Working Directory)
// ============================================================================
void moduleFileManagement() {
    while (true) {
        std::cout << "\n--- FILE AND DIRECTORY MANAGEMENT ---\n"
                  << "1. Create File\n"
                  << "2. Create Directory\n"
                  << "3. Copy File\n"
                  << "4. Rename / Move File\n"
                  << "5. Delete File\n"
                  << "6. Display File Information (stat)\n"
                  << "7. List Directory Contents\n"
                  << "8. Back to Main Menu\n";
        int choice = readIntInRange("Enter choice: ", 1, 8);

        if (choice == 1) {
            std::string rawName = readLinePrompt("Enter file name (in working directory): ");
            std::string path;
            if (!fs_util::isSafeRelativeName(rawName, path)) {
                std::cout << "Invalid path! Keep files inside the project working directory.\n";
                continue;
            }
            struct stat st{};
            if (stat(path.c_str(), &st) == 0) {
                std::cout << "Error: '" << path << "' already exists (duplicate name).\n";
                continue;
            }
            std::ofstream out(path);
            if (!out.is_open()) {
                std::cout << "Error creating file '" << path << "': " << strerror(errno) << "\n";
                continue;
            }
            std::string content = readLinePrompt("Enter initial text (optional): ");
            if (!content.empty()) {
                out << content << "\n";
            }
            out.close();
            std::cout << "File created successfully!\n";
            fs_util::logAction("Created file: " + path);
        } else if (choice == 2) {
            std::string rawDir = readLinePrompt("Enter directory name (in working directory): ");
            std::string dirPath;
            if (!fs_util::isSafeRelativeName(rawDir, dirPath)) {
                std::cout << "Invalid directory name!\n";
                continue;
            }
            if (mkdir(dirPath.c_str(), 0755) == 0) {
                std::cout << "Directory '" << dirPath << "' created successfully!\n";
                fs_util::logAction("Created directory: " + dirPath);
            } else if (errno == EEXIST) {
                std::cout << "Error: Directory '" << dirPath << "' already exists.\n";
            } else {
                std::cout << "Error creating directory: " << strerror(errno) << "\n";
            }
        } else if (choice == 3) {
            std::string srcRaw = readLinePrompt("Enter source file name: ");
            std::string dstRaw = readLinePrompt("Enter destination file name: ");
            std::string src, dst;
            if (!fs_util::isSafeRelativeName(srcRaw, src) || !fs_util::isSafeRelativeName(dstRaw, dst)) {
                std::cout << "Invalid file path(s)! Must remain inside working directory.\n";
                continue;
            }
            struct stat stSrc{}, stDst{};
            if (stat(src.c_str(), &stSrc) != 0) {
                std::cout << "Error: Source file '" << src << "' does not exist.\n";
                continue;
            }
            if (stat(dst.c_str(), &stDst) == 0) {
                std::cout << "Error: Destination '" << dst << "' already exists.\n";
                continue;
            }
            std::ifstream in(src, std::ios::binary);
            std::ofstream out(dst, std::ios::binary);
            if (!in || !out) {
                std::cout << "Error opening files for copying.\n";
                continue;
            }
            out << in.rdbuf();
            std::cout << "File copied successfully from '" << src << "' to '" << dst << "'!\n";
            fs_util::logAction("Copied file '" + src + "' -> '" + dst + "'");
        } else if (choice == 4) {
            std::string oldRaw = readLinePrompt("Enter current file/dir name: ");
            std::string newRaw = readLinePrompt("Enter new file/dir name: ");
            std::string oldPath, newPath;
            if (!fs_util::isSafeRelativeName(oldRaw, oldPath) || !fs_util::isSafeRelativeName(newRaw, newPath)) {
                std::cout << "Invalid path(s)! Must remain inside working directory.\n";
                continue;
            }
            struct stat stOld{}, stNew{};
            if (stat(oldPath.c_str(), &stOld) != 0) {
                std::cout << "Error: '" << oldPath << "' does not exist.\n";
                continue;
            }
            if (stat(newPath.c_str(), &stNew) == 0) {
                std::cout << "Error: Target '" << newPath << "' already exists.\n";
                continue;
            }
            if (rename(oldPath.c_str(), newPath.c_str()) == 0) {
                std::cout << "Renamed/moved '" << oldPath << "' to '" << newPath << "' successfully!\n";
                fs_util::logAction("Renamed/moved '" + oldPath + "' -> '" + newPath + "'");
            } else {
                std::cout << "Error renaming/moving: " << strerror(errno) << "\n";
            }
        } else if (choice == 5) {
            std::string delRaw = readLinePrompt("Enter file name to delete: ");
            std::string delPath;
            if (!fs_util::isSafeRelativeName(delRaw, delPath)) {
                std::cout << "Invalid file path!\n";
                continue;
            }
            struct stat st{};
            if (stat(delPath.c_str(), &st) != 0) {
                std::cout << "Error: File '" << delPath << "' not found.\n";
                continue;
            }
            if (S_ISDIR(st.st_mode)) {
                std::cout << "Error: '" << delPath << "' is a directory, not a regular file.\n";
                continue;
            }
            if (unlink(delPath.c_str()) == 0) {
                std::cout << "File '" << delPath << "' deleted successfully!\n";
                fs_util::logAction("Deleted file: " + delPath);
            } else {
                std::cout << "Error deleting file: " << strerror(errno) << "\n";
            }
        } else if (choice == 6) {
            std::string infoRaw = readLinePrompt("Enter file/directory name: ");
            std::string infoPath;
            if (!fs_util::isSafeRelativeName(infoRaw, infoPath)) {
                std::cout << "Invalid path!\n";
                continue;
            }
            struct stat st{};
            if (stat(infoPath.c_str(), &st) != 0) {
                std::cout << "Error: '" << infoPath << "' does not exist.\n";
                continue;
            }
            std::cout << "Name: " << infoPath << "\n"
                      << "Type: " << (S_ISDIR(st.st_mode) ? "Directory" : "Regular File") << "\n"
                      << "Size: " << st.st_size << " bytes\n"
                      << "Inode: " << st.st_ino << "\n"
                      << "Links: " << st.st_nlink << "\n"
                      << "Octal Mode: " << std::oct << (st.st_mode & 0777) << std::dec << "\n";
            fs_util::logAction("Viewed stat info for: " + infoPath);
        } else if (choice == 7) {
            std::string dirRaw = readLinePrompt("Enter directory name ('.' for current dir): ");
            if (dirRaw.empty()) dirRaw = ".";
            std::string dirPath = ".";
            if (dirRaw != "." && !fs_util::isSafeRelativeName(dirRaw, dirPath)) {
                std::cout << "Invalid directory path!\n";
                continue;
            }
            std::cout << fs_util::runCommandCapture("ls -la \"" + dirPath + "\" 2>/dev/null");
            fs_util::logAction("Listed directory: " + dirPath);
        } else {
            break;
        }
    }
}

// ============================================================================
// Module 4: Process Creation Using fork()
// ============================================================================
void moduleForkProcesses() {
    std::cout << "\n--- PROCESS CREATION (fork) ---\n";
    std::cout << "Creating child processes...\n";
    pid_t mainParentPid = getpid();
    std::cout << "Parent PID: " << mainParentPid << "\n";

    pid_t pid1 = fork();
    if (pid1 < 0) {
        std::cerr << "fork() failed for Child 1: " << strerror(errno) << "\n";
        return;
    }
    if (pid1 == 0) {
        std::cout << "Child 1 PID: " << getpid() << " (Parent PID: " << getppid()
                  << ") -> Computing sum of 1..1000...\n";
        long long sum = 0;
        for (int i = 1; i <= 1000; ++i) sum += i;
        sleep(1);
        std::cout << "Child 1: Task completed (Sum = " << sum << ").\n";
        _exit(0);
    }

    pid_t pid2 = fork();
    if (pid2 < 0) {
        std::cerr << "fork() failed for Child 2: " << strerror(errno) << "\n";
        waitpid(pid1, nullptr, 0);
        return;
    }
    if (pid2 == 0) {
        std::cout << "Child 2 PID: " << getpid() << " (Parent PID: " << getppid()
                  << ") -> Running secondary background calculation...\n";
        sleep(2);
        std::cout << "Child 2: Task completed.\n";
        _exit(0);
    }

    std::cout << "Parent (PID " << mainParentPid << "): Waiting for Child 1 (" << pid1
              << ") and Child 2 (" << pid2 << ")...\n";
    int status = 0;
    for (int i = 0; i < 2; ++i) {
        pid_t finishedPid = wait(&status);
        if (finishedPid > 0) {
            std::cout << "Parent: Child PID " << finishedPid << " has finished.\n";
        }
    }
    std::cout << "Parent: Both child processes completed.\n";
    fs_util::logAction("Executed Module 4 fork() with two child processes");
}

// ============================================================================
// Module 5: Process Execution Using exec()
// ============================================================================
void moduleExecProcess() {
    std::cout << "\n--- PROCESS EXECUTION (exec) ---\n";
    std::cout << "Before exec() call\n";
    std::cout << "Executing another program (./worker)...\n";
    std::cout.flush();

    fs_util::logAction("Launched ./worker via execv()");

    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << "fork() failed: " << strerror(errno) << "\n";
        return;
    }
    if (pid == 0) {
        char* const args[] = {
            const_cast<char*>("worker"),
            const_cast<char*>("Module5_Exec_Demo"),
            nullptr
        };
        execv("./worker", args);

        std::cerr << "execv() failed! Make sure './worker' is compiled in the current directory. Error: "
                  << strerror(errno) << "\n";
        _exit(127);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    std::cout << "Execution completed.\n";
    std::cout << "\n[Explanation] Why statements after a successful exec() do not execute:\n"
              << "A successful exec() replaces the calling process's address space (code, data, stack,\n"
              << "and heap) with the new program image. Because the original code segment is overwritten,\n"
              << "control never returns to the lines following exec() unless exec() fails.\n";
}

// ============================================================================
// Module 6: Process Termination and Synchronization
// ============================================================================
void moduleTerminationAndSync() {
    while (true) {
        std::cout << "\n--- PROCESS TERMINATION AND SYNCHRONIZATION ---\n"
                  << "1. exit(0) and exit(1) with wait() & waitpid() status check\n"
                  << "2. Demonstrate an Orphan Process\n"
                  << "3. Demonstrate a Zombie Process\n"
                  << "4. Explanation: Normal Termination vs. Orphan vs. Zombie\n"
                  << "5. Back to Main Menu\n";
        int choice = readIntInRange("Enter choice: ", 1, 5);

        if (choice == 1) {
            pid_t c0 = fork();
            if (c0 == 0) {
                std::cout << "Child A (PID " << getpid() << "): Performing task...\n";
                sleep(1);
                std::cout << "Child A: Task completed. Terminating with exit(0).\n";
                exit(0);
            }

            pid_t c1 = fork();
            if (c1 == 0) {
                std::cout << "Child B (PID " << getpid() << "): Simulating task failure...\n";
                sleep(1);
                std::cout << "Child B: Terminating with exit(1).\n";
                exit(1);
            }

            std::cout << "Parent (PID " << getpid() << "): Waiting for Child A (" << c0
                      << ") and Child B (" << c1 << "). Using wait() for the first to finish...\n";
            // wait() returns whichever child ends first, so use its PID to identify the child.
            int st0 = 0;
            pid_t first = wait(&st0);
            const char* firstName = (first == c0) ? "Child A" : "Child B";
            if (first > 0 && WIFEXITED(st0)) {
                std::cout << "Parent: " << firstName << " finished. Child Exit Status: "
                          << WEXITSTATUS(st0) << "\n";
            }

            pid_t second = (first == c0) ? c1 : c0;
            const char* secondName = (second == c0) ? "Child A" : "Child B";
            std::cout << "Parent: Waiting specifically for " << secondName << " (" << second
                      << ") using waitpid()...\n";
            int st1 = 0;
            if (waitpid(second, &st1, 0) > 0 && WIFEXITED(st1)) {
                std::cout << "Parent: " << secondName << " finished. Child Exit Status: "
                          << WEXITSTATUS(st1) << "\n";
            }
            fs_util::logAction("Demonstrated exit(0), exit(1), wait(), and waitpid()");
        } else if (choice == 2) {
            std::cout << "\n--- Orphan Process Demo ---\n";
            pid_t subParent = fork();
            if (subParent == 0) {
                pid_t orphan = fork();
                if (orphan == 0) {
                    sleep(2);
                    std::cout << "[Orphan Child PID " << getpid()
                              << "] Original parent exited early; my new PPID is "
                              << getppid() << " (reparented to init/systemd).\n";
                    _exit(0);
                }
                std::cout << "[Sub-Parent PID " << getpid()
                          << "] Exiting immediately while Child PID " << orphan << " is still running...\n";
                _exit(0);
            }
            waitpid(subParent, nullptr, 0);
            sleep(3);
            std::cout << "Orphan process demonstration finished.\n";
            fs_util::logAction("Demonstrated orphan process");
        } else if (choice == 3) {
            std::cout << "\n--- Zombie Process Demo ---\n";
            pid_t zpid = fork();
            if (zpid == 0) {
                std::cout << "[Zombie Child PID " << getpid() << "] Exiting right away...\n";
                _exit(0);
            }
            sleep(1);
            std::cout << "[Parent PID " << getpid() << "] Child PID " << zpid
                      << " has exited, but parent has NOT called wait() yet.\n";
            std::string stateCheck = fs_util::runCommandCapture(
                "ps -o pid,ppid,stat,comm -p " + std::to_string(zpid) + " 2>/dev/null");
            std::cout << "Process table entry (look for 'Z' or 'defunct'):\n" << stateCheck;

            std::cout << "Now parent calls waitpid() to reap Child PID " << zpid << "...\n";
            int st = 0;
            waitpid(zpid, &st, 0);
            std::cout << "Zombie process reaped cleanly.\n";
            fs_util::logAction("Demonstrated and reaped zombie process");
        } else if (choice == 4) {
            std::cout << "\n--- Normal Termination vs. Orphan vs. Zombie ---\n"
                      << "1. Normal Termination: A process finishes execution voluntarily (via exit() or return\n"
                      << "   from main) or is terminated by a signal, releasing its resources.\n"
                      << "2. Orphan Process: A child process whose parent terminates BEFORE the child finishes.\n"
                      << "   The OS reparents the orphan to PID 1 (init/systemd), which adopts and reaps it.\n"
                      << "3. Zombie Process: A child process that has terminated, but its parent has not yet\n"
                      << "   collected its exit status via wait()/waitpid(). It keeps a PCB entry (state 'Z')\n"
                      << "   until reaped by the parent.\n";
        } else {
            break;
        }
    }
}

// ============================================================================
// Module 7: File Permissions Management
// ============================================================================
void printPermissionBreakdown(mode_t mode) {
    auto rwx = [&](int r, int w, int x) {
        std::string s;
        s += (mode & r) ? "r" : "-";
        s += (mode & w) ? "w" : "-";
        s += (mode & x) ? "x" : "-";
        return s;
    };
    std::cout << "Symbolic: Owner=" << rwx(S_IRUSR, S_IWUSR, S_IXUSR)
              << " | Group=" << rwx(S_IRGRP, S_IWGRP, S_IXGRP)
              << " | Others=" << rwx(S_IROTH, S_IWOTH, S_IXOTH) << "\n";
}

void moduleFilePermissions() {
    std::cout << "\n--- FILE PERMISSIONS MANAGEMENT ---\n";
    std::string rawFile = readLinePrompt("Enter file name (in working directory): ");
    std::string filePath;
    if (!fs_util::isSafeRelativeName(rawFile, filePath)) {
        std::cout << "Invalid file name! Must be inside the working directory.\n";
        return;
    }

    struct stat st{};
    if (stat(filePath.c_str(), &st) != 0) {
        std::cout << "Error: Cannot access '" << filePath << "': " << strerror(errno) << "\n";
        return;
    }

    mode_t currentPerm = st.st_mode & 0777;
    std::cout << "Current Permissions: " << std::oct << currentPerm << std::dec << "\n";
    printPermissionBreakdown(currentPerm);

    std::cout << "\nPermission Meaning (r=4, w=2, x=1):\n"
              << "  r (Read): View file contents (or list directory entries).\n"
              << "  w (Write): Modify/truncate file contents (or create/delete entries in directory).\n"
              << "  x (Execute): Run file as a program/script (or traverse/enter directory).\n"
              << "  Common presets: 755 (rwxr-xr-x), 644 (rw-r--r--), 700 (rwx------).\n";

    std::string modeStr = readLinePrompt("Enter new octal permissions (e.g., 755, 644, 700): ");
    if (modeStr.empty() || modeStr.size() > 4) {
        std::cout << "Invalid permission format.\n";
        return;
    }
    for (char c : modeStr) {
        if (c < '0' || c > '7') {
            std::cout << "Error: Octal digits must be between 0 and 7.\n";
            return;
        }
    }

    mode_t newMode = static_cast<mode_t>(std::strtol(modeStr.c_str(), nullptr, 8));
    if (chmod(filePath.c_str(), newMode) == 0) {
        stat(filePath.c_str(), &st);
        std::cout << "Permissions updated successfully!\n";
        std::cout << "New Permissions: " << std::oct << (st.st_mode & 0777) << std::dec << "\n";
        printPermissionBreakdown(st.st_mode & 0777);
        fs_util::logAction("Changed permissions of '" + filePath + "' to " + modeStr);
    } else {
        std::cout << "Error changing permissions: " << strerror(errno) << "\n";
    }
}

// ============================================================================
// Module 8: Advanced Features (Challenges + Integration Challenge)
// ============================================================================
void challengeSystemHealthReport() {
    std::string reportName = "system_health_report.txt";
    std::ofstream out(reportName);
    if (!out.is_open()) {
        std::cout << "Failed to create " << reportName << "\n";
        return;
    }
    out << "=== SYSTEM HEALTH REPORT ===\n";
    out << "Generated: " << fs_util::currentTimestamp() << "\n\n";
    out << "[CPU]\n" << fs_util::runCommandCapture("lscpu 2>/dev/null | head -n 12") << "\n";
    out << "[Memory]\n" << fs_util::runCommandCapture("free -h 2>/dev/null") << "\n";
    out << "[Disk]\n" << fs_util::runCommandCapture("df -h . 2>/dev/null") << "\n";
    out << "[Uptime]\n" << fs_util::runCommandCapture("uptime 2>/dev/null") << "\n";
    out.close();

    std::cout << "System health report saved to '" << reportName << "'.\n";
    fs_util::logAction("Generated System Health Report: " + reportName);
}

void challengeAutomaticBackup() {
    std::string rawSrc = readLinePrompt("Enter file name in working directory to back up: ");
    std::string srcPath;
    if (!fs_util::isSafeRelativeName(rawSrc, srcPath)) {
        std::cout << "Invalid file path!\n";
        return;
    }
    struct stat st{};
    if (stat(srcPath.c_str(), &st) != 0 || S_ISDIR(st.st_mode)) {
        std::cout << "Error: Regular file '" << srcPath << "' not found.\n";
        return;
    }

    std::string backupDir = "backups";
    mkdir(backupDir.c_str(), 0755);

    std::string baseName = srcPath;
    size_t slashPos = baseName.find_last_of('/');
    if (slashPos != std::string::npos) {
        baseName = baseName.substr(slashPos + 1);
    }
    std::string destPath = backupDir + "/" + baseName + ".bak";

    std::ifstream in(srcPath, std::ios::binary);
    std::ofstream out(destPath, std::ios::binary);
    if (!in || !out) {
        std::cout << "Error creating backup file.\n";
        return;
    }
    out << in.rdbuf();
    std::cout << "Backup created at '" << destPath << "'.\n";
    fs_util::logAction("Backed up '" + srcPath + "' -> '" + destPath + "'");
}

void runIntegrationChallenge() {
    std::cout << "\n=== INTEGRATION CHALLENGE: STUDENT FILE PROCESSING SYSTEM ===\n";

    // 1. Create directory StudentRecords
    const std::string dirName = "StudentRecords";
    if (mkdir(dirName.c_str(), 0755) == 0) {
        std::cout << "[1/8] Created directory '" << dirName << "'.\n";
    } else if (errno == EEXIST) {
        std::cout << "[1/8] Directory '" << dirName << "' already exists (reusing).\n";
    } else {
        std::cout << "[1/8] Failed to create '" << dirName << "': " << strerror(errno) << "\n";
        return;
    }

    // 2. Create file student.txt inside it
    const std::string studentFile = dirName + "/student.txt";
    {
        std::ofstream sf(studentFile);
        if (!sf.is_open()) {
            std::cout << "[2/8] Failed to create '" << studentFile << "'.\n";
            return;
        }
        sf << "ID: 101 | Name: Ayesha Khan | Program: BS CS | Status: Enrolled\n";
        std::cout << "[2/8] Created '" << studentFile << "' with sample student record.\n";
    }

    // 3. Set file permission to 644
    if (chmod(studentFile.c_str(), 0644) == 0) {
        std::cout << "[3/8] Set permissions of '" << studentFile << "' to 644.\n";
    } else {
        std::cout << "[3/8] Failed to set permissions: " << strerror(errno) << "\n";
    }

    // 4 & 5. fork() and exec() a separate program in the child
    std::cout << "[4/8] Forking child process...\n";
    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << "fork() failed: " << strerror(errno) << "\n";
        return;
    }
    if (pid == 0) {
        std::cout << "[5/8] Child (PID " << getpid() << ") calling execv() on ./worker...\n";
        std::cout.flush();
        char* const args[] = {
            const_cast<char*>("worker"),
            const_cast<char*>("StudentRecords/student.txt"),
            nullptr
        };
        execv("./worker", args);
        std::cerr << "execv() failed: " << strerror(errno) << "\n";
        _exit(127);
    }

    // 6. Parent waits using waitpid()
    std::cout << "[6/8] Parent (PID " << getpid() << ") waiting via waitpid() for Child PID "
              << pid << "...\n";
    int status = 0;
    pid_t waited = waitpid(pid, &status, 0);

    // 7. Display final process status
    if (waited > 0 && WIFEXITED(status)) {
        std::cout << "[7/8] Final Process Status: Child PID " << waited
                  << " exited normally with code " << WEXITSTATUS(status) << ".\n";
    } else {
        std::cout << "[7/8] Final Process Status: Child ended abnormally or waitpid error.\n";
    }

    // 8. Create a backup of student.txt
    mkdir("backups", 0755);
    const std::string backupFile = "backups/student.txt.bak";
    std::ifstream in(studentFile, std::ios::binary);
    std::ofstream out(backupFile, std::ios::binary);
    if (in && out) {
        out << in.rdbuf();
        std::cout << "[8/8] Created backup of student file at '" << backupFile << "'.\n";
    } else {
        std::cout << "[8/8] Failed to create backup file.\n";
    }

    std::cout << "Integration Challenge completed!\n";
    fs_util::logAction("Completed Integration Challenge (Student File Processing System)");
}

void moduleAdvancedFeatures() {
    while (true) {
        std::cout << "\n--- ADVANCED FEATURES ---\n"
                  << "1. System Health Report (Challenge 1)\n"
                  << "2. Automatic Backup (Challenge 2)\n"
                  << "3. View Execution Log\n"
                  << "4. Run Integration Challenge (Student File Processing System)\n"
                  << "5. Back to Main Menu\n";
        int choice = readIntInRange("Enter choice: ", 1, 5);

        if (choice == 1) {
            challengeSystemHealthReport();
        } else if (choice == 2) {
            challengeAutomaticBackup();
        } else if (choice == 3) {
            std::ifstream logIn("toolkit_execution.log");
            if (!logIn.is_open()) {
                std::cout << "No execution log recorded yet.\n";
            } else {
                std::cout << "\n--- EXECUTION LOG ---\n" << logIn.rdbuf();
            }
        } else if (choice == 4) {
            runIntegrationChallenge();
        } else {
            break;
        }
    }
}

// ============================================================================
// Main Menu Loop
// ============================================================================
int main() {
    fs_util::logAction("Application started (PID " + std::to_string(getpid()) + ")");

    while (true) {
        std::cout << "\n=====================================\n"
                  << "LINUX SYSTEM ADMINISTRATION TOOLKIT\n"
                  << "=====================================\n"
                  << "1. System Information\n"
                  << "2. Process Monitoring\n"
                  << "3. File and Directory Management\n"
                  << "4. Process Creation (fork)\n"
                  << "5. Process Execution (exec)\n"
                  << "6. Process Termination and Synchronization\n"
                  << "7. File Permissions Management\n"
                  << "8. Advanced Features\n"
                  << "9. Exit\n";

        int choice = readIntInRange("Enter your choice: ", 1, 9);

        switch (choice) {
            case 1: moduleSystemInformation(); break;
            case 2: moduleProcessMonitoring(); break;
            case 3: moduleFileManagement(); break;
            case 4: moduleForkProcesses(); break;
            case 5: moduleExecProcess(); break;
            case 6: moduleTerminationAndSync(); break;
            case 7: moduleFilePermissions(); break;
            case 8: moduleAdvancedFeatures(); break;
            case 9:
                fs_util::logAction("Application exited cleanly");
                std::cout << "Exiting Linux System Administration Toolkit. Goodbye!\n";
                return 0;
            default:
                std::cout << "Invalid choice. Please select an option from 1 to 9.\n";
                break;
        }
    }
}
