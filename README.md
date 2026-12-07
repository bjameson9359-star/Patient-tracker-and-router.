# NurseRoute

A command-line hospital simulation using a chained authentication hash table, a location binary search tree, a patient priority queue, a weighted graph with Dijkstra routing, and undo/redo stacks. The C++ backend does not depend on the CLI and can be adapted for a future GUI.

## Windows setup

Install a MinGW-w64 C++17 compiler and put `g++` on PATH. From Command Prompt or PowerShell in this folder, run:

```text
.\build-windows.bat
.\run-windows.bat
```

If `NURSEROUTE_PEPPER` is not set, the program securely prompts for it at startup; enter the same private secret of at least 16 characters every time. You can also set it in PowerShell with `$env:NURSEROUTE_PEPPER = 'your-private-secret'`, or in Command Prompt with `set "NURSEROUTE_PEPPER=your-private-secret"`. Generate the secret independently, keep it private, and do not commit it to Git. Passwords are processed with PBKDF2-HMAC-SHA256 (210,000 iterations), a random per-user salt, and the pepper. Windows uses BCrypt. Accounts persist in `nurse_route_accounts.dat` in the current directory; the file stores only salted password hashes and lockout metadata, never plaintext passwords. Set `NURSEROUTE_AUTH_FILE` to choose another store path. Keep both the store and pepper private: losing or changing the pepper makes stored accounts unusable. Hospital state remains in memory only. No real patient information should be used.

Register a user, then log in. Create locations (name them room, hallway, elevator, etc.), connect them with nonnegative travel costs, add patients, set the nurse's location, request assistance, and navigate. Connections are bidirectional and must be explicitly created, including between floors. The highest urgency wins; waiting time then lowest patient ID break ties. Marking a patient assisted from navigation moves the nurse to that room. Patient edits can change urgency and waiting time; advancing time affects waiting patients. Undo and redo apply only to hospital state, never authentication.

Accounts lock after three failed logins, and credentials and lockouts persist across restarts. The backend exposes `unlockUser` for a trusted future administrator interface; the CLI intentionally does not expose an unauthenticated unlock. All logged-in users share the same in-memory hospital session.

## Linux build and checks

Requires g++ and OpenSSL development headers/libraries.

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -o NurseRoute main.cpp HospitalSystem.cpp AuthenticationSystem.cpp -lcrypto
g++ -std=c++17 -Wall -Wextra -Wpedantic -o tests tests.cpp HospitalSystem.cpp AuthenticationSystem.cpp -lcrypto
./tests
NURSEROUTE_PEPPER='replace-with-private-secret' ./NurseRoute
```

If `NURSEROUTE_PEPPER` is unset on Linux, the program prompts for the same secret at startup. The build uses compiler warnings as lightweight lint/type checks; C++ compilation performs static type checking. The simulation has no storage, user roles, timed lockout, graphical interface, or production-grade patient-data protections.

## Still to add or improve

The CLI has basic patient requests, wait-time advancement, map listing, and route calculation. These areas still need more complete, easy-to-use features:

- Make requesting assistance and advancing a patient's wait time clearer and easier to manage.
- Add a visual hospital map and display the nurse's route on it during navigation.
- Provide a viewable, standardized location-naming guide (for example: station, hallway, elevator, and room) so users can enter and recognize locations consistently.
