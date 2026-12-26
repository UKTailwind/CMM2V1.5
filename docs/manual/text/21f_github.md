# GitHub

GitHub (github.com) keeps programs safe on the internet, with every version that has been saved, and lets you work on them from a PC, from GitHub's own web pages, or from another Colour Maximite 2 as well. A program and its files live there in a repository: a folder with a history.

The GIT command keeps a folder of the SD card in step with a repository on GitHub. GIT CLONE copies a repository into a new folder. You then work in that folder as usual, with EDIT, RUN and SAVE. GIT STATUS lists what you have changed, GIT PUSH sends your changes to GitHub as a new version (a commit), and GIT PULL brings in changes made elsewhere.

This chapter first says how to set GitHub up for the Colour Maximite 2, then how to use GIT. The commands are in the reference section Commands, under GIT.

## What You Need

- **The WiFi.** GIT reaches GitHub through the WiFi, so OPTION WIFI must be set and the Colour Maximite 2 connected (see the chapter WiFi and Internet Functions). GIT STATUS alone works without it.

- **The clock.** GitHub proves who it is with a certificate, which is valid only between two dates, so the clock must be right: WEB NTP sets it from the internet (see the chapter Time and Date). With the clock wrong GIT says so.

- **The git folder** of the programs zip, copied to the root of the SD card as A:/git. It has git.mod, the module the GIT command loads, and cacert.pem, the certificates GitHub's identity is checked against.

- **A GitHub account and an access token.** Anyone can read a public repository without signing in, so GIT CLONE, GIT PULL and GIT LOG work on one without a token. Everything else, a private repository or sending changes with GIT PUSH, needs a token, which the next sections make.

## Setting Up GitHub

These steps are done once, on a PC (or a tablet) with a web browser.

### An Account

Go to github.com and click Sign up. An account is free, and private repositories are free too.

### A Repository

1. Sign in to github.com, click the + at the top right of the page, and click New repository.

2. Give it a name, such as mygame. Its full name is then your account's name and its own, as in yourname/mygame: GIT uses that name, as does the repository's address, github.com/yourname/mygame.

3. Choose Private (only you, and those you invite, can see it) or Public (anyone can read it).

4. Click Create repository. Ticking Add a README file first is optional: GIT works with an empty repository as well, and its first GIT PUSH makes the repository's first commit.

A repository is one folder of the SD card. For several programs make a repository for each, or put them in folders of one repository.

### An Access Token

GitHub does not let a program sign in with your password. A program signs in with an access token instead: a long string of characters that stands for you, but only for the repositories and the actions you choose, and only until a date you choose. Make one for the Colour Maximite 2:

1. Sign in to github.com. Click your picture at the top right of the page, then Settings.

2. At the bottom of the list on the left, click Developer settings.

3. Click Personal access tokens, then Fine-grained tokens, then Generate new token.

4. **Token name:** a name to know it by, such as Colour Maximite 2.

5. **Expiration:** how long the token works for. When it runs out GIT says "Token refused", and you make a new one in the same way.

6. **Resource owner:** your account (or the organisation that owns the repository, if it is not yours).

7. **Repository access:** choose Only select repositories, then choose the repositories the Colour Maximite 2 is to use. (A repository made later can be added: open the token on the same page, click Edit, and add it under Repository access. The token itself does not change.)

8. **Permissions:** under Repository permissions find Contents, and set it to Read and write. GitHub adds Metadata, Read-only, by itself. Nothing else is needed.

9. Click Generate token at the bottom of the page. GitHub shows the token once: it begins github_pat_ and is about 90 characters long. Copy it now. If it is lost, delete it and make another.

A classic token (Tokens (classic), beginning ghp_, with the repo scope) works too, but it can reach every repository of your account: a fine-grained token, given only the repositories it needs, is safer.

### The Token on the SD Card

GIT reads the token from A:/git/token, a text file with the token on its first line and nothing else on that line. GIT sends it to GitHub with every request; without the file GIT makes its requests without signing in.

The simplest way to make the file is on a PC:

1. Open Notepad (or any plain text editor), paste the token, and press Enter.

