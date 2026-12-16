#include <Windows.h>
#include <conio.h>
#include <iostream>
#include <processthreadsapi.h>
#include <string>

using namespace std;

struct ProcInfo {
  int id;
  DWORD procID;
  HANDLE hProcess;
  HANDLE hThread;
  DWORD priority;
  double time;
  bool suspended;
  bool finished;
  int place;
};

ProcInfo processes[5];
int processesCount = 0;

double first = 0;
double last = 0;

DWORD raceStart = 0;

bool CreateProcesses(int count, double first, double last) {
  for (int i = 0; i < count; i++) {
    STARTUPINFOA si = {0};
    PROCESS_INFORMATION pi;
    si.cb = sizeof(STARTUPINFOA);

    string args = "process.exe " + to_string(first) + " " + to_string(last);

    char cmdLine[256];
    strcpy_s(cmdLine, sizeof(cmdLine), args.c_str());

    if (!CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE,
                        NULL, NULL, &si, &pi)) {
      cout << "\nCreateProcess error: " << GetLastError();

      for (int j = 0; j < i; j++) {
        TerminateProcess(processes[j].hProcess, 1);
        CloseHandle(processes[j].hThread);
        CloseHandle(processes[j].hProcess);
      }

      return false;
    }
    if (SuspendThread(pi.hThread) == -1) {
      cout << "\nSuspendThread error: " << GetLastError();

      TerminateProcess(pi.hProcess, 1);
      CloseHandle(pi.hThread);
      CloseHandle(pi.hProcess);

      return false;
    }

    if (!SetProcessAffinityMask(pi.hProcess, 1)) {
      cout << "\nSetProcessAffinityMask error: " << GetLastError();
    }

    processes[i].suspended = true;
    processes[i].finished = false;
    processes[i].place = 0;

    processes[i].id = i + 1;
    processes[i].hProcess = pi.hProcess;
    processes[i].hThread = pi.hThread;
    processes[i].procID = pi.dwProcessId;
    processes[i].priority = GetPriorityClass(pi.hProcess);
    processes[i].time = 0;
  }

  return true;
}

void SetPriority(int id) {
  DWORD priorities[] = {IDLE_PRIORITY_CLASS, BELOW_NORMAL_PRIORITY_CLASS,
                        NORMAL_PRIORITY_CLASS, ABOVE_NORMAL_PRIORITY_CLASS,
                        HIGH_PRIORITY_CLASS};

  cout << "\nif you want to terminate process enter 'D'";
  if (_getch() == 'd'){
      TerminateProcess(processes[id].hProcess, 1);
      return;
  }

  cout << "\nChoose priority for process " << id + 1 << ":\n"
       << "1. IDLE\n"
       << "2. BELOW_NORMAL\n"
       << "3. NORMAL\n"
       << "4. ABOVE_NORMAL\n"
       << "5. HIGH\n";

  int choice;
  cin >> choice;

  if (choice < 1 || choice > 5) {
    cout << "\nInvalid priority";
    return;
  }

  if (SetPriorityClass(processes[id].hProcess, priorities[choice - 1])) {
    processes[id].priority = priorities[choice - 1];
    cout << "\nPriority changed";
  } else {
    cout << "\nSetPriorityClass error: " << GetLastError();
  }
}

string PriorityName(DWORD priority) {
  switch (priority) {
  case IDLE_PRIORITY_CLASS:
    return "IDLE";
  case BELOW_NORMAL_PRIORITY_CLASS:
    return "BELOW_NORMAL";
  case NORMAL_PRIORITY_CLASS:
    return "NORMAL";
  case ABOVE_NORMAL_PRIORITY_CLASS:
    return "ABOVE_NORMAL";
  case HIGH_PRIORITY_CLASS:
    return "HIGH";
  }

  return "UNKNOWN";
}

