#if VER < EncodeVer(6,6,0) || VER >= EncodeVer(7,0,0)
  #error Eargasm requires Inno Setup 6.6 or later in the 6.x series
#endif

#define Payload "Eargasm-windows-x86_64"
#define Player "{app}\" + Payload + "\Eargasm.exe"

[Setup]
AppId=bloodylab.Eargasm
AppName=Eargasm
AppVersion={#PackageVersion}
AppPublisher=BloodyLab
AppPublisherURL=https://github.com/bloodylab/eargasm
AppUpdatesURL=https://github.com/bloodylab/eargasm/releases
VersionInfoVersion={#PackageVersion}.0
VersionInfoDescription=Eargasm music player setup
SetupIconFile=Eargasm.ico
WizardStyle=modern dynamic windows11
WizardImageFile=WindowsWizard.png
WizardSmallImageFile=Eargasm.png
DisableWelcomePage=no
DisableReadyPage=no
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
DefaultDirName={localappdata}\Programs\Eargasm
DisableProgramGroupPage=yes
UninstallFilesDir={app}
UninstallDisplayIcon={#Player}
RestartApplications=no
OutputDir=..\dist
OutputBaseFilename={#Payload}-setup
Compression=lzma2
SolidCompression=yes

[Messages]
WelcomeLabel1=Welcome to Eargasm
WelcomeLabel2=Play your music, tune your sound and enjoy live visuals.%n%nSetup will install Eargasm {#PackageVersion} for your Windows account. Your music stays where it is.
FinishedHeadingLabel=Eargasm is ready
FinishedLabel=Open Eargasm and drag in a music folder to start listening. You can also try the included demo tracks.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
; Only the portable package is swapped by the updater. Keep the uninstall log outside it.
Source: "..\dist\{#Payload}\*"; DestDir: "{app}\{#Payload}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{userprograms}\Eargasm"; Filename: "{#Player}"; WorkingDir: "{app}\{#Payload}"; Comment: "Eargasm music player"
Name: "{userdesktop}\Eargasm"; Filename: "{#Player}"; WorkingDir: "{app}\{#Payload}"; Tasks: desktopicon

[Run]
Filename: "{#Player}"; WorkingDir: "{app}\{#Payload}"; Description: "{cm:LaunchProgram,Eargasm}"; Flags: nowait postinstall skipifsilent
