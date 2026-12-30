; Makes CampaignForge-Setup.exe with Inno Setup 6.
; First, in the project folder (Qt terminal):
;   cmake -S . -B build/release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/<version>/mingw_64
;   cmake --build build/release
;   cmake --install build/release --prefix build/dist
; Then: ISCC installer\campaignforge.iss   (result in build\installer)

[Setup]
AppName=CampaignForge
AppVersion=1.1.0
DefaultDirName={autopf}\CampaignForge
DefaultGroupName=CampaignForge
; Install for the current user only: the program saves next to its .exe
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\build\installer
OutputBaseFilename=CampaignForge-Setup
UninstallDisplayIcon={app}\bin\dnd.exe

[Tasks]
Name: desktopicon; Description: "Create a desktop shortcut"

[Files]
Source: "..\build\dist\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
Source: "..\saves\templates\*.cforge"; DestDir: "{app}\bin\saves\templates"
Source: "..\assets\maps\*"; DestDir: "{app}\bin\assets\maps"; Flags: ignoreversion
; An update keeps the heroes that the players changed
Source: "..\saves\characters\*.cfchar"; DestDir: "{app}\bin\saves\characters"; Excludes: "test_*"; Flags: onlyifdoesntexist

[Icons]
Name: "{group}\CampaignForge"; Filename: "{app}\bin\dnd.exe"
Name: "{autodesktop}\CampaignForge"; Filename: "{app}\bin\dnd.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\bin\dnd.exe"; Description: "Start CampaignForge"; Flags: nowait postinstall skipifsilent