2. Save it with the name token and no extension. In Notepad set Save as type to All files and type token as the name; otherwise Notepad names it token.txt, which GIT does not read.

3. Copy it into the git folder of the SD card, next to git.mod.

It can also be sent to A:/git with XMODEM or ZMODEM from a terminal program, or written at the command prompt (with the token pasted from the terminal in place of the dots):

```
OPEN "A:/git/token" FOR OUTPUT AS #1 : PRINT #1, "github_pat_..." : CLOSE #1
```

To check it, GIT LOG in a folder of a private repository lists its commits only if the token works.

### Keeping the Token Safe

The token is plain text on the SD card: anyone who has the card can use it, for what it allows, until it runs out. So:

- Give it only the repositories the Colour Maximite 2 needs, and a sensible expiration.

- Never put it in a program, or in a file of a repository's folder: GIT PUSH would send it to GitHub with the folder. A:/git is outside every repository's folder.

- If the card is lost, or the token has been seen by someone else, delete it on GitHub (Settings, Developer settings, Personal access tokens, Fine-grained tokens, the token, Delete). It stops working at once. Make a new one for the Colour Maximite 2.

## The First Clone

1. Copy the git folder of the programs zip to the root of the SD card, so that its module is A:/git/git.mod, and put the token there as A:/git/token.

2. Connect to the WiFi if the Colour Maximite 2 is not connected already (OPTION WIFI, once: see the chapter WiFi and Internet Functions), and set the clock:

```
WEB NTP
```

3. Go to the folder that is to hold the repository's folder, and clone it:

```
> CHDIR "A:/"
> GIT CLONE "yourname/mygame"
Cloning yourname/mygame, branch main, commit 3f2a1c4: 2 files
  README.md
  mygame.bas
2 files, 1532 bytes in 4211 ms into A:/mygame
```

The folder is named after the repository, A:/mygame here; GIT CLONE "yourname/mygame", , "A:/games/mine" puts it in A:/games/mine instead. A branch other than the repository's default one is given second: GIT CLONE "yourname/mygame", "test".

The new folder holds the repository's files, and a file named .cmm2git, GIT's record of the repository, the branch and the version of each file. Do not change or delete it: GIT finds the repository from it. The folder may be moved or renamed with the record in it.

## Day to Day

Change to the repository's folder, or any folder below it: GIT finds the repository from the nearest .cmm2git at or above the current directory.

```
> CHDIR "A:/mygame"
> EDIT "mygame.bas"
...
> GIT STATUS
yourname/mygame, branch main, commit 3f2a1c4, in A:/mygame
  changed: mygame.bas
  new:     levels.dat
2 changes: GIT PUSH "message" sends them
> GIT PUSH "Faster aliens, and a levels file"
  sending mygame.bas
  sending levels.dat
Pushed 2 changes as commit 8b06e91 to yourname/mygame, branch main, in 5213 ms
```

GIT PUSH sends every new, changed and deleted file as one commit, described by its message. On GitHub the commit shows exactly what changed, and any earlier version of a file can be seen or taken back from there. GIT LOG lists the latest commits:

```
> GIT LOG 2
8b06e91 2026-12-14 yourname         Faster aliens, and a levels file  <- this folder
3f2a1c4 2026-12-10 yourname         First version
```

## Working in More Than One Place

When the repository is changed from a PC, on GitHub's web pages, or from another Colour Maximite 2 too, bring those changes in before starting work, and push yours when done:

```
GIT PULL
...edit and test...
GIT PUSH "what was done"
```

GIT PUSH is refused with "GIT PULL first" when the branch has moved on GitHub since the folder's last pull or push: GIT PULL, then GIT PUSH again.

GIT PULL replaces a file that has changed only on GitHub, keeps one that has changed only here, and deletes one that GitHub no longer has (unless it has changed here). A file that has changed in both places is kept as it is here, and GitHub's version is put beside it with .remote added to its name:

```
> GIT PULL
Pulling yourname/mygame, branch main: commit 8b06e91 to commit c41d0a2
  updated: README.md
  both changed: mygame.bas (GitHub's is mygame.bas.remote)
1 file updated, 0 deleted, 1 changed on both sides, in 3870 ms
```

