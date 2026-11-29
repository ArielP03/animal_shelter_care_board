# Animal Shelter Care Board

An initial C++ console project for helping shelter volunteers track routine
animal care. The sample instructions are placeholders entered by staff; this
program does not give medical advice.

## Project description and goals

Shelter volunteers need a shared way to see the routine care recorded for each
animal, mark work as it is completed, and identify unfinished tasks. The goal
is to make daily handoffs clearer and reduce missed routine tasks by keeping
animal records and staff-entered instructions together. The application will
organize instructions supplied by shelter staff; it will not recommend
diagnoses, medication, or treatment.

## Planned features

1. Register an animal with a unique ID, name, species, and staff-entered care
   instructions.
2. Generate a daily checklist.
3. Mark a checklist task complete and show which care remains unfinished.
4. Search or filter animals by ID, name, or species.
5. Save and load animal records and task status between program runs.
6. Provide a GUI overview for volunteers to review animals and update tasks.


## Initial design

```text
CareBoard
  contains many AnimalRecord objects
      AnimalRecord
        contains one CarePlan (through unique_ptr<CarePlan>)
        contains staff-entered CareInstruction values
        owns the generated CareTask checklist

CarePlan (abstract)
  + generateDailyTasks(instructions) [pure virtual]
  DogCarePlan -> labels generated tasks "Dog care"
  CatCarePlan -> labels generated tasks "Cat care"

Console driver -> CareBoard -> AnimalRecord -> CarePlan
                              -> CareTask checklist
```

### Implemented in this checkpoint

- **CareBoard:** stores animals. Its public operations 
registerAnimal, generateDailyChecklists, markTaskComplete, printDailyChecklists, and printUnfinishedCare implement the starting application workflow. It enforces non-empty and unique IDs and verifies that a requested animal exists. 
- **AnimalRecords:** keeps care plan. From here its generated generateDailyChecklist and markTaskComplete update task to complete. 
- **CarePlan:** is an abstract base class. It's virtual generateDailyTasks function that is called through the base-class pointer held by AnimalRecord. 
- **DogCare and CatCare:** they are labels that generate their own tasks. 
- **CareTask:** stores a category, task name, staff-entered details, and 
completion status.
- **Qt GUI:** the main application window adds animals, generates checklists,
  displays tasks and completion status, and marks selected tasks complete
  through the existing `CareBoard` operations.

### Implementation notes

- **Application rules:** `CareBoard` and the domain classes enforce validation
  and care-task status rules. GUI handlers call these domain operations rather
  than reimplementing the rules.
- **File saving/loading:** `CareBoardFileStore` separately serializes and
  restores animal records, staff instructions, and task status.
- **Future GUI improvements:** enter custom staff instructions in the GUI,
  search/filter animals, and save/load records between runs.
- **Error handling:** reject missing animal IDs/names and duplicate IDs;
  report unknown animal IDs and invalid task indexes instead of silently
  ignoring requests. The starter throws standard exceptions for these
  invalid operations. A future GUI or file layer should catch errors at its
  boundary, show a clear message, and avoid saving partial/invalid data.
- Possible overload: `markTaskComplete(animalId, taskIndex)` and a future
  `markTaskComplete(animalId, taskName)` would support selection by either
  index or task name. Not implemented.
- Possible template: a future lookup helper could search either
  `std::vector<AnimalRecord>` or `std::list<AnimalRecord>`. This is a
  provisional idea and is not implemented.

## Build and run

**Operating system:** macOS or Windows
**Compiler:** Apple Clang from Xcode Command Line Tools (`c++`)  or VS Community
**C++ standard:** C++20 
**Dependencies:** C++ standard library and Qt 6 Widgets.

### Visual Studio Community on Windows

Install the **Desktop development with C++** workload, then open the repository
folder in Visual Studio. Visual Studio will detect `CMakeLists.txt` and
`CMakePresets.json`. Install Qt 6 for your compiler, select the `windows-debug` preset, and build
the `animal_shelter_care_board` target. The executable will be created under
`out/build/windows-debug/`.

The same build can be performed from a Developer PowerShell for Visual Studio:

```powershell
cmake --preset windows-debug
cmake --build --preset windows-debug
.\out\build\windows-debug\animal_shelter_care_board.exe
```

### Qt GUI build and run

The Qt interface is implemented in `src/main.cpp` and uses the existing
`CareBoard` classes. On macOS with Homebrew, install CMake and Qt 6:

```sh
brew install cmake
brew install qt@6
```

Then configure the project from the repository root:

```sh
export PATH="/opt/homebrew/bin:$PATH"
cmake -S . -B build -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt@6
cmake --build build --target animal_shelter_care_board
./build/animal_shelter_care_board
```

On Intel Macs, the Qt prefix is usually `/usr/local/opt/qt@6` instead of
`/opt/homebrew/opt/qt@6`.

The `build/` directory and executable are generated locally and should not be
committed.

### Windows with Visual Studio Community

