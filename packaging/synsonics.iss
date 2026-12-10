; SYNSONICS - Windows installer (Inno Setup)
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
[Setup]
AppName=SYNSONICS
AppVersion={#AppVersion}
AppPublisher=Transistor Labs
AppPublisherURL=https://ticcoross.gumroad.com/
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputBaseFilename=SYNSONICS-{#AppVersion}-Windows-Installer
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
Uninstallable=yes
UninstallDisplayName=SYNSONICS {#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "..\build\SYNSONICS_artefacts\Release\VST3\SYNSONICS.vst3\*"; DestDir: "{commoncf64}\VST3\SYNSONICS.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
