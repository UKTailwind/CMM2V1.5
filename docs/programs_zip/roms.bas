' roms.bas: fetches the files that some of the emulators need and that
' cannot come in the programs zip: ROMs and game data that are still
' copyright. It runs on the Colour Maximite 2 and on the PicoMite, with
' curl, unzip and tar from the same zip, and needs WiFi (OPTION WIFI).
'    RUN "roms.bas"
' The files and their sources are those of the App User Guide.
Option Explicit
Option Default None

Const SETS = 8
Dim String root, home, tmp, cfg, k, title(SETS), note(SETS), lasturl
Dim String kind, target, url, member
Dim Integer cmm2, i, s, bytes, missing(SETS), here(SETS), bad, got

cmm2 = (Left$(MM.Device$, 15) = "Colour Maximite")
root = Choice(cmm2, "A:/", "B:/")
home = root
tmp = root + "roms.tmp"
cfg = root + "roms.cfg"

title(1) = "Dragon 32 and Dragon 64"
note(1) = "BASIC and DragonDOS ROMs (Dragon Data, Microsoft)"
title(2) = "Acorn Atom"
note(2) = "BASIC, operating system and AtomDOS ROMs (Acorn)"
title(3) = "Acorn Electron"
note(3) = "Operating system, BASIC and disc ROMs (Acorn, ACP)"
title(4) = "TRS-80"
note(4) = "Model I and III ROMs (Tandy), LDOS and LS-DOS disks (free)"
title(5) = "Hexen"
note(5) = "The game data of its 4-level demo (Raven Software)"
title(6) = "MSX"
note(6) = "MSX and MSX2 BIOS, BASIC and disk ROMs (Microsoft, ASCII, Philips)"
title(7) = "Atari 8-bit"
note(7) = "Operating system and BASIC ROMs (Atari), used in place of Altirra's"
title(8) = "Sinclair ZX81 and ZX80"
note(8) = "ZX81 and ZX80 ROMs (Sinclair), and the Big Bang ROM's faster BASIC"

Print
Print "Files for the emulators"
Print "-----------------------"
Drive Left$(root, 2)
CheckReady
If Not cmm2 Then GitFiles
Print "These files are not ours to give. The ROMs are still copyright, and their"
Print "owners are named below. This program fetches copies from other people's"
Print "web sites, the ones the App User Guide names. Use it only if you may have"
Print "them where you live, as the owner of such a machine may, and at your own"
Print "risk."
Print
Input "Type YES to go on: ", k
If UCase$(k) <> "YES" Then End

Do
  Print
  CountMissing
  For s = 1 To SETS
    If here(s) Then
      Print Str$(s) + "  " + title(s);
      Print Choice(missing(s), "  (" + Str$(missing(s)) + " to fetch)", "  (there)")
      Print "   " + note(s)
    EndIf
  Next s
  Print "A  All of them"
  Print "Q  Quit"
  Input "Which? ", k
  k = UCase$(Left$(k + " ", 1))
  If k = "Q" Then Exit Do
  got = 0 : bad = 0
  For s = 1 To SETS
    If here(s) And (k = "A" Or k = Str$(s)) Then Fetch s
  Next s
  Print Str$(got) + " fetched, " + Str$(bad) + " not."
Loop
End

' WiFi, the programs it uses, and the clock: a web site's certificate is good
' only between two dates
Sub CheckReady
  Local String ip, p
  On Error Skip
  ip = MM.Info$(IP ADDRESS)
  On Error Clear
  If ip = "" Or ip = "0.0.0.0" Then
    Print "It needs WiFi: set OPTION WIFI first, and wait for it to join."
    End
  EndIf
  For i = 1 To 4
    p = root + Field$("curl/curl.app,curl/cacert.pem,zip/unzip.app,zip/tar.app", i, ",")
    If Not MM.Info(Exists File p) Then
      Print p + " is missing: copy its folder from the programs zip."
      End
    EndIf
  Next i
  If Val(Right$(Date$, 4)) < 2026 Then
    Print "Setting the clock..."
    On Error Skip
    WEB NTP
    On Error Clear
    If Val(Right$(Date$, 4)) < 2026 Then
      Print "The clock is wrong and could not be set. Set DATE$ and TIME$ first."
      End
    EndIf
  EndIf
End Sub

' The PicoMite's GIT command looks for its certificates on the A: drive only
Sub GitFiles
  If MM.Info(Exists File "A:/git/cacert.pem") Then Exit Sub
  If Not MM.Info(Exists File "B:/git/cacert.pem") Then Exit Sub
  Print "Copying the GIT command's files to A:/git"
  Print
  MakeFolder "A:/git"
  Copy "B:/git/git.mod" To "A:/git/git.mod"
  Copy "B:/git/cacert.pem" To "A:/git/cacert.pem"
End Sub

' The next file of the list below. There are no more when s is 0
Sub NextFile
  Read s, kind, target, bytes, member, url
End Sub

