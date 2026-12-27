# Linux System Administration and Process Management Toolkit

OS Lab Major Assignment
**Sudais Kamran** | Roll No: 16024

A menu-driven C++17 program for Ubuntu Linux that demonstrates system monitoring, file management, permissions, and process control with `fork()`, `execv()`, `wait()` and `waitpid()`.

## Files

| File | Purpose |
|---|---|
| `main.cpp` | The toolkit (all eight modules) |
| `worker.cpp` | Small program launched by the toolkit to demonstrate `execv()` |
| `OS_Project_Report.docx` | Project report |

## Build and run

```bash
g++ -Wall -Wextra -std=c++17 -o toolkit main.cpp
g++ -Wall -Wextra -std=c++17 -o worker worker.cpp
./toolkit
```

Keep `toolkit` and `worker` in the same folder. Option 5 and the Integration Challenge (Option 8, then 4) run `./worker`.

## Menu

1. System Information
2. Process Monitoring
3. File and Directory Management
4. Process Creation (`fork`)
5. Process Execution (`exec`)
6. Process Termination and Synchronization
7. File Permissions Management
8. Advanced Features: health report, backup, log viewer, Integration Challenge
9. Exit
