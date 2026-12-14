# GitHub

GitHub (github.com) keeps programs safe on the internet, with every version that has been saved, and lets you work on them from a PC as well. The GIT command keeps a folder of the SD card in step with a repository on GitHub: GIT CLONE copies one to the card, GIT PUSH sends your changes back as a new version, and GIT PULL brings in changes made elsewhere. GIT is part of MMBasic; the git folder holds the module it loads and the certificates it checks GitHub with. The User Manual's chapter GitHub has the commands in full.

GIT needs firmware 8.00.00RC4 or later and the Wi-Fi (OPTION WIFI, with the Wi-Fi module or a Generation 3's own). It runs on every generation.

## Installing It

Copy the git folder to the root of the SD card, so that its module is A:/git/git.mod: GIT looks for it there.

{widths: 18,52}
| File | What it is |
|---|---|
| git.mod | GIT's side of GitHub, which GIT loads by itself |
| cacert.pem | The root certificates GitHub's identity is checked against |
| README.txt | A short version of this chapter |

GIT also needs the clock to be right, as GitHub's certificate is valid only between two dates. After switching on, set it with:

```
WEB NTP
```

(unless a DS3231 clock module keeps the time: see the User Manual's chapter Time and Date).

## Setting Up GitHub

Do these steps once, on a PC (or a tablet) with a web browser.

**An account.** Go to github.com and click Sign up. It is free, and so are private repositories.

**A repository.** Click the + at the top right of GitHub's page, then New repository. Give it a name, such as mygame, choose Private or Public, and click Create repository. Its full name is your account's name and its own, as in yourname/mygame: GIT uses that name. A repository is one folder of the SD card.

**An access token.** GIT signs in to GitHub with an access token, not your password: a long string of characters that stands for you, for the repositories you choose, until a date you choose. Reading a public repository needs none; anything else does. To make one:

1. On github.com click your picture at the top right, then Settings.

2. At the bottom of the list on the left, click Developer settings.

3. Click Personal access tokens, then Fine-grained tokens, then Generate new token.

4. Token name: Colour Maximite 2 (any name will do). Expiration: how long it is to work for; when it runs out, make another in the same way.

5. Resource owner: your account. Repository access: Only select repositories, and choose the repositories the Colour Maximite 2 is to use. (More can be added later: open the token, click Edit, and add them. The token itself does not change.)

6. Permissions: under Repository permissions set Contents to Read and write. Nothing else is needed.

7. Click Generate token. GitHub shows the token once: it begins github_pat_. Copy it now.

**The token on the SD card.** GIT reads it from A:/git/token, a text file with the token alone on its first line. On a PC, paste the token into Notepad, press Enter, and save the file as token, with no extension: set Save as type to All files, or Notepad calls it token.txt. Copy it into the git folder of the SD card, next to git.mod.

**Keep it safe.** The token is plain text on the card: anyone with the card can use it until it runs out. Give it only the repositories it needs, never put it in a repository's folder, and if the card is lost delete the token on GitHub (on the same page, the token, Delete): it stops working at once.

## The First Clone

Go to the folder that is to hold the repository's folder, and clone it:

```
> CHDIR "A:/"
> GIT CLONE "yourname/mygame"
Cloning yourname/mygame, branch main, commit 3f2a1c4: 2 files
  README.md
  mygame.bas
2 files, 1532 bytes in 4211 ms into A:/mygame
```

The folder is named after the repository. Work in it as usual, with EDIT, RUN and SAVE, then:

{widths: 22,48}
| Command | What it does |
|---|---|
| GIT STATUS | Lists the files you have changed, added or deleted |
| GIT PUSH "message" | Sends them to GitHub as one new version, described by the message |
| GIT PULL | Brings in changes made on GitHub, or from a PC, since |
| GIT LOG | Lists the latest versions |

If you work on the repository from a PC too, GIT PULL before you start and GIT PUSH when you have finished. A file changed in both places is kept as you have it, with GitHub's version beside it, its name ending .remote: put what you want of it into your file, delete the .remote file, and GIT PUSH.

## Leaving It

Each GIT command ends when it has finished, and Ctrl-C stops one part way. GIT keeps its module loaded, with 1MB of the memory for variables, until GIT CLOSE, RUN or NEW.

## When Something Goes Wrong

The User Manual's chapter GitHub has a table of what GIT says and what to do. The usual ones:

- **GIT needs A:/git/git.mod**: copy the git folder to the root of the SD card.

- **GitHub refused the token**: the token in A:/git/token is wrong or has run out. Check the file, or make a new token.

- **GitHub refused (403: Resource not accessible by personal access token)**: the token does not include this repository, or does not have Contents: Read and write. Edit the token on GitHub.

- **The connection to api.github.com was refused ... or the clock is wrong**: set the clock with WEB NTP.

- **GIT PULL first**: something has changed on GitHub since your last pull: GIT PULL, then GIT PUSH again.
