# Train Signal Simulator (C++)

A small C++17 simulator of trains running on a one-way line divided into
track blocks, protected by three-aspect signals (RED, YELLOW, GREEN). It
runs on Linux, reads its scenario from a config file, writes a CSV log of
every tick, and comes with unit tests plus Python and Perl scripts that
analyse the log and reproduce a fault.

This is a learning project. It is not real signalling software.

```
tick 3:	G[    ] G[    ] Y[    ] R[ T2 ] Y[    ] R[ T1 ] R[ !! ] G[    ] G[    ] G[    ]
	  - Sensor on block 6 failed
tick 4:	G[    ] G[    ] G[    ] Y[    ] R[ T2 ] R[ T1 ] R[ !! ] G[    ] G[    ] G[    ]
	  - T1 held at RED signal S6
```
Each cell is one block. The letter before it is the signal at the block's
entrance. `T1` is a train and `!!` is a block whose sensor has failed.

## How it works

- **Block**: a section of track. It knows which trains are really inside it,
  and separately what its occupancy sensor reports (CLEAR, OCCUPIED or FAULT).
- **Signal**: stands at the entrance of a block.
  RED if that block is not clear, YELLOW if it is clear but the next one is
  not, GREEN if both are clear.
- **Train**: moves forward one block per tick, stops at a RED signal and
  leaves the line after the last block.
- **Interlocking**: runs each tick. It applies scheduled sensor faults, sets
  all signals from the sensors, moves the trains front-first, then sets the
  signals again so the log matches the new positions.

The key design rule is **fail-safe**: only a sensor that positively reports
CLEAR counts as clear. A failed sensor reads FAULT, so its block is treated
as occupied and the signal in front of it shows RED.

The interlocking only sees sensor readings, never where trains really are.
A separate safety check (`Interlocking::safetyOk`) looks at the real positions
after every tick and counts any block that ever holds two trains.

## Requirements and the tests that cover them

| ID | Requirement | Test(s) |
|----|-------------|---------|
| R1 | A signal shows RED when the block it protects is not clear | `SignalRules.RedWhenProtectedBlockNotClear`, `Interlocking.SignalsBehindATrainShowRedYellowGreen` |
| R2 | A signal shows YELLOW when its block is clear but the next block is not | `SignalRules.YellowWhenNextClearButBlockAfterNot` |
| R3 | A signal shows GREEN when both blocks ahead are clear | `SignalRules.GreenWhenBothBlocksClear` |
| R4 | A train never passes a RED signal | `Interlocking.TrainStopsAtRedSignal`, `Interlocking.TrainNeverEntersABlockWhoseSignalWasRed` |
| R5 | A block never holds more than one train | `Interlocking.NeverTwoTrainsInOneBlock`, `example_fault_run` |
| R6 | A failed sensor is treated as occupied, so its signal shows RED | `Block.FailedSensorIsNeverTreatedAsClear`, `Interlocking.SensorFaultTurnsSignalRed` |
| R7 | A held train moves on once the sensor is repaired | `Interlocking.TrainHeldWhileSensorFailedAndProceedsAfterRepair` |
| R8 | Bad config files are rejected with the line number | `Config.*` tests |
| R9 | The same config always gives the same run, so faults can be reproduced | `Interlocking.SameSetupGivesSameRun`, `replay_fault_script` |

## Project layout

```
include/        class declarations (Block, Signal, Train, Interlocking, Config, CsvLogger)
src/            class code and main.cpp (the command line program)
tests/          GoogleTest unit tests
config/         example.cfg (normal running), fault_demo.cfg (sensor fault)
scripts/        replay_fault.py, summarize_log.pl
.github/        GitHub Actions job that builds and tests on Ubuntu
```

## Setup on Windows with WSL (Ubuntu)

1. **Install WSL.** Open PowerShell as Administrator and run:
   ```
   wsl --install -d Ubuntu
   ```
   Restart when asked, then open "Ubuntu" from the Start menu and create a
   Linux user name and password.

2. **Install the tools** in the Ubuntu window:
   ```
   sudo apt update
   sudo apt install -y build-essential cmake git python3 perl unzip libgtest-dev
   ```
   If `libgtest-dev` is missing, CMake downloads GoogleTest by itself the
   first time you configure.

3. **Copy the project into your Linux home folder** (builds are much faster
   there than under `/mnt/c`). Replace `YourName` with your Windows user name:
   ```
   cp /mnt/c/Users/YourName/Downloads/train-signal-sim.zip ~/
   cd ~
   unzip train-signal-sim.zip
   cd train-signal-sim
   ```

4. **Build:**
   ```
   cmake -S . -B build
   cmake --build build
   ```

5. **Run the tests:**
   ```
   ctest --test-dir build --output-on-failure
   ```
   You can also run the unit tests directly for coloured output:
   `./build/unit_tests`

6. **Run a scenario:**
   ```
   ./build/train_sim config/example.cfg --log example_run.csv
   ./build/train_sim config/fault_demo.cfg --log fault_run.csv
   ```
   Options: `--log <file>` (default `run_log.csv`), `--until <tick>` to stop
   early, `--quiet` to skip the track picture.

7. **Analyse the log:**
   ```
   python3 scripts/replay_fault.py --log fault_run.csv --config config/fault_demo.cfg
   perl scripts/summarize_log.pl fault_run.csv
   ```
   The Python script finds the first sensor fault, checks that the signal in
   front of it was RED, re-runs the simulator up to that tick and confirms the
   new log matches the original row for row.

8. **Optional:** install VS Code on Windows with the "WSL" extension, then
   run `code .` inside the project folder to edit it from Windows.

## Config file format

```
blocks 10          # number of blocks (required, at least 2)
ticks 25           # how many ticks to run (optional, default 20)
train T1 2         # train T1 starts in block 2
train T2 0
fault 6 3 8        # block 6's sensor fails at tick 3, repaired at tick 8
fault 4 5          # block 4's sensor fails at tick 5 and stays failed
```
`#` starts a comment. The run ends early once every train has left the line.

## CSV log format

One row per block per tick:
```
tick,block,train,sensor,signal
3,6,,FAULT,RED
```

## Putting it on GitHub

Create an empty repository on GitHub (no README), then in the project folder:
```
git init
git add .
git commit -m "Train signal simulator starter"
git branch -M main
git remote add origin https://github.com/<your-user>/train-signal-sim.git
git push -u origin main
```
The workflow in `.github/workflows/ci.yml` then builds and tests every push.

## Ideas to extend it

- Give trains different speeds, so YELLOW means "slow down" rather than "go".
- Add a second fault type, a sensor stuck on CLEAR, and think about why the
  interlocking cannot detect it from the sensor alone. How could it?
- Add a train log (one row per train per tick) and plot delays with pandas.
- Add a passing loop or a junction with points that the interlocking must lock.
- Add a `--seed` option that injects random faults, and use the replay script
  to reproduce any run from its log.
