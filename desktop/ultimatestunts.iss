; Installer for Windows, made with Inno Setup 6.3 or newer (https://jrsoftware.org/isinfo.php).
; The workflow "Windows installer" does this for every build. By hand:
;
;   ISCC /DVersion=0.8.0 /DPackage=C:\path\to\ultimatestunts-windows desktop\ultimatestunts.iss
;
; Package is the folder that "cmake --install" and tools/copydlls.sh have made. The installer
; is written to the current folder, or to the one after /O.
; This file is UTF-8 with a byte order mark; Inno Setup needs that for the translations.

#ifndef Version
  #error Give the version with /DVersion=...
#endif
#ifndef Package
  #error Give the folder with the programs with /DPackage=...
#endif

; Windows only knows numbers: 1.0.0 for 1.0.0-rc1
#define VersionNumbers Copy(Version, 1, Pos("-", Version + "-") - 1)

[Setup]
; Never change the AppId: with it, a new version finds and replaces the old one
AppId={{6F0B7B52-3C1E-4B0E-9E0D-5A7C2D41F8A6}
AppName=Ultimate Stunts
AppVersion={#Version}
AppVerName=Ultimate Stunts {#Version}
AppPublisher=Ultimate Stunts developers
AppPublisherURL=https://redpanther.github.io/ultimate_stunts/
AppSupportURL=https://github.com/redPanther/ultimate_stunts/issues
AppUpdatesURL=https://github.com/redPanther/ultimate_stunts/releases
VersionInfoVersion={#VersionNumbers}

; For all users, or without administrator rights for the current user only
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
DefaultDirName={autopf}\Ultimate Stunts
DefaultGroupName=Ultimate Stunts
DisableProgramGroupPage=yes

ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0

OutputDir=.
OutputBaseFilename=UltimateStunts-windows-x64-setup
SetupIconFile=ultimatestunts.ico
UninstallDisplayIcon={app}\ustunts.exe
WizardStyle=modern
Compression=lzma2/max
SolidCompression=yes

[Languages]
; The languages of the game
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"
Name: "hu"; MessagesFile: "compiler:Languages\Hungarian.isl"
Name: "nl"; MessagesFile: "compiler:Languages\Dutch.isl"
Name: "pt_BR"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[CustomMessages]
; Like in ultimatestunts-trackedit.desktop.in
TrackEditor=Ultimate Stunts Track Editor
de.TrackEditor=Ultimate Stunts Streckeneditor
fr.TrackEditor=Ultimate Stunts Éditeur de circuits
hu.TrackEditor=Ultimate Stunts Pályaszerkesztő
nl.TrackEditor=Ultimate Stunts Circuiteditor
pt_BR.TrackEditor=Ultimate Stunts Editor de pistas

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#Package}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Ultimate Stunts"; Filename: "{app}\ustunts.exe"; WorkingDir: "{app}"
Name: "{group}\{cm:TrackEditor}"; Filename: "{app}\ustuntstrackedit.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\Ultimate Stunts"; Filename: "{app}\ustunts.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\ustunts.exe"; Description: "{cm:LaunchProgram,Ultimate Stunts}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

; Settings and results in %APPDATA%\.ultimatestunts are kept when the game is uninstalled.