Compare the two (EDIT can open each), put what you want of GitHub's into mygame.bas, delete mygame.bas.remote, then GIT PUSH. A file whose name ends .remote is never pushed.

## Line Endings

EDIT and SAVE end each line with CR LF, as MMBasic always has; files made on a PC, and most files on GitHub, end their lines with LF alone. GIT changes them as they come and go, so that GitHub shows only the lines that really changed: a file held with LF on GitHub is CR LF on the SD card, and goes back to GitHub with LF. A file held with CR LF on GitHub is kept as it is, and a binary file (one with a zero byte in its first 8,000) is never changed. A new file goes to GitHub with LF, unless it is binary.

## GIT in a Program

Every GIT command works in a program too, and an error in it is an ordinary error, which ON ERROR SKIP can catch. A program can, for example, save its own files to GitHub as it ends:

```
ON ERROR SKIP
GIT PUSH "Saved by the game at " + TIME$
IF MM.ERRNO THEN PRINT "Not saved: "; MM.ERRMSG$
```

MM.INFO(GIT STATUS) gives the number of files changed since the last clone, pull or push, and MM.INFO$(GIT BRANCH), MM.INFO$(GIT REPO) and MM.INFO$(GIT COMMIT) the branch, the repository and the first seven digits of the folder's commit ("" while the repository is empty). They need no network.

## Limits

- GIT works with GitHub only, and with one branch of a repository in each folder.

- The SD card holds the files, not the history: GIT LOG asks GitHub, and GitHub's web pages show and give back earlier versions.

- GIT does not merge a file changed in two places: it gives you both (see Working in More Than One Place).

- GIT CLONE and GIT PULL skip, with a message, a file whose name the SD card cannot have (one with \\ : * ? " < > or |, or a path of 200 characters or more), a symbolic link and a submodule. The SD card does not tell capital letters from small ones, so a repository may not have two files whose names differ only in that. When a file is renamed on GitHub with only its capitals changed, GIT PULL renames it on the card.

- A file of any size can be cloned and pushed; one over 256KB is written as it arrives. A 300KB file takes about ten seconds.

- Without a token GitHub allows 60 requests an hour from your network, and a clone takes one for each file and four more. With a token it allows 5,000.

- GIT loads its module with 1MB of the memory for variables. GIT CLOSE gives it back; so do RUN, NEW and CHAIN, and the next GIT loads it again.

- Ctrl-C stops a GIT command. A GIT CLONE stopped part way leaves its folder without its .cmm2git: delete the folder and clone again.

## When Something Goes Wrong

{widths: 35,35}
| GIT says | What to do |
|---|---|
| GIT needs A:/git/git.mod | Copy the git folder of the programs zip to the root of the SD card. |
| Not a GIT folder | CHDIR to the repository's folder (the one with .cmm2git), or GIT CLONE it first. |
| Token refused (401: Bad credentials) | The token in A:/git/token is wrong or has run out: check the file holds the whole token on its first line, or make a new token. |
| GitHub 403: Resource not accessible by personal access token | The token is not allowed this repository, or not Contents: Read and write. Edit the token on GitHub. |
| GitHub 403: API rate limit exceeded ... | Too many requests without a token: wait an hour, or use a token. |
| not found (is the token right?) | The repository's name is wrong, or it is private and the token does not include it. |
| GIT PUSH needs a GitHub token | Put the token in A:/git/token (see The Token on the SD Card). |
| GIT PULL first | The branch has moved on GitHub: GIT PULL, then GIT PUSH again. |
| Certificate refused: clock ... right? | Set the clock (WEB NTP). If the clock is right, check that A:/git/cacert.pem is the programs zip's. |
| No WiFi | Set up the WiFi (OPTION WIFI) and connect. |
| Cannot find A:/git/cacert.pem | Copy the git folder of the programs zip to A:/git. |
| ... is there already, and not empty | GIT CLONE makes a new folder: give another name, or delete the old folder. |
| ... is a GIT folder already | The repository is cloned there already: CHDIR to it and GIT PULL. |