' A file that is there is never fetched again, whatever its size: an emulator
' writes on its disks, and the owner's work is on them
Function There(f As String) As Integer
  There = 0
  If MM.Info(Exists File f) Then There = (MM.Info(FileSize f) > 0)
  If There Or Right$(f, 5) <> "rom.h" Then Exit Function
  ' The ZX81's emulator takes a ROM under two more names: zx81rom.h is also
  ' zx81rom.h.txt, as some browsers save it, and zx81.rom, the plain ROM
  There = MM.Info(Exists File f + ".txt")
  If Not There Then There = MM.Info(Exists File Left$(f, Len(f) - 5) + ".rom")
End Function

' How many of each set are to come. An emulator whose folder is not on the card
' is left out: the PicoMite has no Atari, and not everybody copies them all
Sub CountMissing
  For i = 1 To SETS
    missing(i) = 0
    here(i) = 0
  Next i
  Restore filelist
  Do
    NextFile
    If s = 0 Then Exit Do
    If MM.Info(Exists Dir home + Field$(target, 1, "/")) Then here(s) = 1
    If Not There(home + target) Then Inc missing(s)
  Loop
End Sub

Sub Fetch which As Integer
  Local String folder
  Local Integer before = got
  Local Integer keep = s, want = which    ' (which is s itself, and NextFile changes it)
  lasturl = ""
  Restore filelist
  Do
    NextFile
    If s = 0 Then Exit Do
    If s = want And Not There(home + target) Then
      Print target + " ";
      folder = home + Left$(target, Len(target) - Len(Last$(target)) - 1)
      MakeFolder folder
      If url <> lasturl Then Download url
      lasturl = url
      If MM.Info(Exists File tmp) Then Unpack folder
      If Whole(home + target) Then
        Print "OK"
        Inc got
      Else
        Print "NOT FETCHED"
        Inc bad
        Remove home + target
      EndIf
    EndIf
  Loop
  Remove tmp
  Remove cfg
  If want = 7 And got > before And There(home + "atari800/atari800.cfg") Then
    Print "The Atari has been used before, so it has to be told of its new ROMs: start it,"
    Print "press F1, and choose Emulator Configuration, System ROM settings, and Find ROM"
    Print "images in a directory."
  EndIf
  s = keep
End Sub

' It came, and all of it
Function Whole(f As String) As Integer
  Whole = 0
  If MM.Info(Exists File f) Then Whole = (MM.Info(FileSize f) = bytes)
End Function

' One file, as roms.tmp: it is put in its place only when it has all come.
' curl's options go in a file, as its command line is short
Sub Download from As String
  Remove tmp
  Open cfg For Output As #1
  Print #1, "url = " + Chr$(34) + from + Chr$(34)
  Print #1, "output = " + Chr$(34) + tmp + Chr$(34)
  Print #1, "location"
  Print #1, "fail"
  Print #1, "silent"
  Print #1, "show-error"
  Print #1, "retry = 2"
  Print #1, "connect-timeout = 20"
  Close #1
  RunApp "curl/curl.app", "-K " + cfg
End Sub

' The file that came, to its place, or one member of the archive, into its
' folder under its own name
Sub Unpack folder As String
  If kind = "file" Then
    Remove home + target                    ' (an empty one, if any)
    If Whole(tmp) Then Rename tmp As home + target
  ElseIf kind = "zip" Then
    RunApp "zip/unzip.app", "-qoj " + tmp + " " + member + " -d " + folder
  Else
    RunApp "zip/tar.app", "-xf " + tmp + " -C " + folder + " " + member
    If MM.Info(Exists File folder + "/" + member) Then
      Remove home + target
      Rename folder + "/" + member As home + target
    EndIf
    On Error Skip
    RmDir folder + "/" + Field$(member, 1, "/")
    On Error Clear
  EndIf
End Sub

' The two machines' RUN take a program's words differently
Sub RunApp app As String, words As String
  Local String q = Chr$(34)
  If cmm2 Then
    Execute "RUN " + q + root + app + q + ", " + words
  Else
    Run root + app, words
  EndIf
End Sub

Sub Remove f As String
  If MM.Info(Exists File f) Then Kill f
End Sub

' A folder, and any that it is in. The PicoMite makes one only on the current
' drive
Sub MakeFolder f As String
  Local Integer n
  Drive Left$(f, 2)
  For n = 4 To Len(f)
    If Mid$(f + "/", n + 1, 1) = "/" Then
      If Not MM.Info(Exists Dir Left$(f, n)) Then MkDir Left$(f, n)
    EndIf
  Next n
  Drive Left$(root, 2)
End Sub

' A path's last part
Function Last$(p As String)
  Local Integer n = Len(p)
  Do While n > 0
    If Mid$(p, n, 1) = "/" Then Exit Do
    Inc n, -1
  Loop
  Last$ = Mid$(p, n + 1)
End Function