The Windows GUI was tested with Qt Widgets 6.8.3 using the
MSVC 2022 64-bit Qt package.

1. Install Visual Studio Community with the **Desktop development with C++**
   workload.
2. Install Qt 6.8.3 and select **MSVC 2022 64-bit**.
3. In Visual Studio, choose **File > Open > Folder** and open the repository
   folder containing `CMakeLists.txt`.
4. Create `CMakeUserPresets.json` beside `CMakePresets.json` with:

```json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "windows-qt-local",
      "displayName": "Windows Qt Local",
      "inherits": "windows-debug",
      "cacheVariables": {
        "CMAKE_PREFIX_PATH": "C:/Qt/6.8.3/msvc2022_64"
      }
    }
  ],
  "buildPresets": [
    {
      "name": "windows-qt-local",
      "configurePreset": "windows-qt-local"
    }
  ]
}
```

If Qt is installed elsewhere, change `CMAKE_PREFIX_PATH` to match.

5. Ensure `.gitignore` contains this line:

```gitignore
/CMakeUserPresets.json
```

6. Select **Windows Qt Local** in Visual Studio's configuration dropdown.
   Wait for CMake configuration to finish.
7. Build the `animal_shelter_care_board` target.
8. Select `animal_shelter_care_board.exe` as the startup target and run it.

#### Qt DLLs during local development

If Windows reports that `Qt6Widgetsd.dll` cannot be found, add this folder
to your Windows user `Path`:

```text
C:\Qt\6.8.3\msvc2022_64\bin
```

Close and reopen Visual Studio after changing `Path`.

The Qt installation, user `Path`, and `CMakeUserPresets.json` are local
settings. Each Windows computer needs its own setup.

Do not commit generated build folders, executables, or Qt DLLs.

## COP 3003 implementation evidence

### Team and scope

- Team members: **Ariel and Aaron** (GitHub contribution history shows both accounts).
- Named user: shelter volunteers.
- Three useful application tasks:
  1. Register animals.
  2. Generate and review daily care checklists.
  3. Mark tasks complete and review unfinished care.
- Save/load is persistence support and is not counted as one of the three tasks.

### Object lifetime

`CareBoard` owns animals through `std::vector<AnimalRecord>`. `AnimalRecord` owns
its care plan through `std::unique_ptr<CarePlan>`. Each derived care plan is
destroyed automatically when the containing `AnimalRecord` is destroyed or when
the animal is removed by the board's lifetime. Task and instruction vectors
destroy their contents automatically. These compiler-generated lifetime rules
require no custom destructor cleanup.

### Polymorphism, overload, and template

- `CarePlan` is abstract; `DogCarePlan` and `CatCarePlan` implement `generateDailyTasks`
  with `override`.
- `CareBoard::markTaskComplete` is overloaded by task index and by task name.
  The GUI uses the task-name overload.
- [find_by.h](/Users/ario/Project/animal_shelter_care_board/include/find_by.h)
  provides a useful `findBy` template. It is used with `AnimalRecord` and
  `CareTask` objects in [care_board.cpp](/Users/ario/Project/animal_shelter_care_board/src/care_board.cpp).

### Persistence and errors

[care_board_file_store.cpp](/Users/ario/Project/animal_shelter_care_board/src/care_board_file_store.cpp)
contains saving/loading and file parsing separately from the GUI and application
rules. Loading validates the entire file into a temporary board before replacing
the current board, so a failed load preserves valid current data. Invalid input,
unknown animals/tasks, duplicate IDs, and file failures raise exceptions caught
at GUI boundaries and shown through Qt message boxes.

### Development environment

- Operating system: macOS and Windows.
- IDE: Visual Studio Code/Visual Studio.
- Compiler: Apple Clang on macOS or MSVC 2022 on Windows.
- C++ standard: C++20.
- Framework: Qt 6 Widgets.
- Build system: CMake 3.20+.
- Build/test result: `cmake --build build --target animal_shelter_care_board`
  completes successfully in the project environment.

Attach the required debugger screenshot to the final submission outside the
repository if the course form requires it. The screenshot should show:
1. the incorrect state or failing operation,
2. the inspected variable/state in the debugger,
3. the code correction,
4. the repeated successful result.

### Git and collaboration evidence

Technical contributions are identifiable through the GitHub commit history.
Each team member should use their own account, ensure repository access for the
instructor, TA, and assigned reviewers, and retain confirmations of individual
contributions for the final submission.

### Individual review evidence

The following items are submission artifacts and must be completed by the team:

- a 3--4 minute code explanation recorded for each team member with an outside-team reviewer,
- a distinct small change committed by each member,
- two technical reviews completed by each member,
- written responses to received technical feedback,
- confidential self/team evaluations.

### AI-use disclosure

Copilot SDK in VS Code was used as an AI coding assistant for repository review,
implementation, documentation, and build troubleshooting. As required by the
course syllabus, team members must independently verify and explain all code
and disclose this use in their individual submission materials.
