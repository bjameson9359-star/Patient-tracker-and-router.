# NurseRoute GUI (Windows)

NurseRoute is an educational hospital-management and navigation simulation. This version adds a native Windows GUI while preserving the corrected backend data structures and algorithms.

## Build
Install a MinGW-w64 C++17 compiler and ensure `g++` is on PATH. From Command Prompt in this folder:

    build-windows.bat

The GUI uses Windows APIs already present on Windows: Win32, GDI+, Common Dialogs, and BCrypt. No Qt installation is required.

Before running, set the same private pepper each time (minimum 16 characters):

    set NURSEROUTE_PEPPER=replace-with-a-private-secret
    run-windows.bat

For PowerShell make sure to do 
    
    .\build-windows.bat
    $env:NURSEROUTE_PEPPER = "choose-a-private-secret-at-least-16-characters"
    .\run-windows.bat

Optionally set `NURSEROUTE_AUTH_FILE` to choose the authentication database path. Never commit the pepper or account database.

## GUI
After registration/login, the main window provides location, patient, connection, route, undo/redo, background-image, floor, and nurse controls. Click a location to select it. Drag a location to move it; the release calls `HospitalSystem::editLocation`, so the move is undoable. The map is resizable and maps backend coordinates to screen coordinates rather than replacing them with pixels.

Background images are per-floor and visual only. PNG, JPG/JPEG, and BMP are loaded through GDI+ and never create nodes, connections, coordinates, weights, patients, or routes.

`Find Route` calls the existing `HospitalSystem::route()` method. The returned `Route.path` is drawn as a thick blue directional arrow chain between each consecutive graph node. Cross-floor portions are shown on their corresponding floors; switch floors to inspect each segment.

The backend remains authoritative for patients, graph data, nurse location, priority, undo/redo, and routing. Authentication remains separate from undo/redo.

## Tests
Run:

    build-tests-windows.bat

This builds and runs the corrected non-GUI backend tests independently of the GUI.

## Git
Generated executables, object/debug files, authentication databases, temporary files, and build folders are ignored. Do not commit real patient data or real pepper values.