' Set, how it comes, where it goes, its size, its name in the archive, source
filelist:
Data 1,"file","dragon/d64rom1.rom",16384,"","https://colorcomputerarchive.com/repo/ROMs/XRoar/Dragon/BASIC_OS/d64rom1.rom"
Data 1,"file","dragon/d64rom2.rom",16384,"","https://colorcomputerarchive.com/repo/ROMs/XRoar/Dragon/BASIC_OS/d64rom2.rom"
Data 1,"file","dragon/d32.rom",16384,"","https://colorcomputerarchive.com/repo/ROMs/XRoar/Dragon/BASIC_OS/d32.rom"
Data 1,"file","dragon/ddos10.rom",8192,"","https://colorcomputerarchive.com/repo/ROMs/XRoar/Dragon/DOS/ddos10.rom"
Data 2,"file","atom/roms/ramrom.rom",131072,"","https://github.com/hoglet67/Atomulator/raw/master/roms/ramrom.rom"
Data 2,"file","atom/roms/dosrom.rom",4096,"","https://github.com/hoglet67/Atomulator/raw/master/roms/dosrom.rom"
Data 3,"tar","electron/os",16384,"roms/os","https://elkulator.acornelectron.co.uk/ElkulatorV1.0Linux.tar.gz"
Data 3,"tar","electron/basic.rom",16384,"roms/basic.rom","https://elkulator.acornelectron.co.uk/ElkulatorV1.0Linux.tar.gz"
Data 3,"tar","electron/adfs.rom",16384,"roms/adfs.rom","https://elkulator.acornelectron.co.uk/ElkulatorV1.0Linux.tar.gz"
Data 3,"tar","electron/dfs.rom",16384,"roms/dfs.rom","https://elkulator.acornelectron.co.uk/ElkulatorV1.0Linux.tar.gz"
Data 3,"tar","electron/plus1.rom",4096,"roms/plus1.rom","https://elkulator.acornelectron.co.uk/ElkulatorV1.0Linux.tar.gz"
Data 3,"tar","electron/WelcomeDisc.adf",327680,"discs/WelcomeDisc.adf","https://elkulator.acornelectron.co.uk/ElkulatorV1.0Linux.tar.gz"
Data 4,"file","trs80/level2.rom",33804,"","https://github.com/asig/xtrs-roms/raw/master/level2rom.hex"
Data 4,"file","trs80/model3.rom",14336,"","https://github.com/asig/xtrs-roms/raw/master/romimage.m3"
Data 4,"zip","trs80/ld1-531.dsk",89600,"ld1-531.dsk","https://www.tim-mann.org/trs80/ld1-531.zip"
Data 4,"zip","trs80/ld3-531.dsk",193024,"ld3-531.dsk","https://www.tim-mann.org/trs80/ld3-531.zip"
Data 4,"zip","trs80/ld4-631.dsk",193024,"ld4-631.dsk","https://www.tim-mann.org/trs80/ld4-631.zip"
Data 5,"zip","hexen/HEXEN.WAD",10644136,"HEXEN.WAD","https://www.gamers.org/pub/idgames/idstuff/hexen/hexndemo.zip"
Data 6,"file","msx/msx.rom",32768,"","https://github.com/libretro/fmsx-libretro/raw/master/fMSX/ROMs/MSX.ROM"
Data 6,"file","msx/msx2.rom",32768,"","https://github.com/libretro/fmsx-libretro/raw/master/fMSX/ROMs/MSX2.ROM"
Data 6,"file","msx/msx2ext.rom",16384,"","https://github.com/libretro/fmsx-libretro/raw/master/fMSX/ROMs/MSX2EXT.ROM"
Data 6,"file","msx/disk.rom",16384,"","https://github.com/libretro/fmsx-libretro/raw/master/fMSX/ROMs/DISK.ROM"
Data 7,"file","atari800/ATARIXL.ROM",16384,"","https://github.com/DnCraptor/atari800/raw/master/data/ATARIXL.ROM"
Data 7,"file","atari800/ATARIOSB.ROM",10240,"","https://github.com/DnCraptor/atari800/raw/master/data/ATARIOSB.ROM"
Data 7,"file","atari800/ATARIBAS.ROM",8192,"","https://github.com/DnCraptor/atari800/raw/master/data/ATARIBAS.ROM"
Data 8,"file","zx81/zx81rom.h",50245,"","https://raw.githubusercontent.com/ikjordan/picozx81/acb143e1f29fda7d560b88571b4294d53bca72c5/src/zx81rom.h"
Data 8,"file","zx81/zx80rom.h",25157,"","https://raw.githubusercontent.com/ikjordan/picozx81/acb143e1f29fda7d560b88571b4294d53bca72c5/src/zx80rom.h"
Data 8,"file","zx81/zx81x2rom.h",50623,"","https://raw.githubusercontent.com/ikjordan/picozx81/acb143e1f29fda7d560b88571b4294d53bca72c5/src/zx81x2rom.h"
Data 0,"","",0,"",""