void ShowProcesses() {
  system("cls");

  cout << "Process\tPID\tState\t\tPriority\tTime\n";

  for (int i = 0; i < processesCount; i++) {
    cout << i + 1 << "\t" << processes[i].procID << "\t";

    if (processes[i].finished)
      cout << "Finished\t";
    else if (processes[i].suspended)
      cout << "Suspended\t";
    else
      cout << "Running\t\t";

    cout << PriorityName(GetPriorityClass(processes[i].hProcess)) << "\t\t";

    if (processes[i].finished)
      cout << processes[i].time;
    else
      cout << (GetTickCount() - raceStart) / 1000.0;

    cout << "\n";
  }
}

bool StartRace() {
  raceStart = GetTickCount();

  for (int i = 0; i < processesCount; i++) {
    if (ResumeThread(processes[i].hThread) == -1) {
      cout << "\nResumeThread error: " << GetLastError();
      return false;
    }

    processes[i].suspended = false;
  }

  int finishedCount = 0;

  while (finishedCount < processesCount) {
    HANDLE handles[5];
    int indexes[5];
    int count = 0;

    for (int i = 0; i < processesCount; i++) {
      if (!processes[i].finished) {
        handles[count] = processes[i].hProcess;
        indexes[count] = i;
        count++;
      }
    }

    DWORD wait = WaitForMultipleObjects(count, handles, FALSE, 100);

    if (wait == WAIT_FAILED) {
      cout << "\nWaitForMultipleObjects error: " << GetLastError();
      return false;
    }

    if (wait < count) {
      int i = indexes[wait];
      processes[i].finished = true;
      processes[i].time = (GetTickCount() - raceStart) / 1000.0;
      processes[i].place = ++finishedCount;
    }

    ShowProcesses();

    cout << "\nEnter process number to change priority";

    if (_kbhit()) {
      int input = _getch();

      if (input >= '1' && input <= '0' + processesCount) {
        int id = input - '1';

        if (processes[id].finished) {
          cout << "\nProcess already finished";
          Sleep(1000);
        } else {
          SetPriority(id);
        }
      }
    }
  }

  return true;
}

int main() {
  int input;
  system("cls");
  // 1
  while (true) {
    cout << "Enter first and last number: ";
    cin >> first >> last;

    cout << "Step 1. Set number of race members";
    cout << "Enter number (2-5): ";
    cin >> input;

    if (input < 2 || input > 5) {
      cout << "\nInvalid input\n";
      continue;
    }

    processesCount = input;
    break;
  }
  system("cls");

  // 2
  if (!CreateProcesses(processesCount, first, last))
    return 1;

  // 3
  while (true) {
    system("cls");

    cout << "Choose process:\n";

    for (int i = 0; i < processesCount; i++) {
      cout << "Process " << i + 1 << "; PID: " << processes[i].procID
           << "; Priority: "
           << PriorityName(GetPriorityClass(processes[i].hProcess)) << "\n";
    }

    cout << "\nEnter process number to change priority";
    cout << "\nPress '9' to continue\n";

    int input = _getch();

    if (input == '9')
      break;

    if (input < '1' || input > '5' || input - '1' >= processesCount) {
      cout << "\nInvalid process!";
      Sleep(1000);
      continue;
    }

    SetPriority(input - '1');
  }

  // 4
  if (!StartRace()) {
    for (int i = 0; i < processesCount; i++) {
      TerminateProcess(processes[i].hProcess, 1);
      CloseHandle(processes[i].hThread);
      CloseHandle(processes[i].hProcess);
    }
    return 1;
  }

  system("cls");
  cout << "Race results:\n\n";
  cout << "Place\tProcess\tPID\tPriority\tTime\n";

  for (int place = 1; place <= processesCount; place++) {
    for (int i = 0; i < processesCount; i++) {
      if (processes[i].place == place) {
        cout << place << "\t" << i + 1 << "\t" << processes[i].procID << "\t"
             << PriorityName(GetPriorityClass(processes[i].hProcess)) << "\t\t"
             << processes[i].time << "\n";
      }
    }
  }

  for (int i = 0; i < processesCount; i++) {
    CloseHandle(processes[i].hThread);
    CloseHandle(processes[i].hProcess);
  }

  return 0;
}
