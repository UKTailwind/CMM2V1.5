# GIT: GitHub from MMBasic on the Colour Maximite 2 and the PicoMite

*14 December 2026. A plan for a built-in GIT command that keeps a folder of the SD card in step with a GitHub
repository. The facts below were checked on 14 Dec against v8-dev at 27c816d (8.00.00RC3 with the PS/2 mouse fix).
Nothing is built yet.*

A user on the Back Shed asked for a git app: "It would be great to be able to develop your basic application and have
access to github to save, restore etc." Peter, 14 Dec 2026:

> should we include a built-in command like sql?

> yes [built in for the next release], and yes [the PicoMite gets the same command]

## Summary

- **GIT is a command in the firmware, its engine a module on the card** (A:/git/git.mod), as NN is: loaded at the first
  GIT, given back by GIT CLOSE or when the heap goes (RUN, NEW).
- **It talks to GitHub's REST API, not git's own protocol.** A folder is cloned from a repository's tree, file by file;
  a push is one commit made with the Git Data API. No pack files, no history on the card. GitHub only (Gitea and
  Forgejo have a similar API; GitLab's is different), one branch per folder.
- **The TLS is the firmware's.** lwIP's TLS layer (altcp_tls, Src/net/altcp_tls_mbedtls.c) is already in the firmware
  for WEB's HTTPS, and verifies certificates once it has a CA bundle (Src/net/picomite/WiFi.c). The modules' sockets
  (Src/net/LoaderNet.c, services version 21) gain a TLS option, services version 27. So git.mod carries no mbedTLS:
  an HTTP client, a JSON reader, SHA-1 and base64, tens of KB. A module of its own TLS would be 150-250 KB (curl.app,
  with libcurl, is 830 KB) in the 512 KB executable window that CSUBs, the USER module and nn.mod share.
- **Flash:** bank 1 has 340 bytes free, bank 2's firmware sectors 5,432 and the network's 2,720. The command and its
  function cost table entries in bank 1; cmd_git beside cmd_nn (Src/User.c); the TLS option in LoaderNet.c, in the
  network's sectors.

## The commands

GIT works on the folder it is in, or the nearest above it holding a `.cmm2git` file, as git finds `.git`.

| statement | what it does |
|---|---|
| `GIT CLONE "owner/repo" [, branch$] [, folder$]` | the repository's files into folder$ (the repository's name if left out) below the current directory, and `.cmm2git` there; branch$ the default branch if left out |
| `GIT STATUS` | the files new, changed and deleted since the last clone, pull or push, from their hashes: no network |
| `GIT PULL` | the branch's newer commits brought in: a file changed only on GitHub is replaced, one changed only here kept; one changed on both is kept, GitHub's beside it as `name.remote` |
| `GIT PUSH "message"` | one commit of every change, the branch moved to it; refused, "GIT PULL first", if someone pushed since |
| `GIT LOG [n]` | the branch's last n commits (10 if left out): short hash, date, author, first line |
| `GIT CLOSE` | the module unloaded, its memory given back |
| `GIT(STATUS)` | the number of files changed since the last clone, pull or push |

Errors are MMBasic's, so ON ERROR SKIP and MM.ERRMSG$ work. Ctrl-C stops a long CLONE or PULL between files.

## Signing in, and certificates

- **The token:** a GitHub fine-grained personal access token for the one repository (Contents: read and write), the
  first line of A:/git/token. It is plain text on the card: the manual says so, and says to give it one repository.
  A public repository clones, pulls and logs without one (GitHub allows 60 requests an hour without a token: a clone
  takes one request per file and four more).
- **Certificates:** A:/git/cacert.pem, the roots GitHub's certificates come from (made by apps/git/make.py from
  curl's bundle, by name), verified always. A refused certificate with the clock before 2026 says to run WEB NTP, as
  curl.app does.

## How each command uses GitHub's API

All on one kept-alive connection to api.github.com: `Authorization: Bearer`, `Accept: application/vnd.github+json`,
`X-GitHub-Api-Version: 2022-11-28`, and a `User-Agent`, which GitHub requires.

- **CLONE:** `GET /repos/{o}/{r}` (the default branch), `GET .../git/ref/heads/{b}` (the commit),
  `GET .../git/commits/{sha}` (its tree), `GET .../git/trees/{tree}?recursive=1` (every path, mode, hash and size),
  then each blob as raw bytes (`GET .../git/blobs/{sha}`, `Accept: application/vnd.github.raw+json`), written to the
  card as it arrives.
- **STATUS:** each file's git hash, SHA-1 of `"blob <size>\0"` and its bytes as the repository would hold them (see
  Line endings), against `.cmm2git`'s.
- **PUSH:** `POST .../git/blobs` for each new or changed file (base64), `POST .../git/trees` with `base_tree` (a deleted
  file's entry with `"sha": null`), `POST .../git/commits` with the commit in `.cmm2git` as its parent, then
  `PATCH .../git/refs/heads/{b}` with `"force": false`: GitHub refuses (422) a branch that has moved, and GIT says
  "GIT PULL first". An empty repository has no tree to build on: its first file goes through the contents API
  (`PUT .../contents/{path}`), then as above.
- **PULL:** the branch's commit and tree as for CLONE, and only the blobs whose hashes differ.
- **LOG:** `GET .../commits?sha={b}&per_page=n`.

`.cmm2git` is a text file: the repository, the branch, the commit, and a line per file (its hash, its line endings and
its path). Copied to a PC it does not look like a git repository to git.

## Line endings

EDIT and SAVE write CR LF (Src/FileIO.c:98); files made on a PC are mostly LF. Each file keeps the line endings it has
in the repository, as git's autocrlf does: one held with LF there is CR LF on the card and goes back as LF; one held
with CR LF stays so; a new file goes up as LF. A file with a zero byte in its first 8,000 is binary and never changed,
as git decides. The hashes STATUS compares are of the repository's form.

## The parts

- **Firmware (CMM2):**
  - Inc/AllCommands.h: GIT (T_CMD) and GIT( (T_FUN), each at the end of its table, as NN was: the tokens of every
    other keyword, the saved-program format and the options stay as they are. A SUB or label named `git` stops
    working, as `thread` did; a variable named `git` still works (CmdNameVar).
  - Src/User.c: cmd_git and fun_git beside cmd_nn, loading A:/git/git.mod into a slot of its own (Inc/Loader.h:
    LOADER_MOD_GIT, LOADER_MODS 4). git.mod is a USER-style module (Inc/cmm2user.h): it reads its own arguments.
  - Src/net/LoaderNet.c: TLS for a TCP handle (services version 27): the server's name for SNI and the certificate
    check, the CA bundle read from a file, a configuration of its own so that WEB's is not changed.
- **The module:** apps/git (gitmod.c, http.c, a JSON reader, SHA-1, base64; make.py), built with tools/sdk/build.py
  --user. The programs zip gains a git folder: git.mod, cacert.pem, README.txt.
- **Documents:** the User Manual's command reference (GIT, GIT(), a section on keeping a program on GitHub, HELP
  topics (Inc/help.h), the release notes.
- **The PicoMite:** the same gitmod.c, its own GIT command and the same TLS option in its loader's sockets, once the
  CMM2's has been tested.

## Steps

1. TLS for the modules' sockets, tested with a small module that fetches `https://api.github.com/zen` with the
   certificate checked, and refuses a bad one (a wrong host name, the clock set back).
2. GIT and GIT( in the firmware, the slot, and the module's skeleton.
3. CLONE, STATUS and LOG, on a public repository, without a token.
4. PUSH and PULL, on a test repository with a token.
5. The manual, HELP and the programs zip.
6. The PicoMite.

## Tests (on a G3, then a G2 and a G1)

Clone a repository with folders, a binary file, an LF file and a CR LF file; STATUS clean straight after; edit, add
and delete files and check STATUS; PUSH, then compare the commit on GitHub (`gh api`); change a file on GitHub and
PULL; the same file changed on both sides (kept, and `.remote` beside it); PUSH when the branch has moved (refused);
an empty repository; a 1 MB file; no token on a public repository; a bad token; no network; the clock in 2000 (the
certificate refused, the message naming WEB NTP); Ctrl-C in the middle of a CLONE; RUN between two GITs (the module
loaded again).

## Decisions

1. A GitHub repository and a token for the tests: a private repository on Peter's account (I can make it with the gh
   CLI), and a fine-grained token for that repository only, which only Peter can make (GitHub's settings page).
2. The state file's name, `.cmm2git` (a folder named `.git` would make a PC's git think it was a real repository).
3. Whether a G1 is to have GIT too: nothing in the plan needs a G2.

## Progress

**14 December 2026, steps 1 to 4 done on a G3 V1.2** (COM61, firmware built from v8-dev 27c816d with the changes
below, not committed yet):

- **Step 1, TLS for the modules' sockets:** services version 27 (Inc/cmm2img.h): `tls_ca` and `sock_tls`
  (Src/net/LoaderNet.c), 256 bytes in the network's sectors and 16 in bank 2. apps/git/tlstest.c: api.github.com
  answered with git's bundle (8 roots, 11,494 bytes, parsed in 12 ms) and with curl's whole bundle (200 KB, 194 ms);
  the handshake takes 1.8 s. Refused: a wrong name to check against, a server whose root is not in the bundle
  (www.google.com with git's), no bundle at all (sock_tls -22). mbedTLS's memory is MMBasic's heap, so
  LoaderModuleForget (first in HeapWipe) now closes the modules' sockets and frees the bundle (LoaderNetClose).
- **Step 2, the command:** GIT at the end of the command table, cmd_git and GitInfo in Src/User.c, LOADER_MOD_GIT
  (LOADER_MODS 4), MM.INFO(GIT ...) answered from WebInfo (Src/net/WebMite_cmm2.c). Bank 1: 32 bytes (308 left).
- **Step 3, CLONE, STATUS, LOG** on octocat/Spoon-Knife without a token: 3 files in 4.9 s, STATUS clean, LOG,
  MM.INFO(GIT STATUS | BRANCH | REPO | COMMIT).
- **Step 4, PUSH and PULL** on UKTailwind/cmm2-git-test (private) with a fine-grained token:
  - CLONE of LF and CR LF programs, a binary file, a 300 KB file, a file six folders down and a 100755 file: each
    as planned (the LF file CR LF on the card, the others as they are), STATUS clean.
  - PUSH of 7 changes (3 changed, 3 new, a new folder, a binary file, a deletion) as one commit in 10.7 s;
    on the PC, the LF files are LF, the CR LF file is CR LF, run.sh is 100755, the binary's bytes are exact.
  - PUSH with the branch moved: refused, "GIT PULL first".
  - PULL with changes on both sides: GitHub's changes taken, a new file, a deletion, the same change on both
    sides taken quietly, a file changed on both kept with GitHub's as `.remote`; the merge then pushed.
  - Errors: STATUS outside a GIT folder, CLONE onto a GIT folder, a repository that is not there, a bad token
    (401), PUSH without a token, Ctrl-C in a CLONE (GIT works again at once), GIT after NEW (the module loads again).
- **A certificate's dates are checked, since 14 Dec** (Peter: "it needs the clock reasonably accurate for tls to
  work at all"). mbedTLS had MBEDTLS_HAVE_TIME without MBEDTLS_HAVE_TIME_DATE (Inc/net/mbedtls_config.h), so an expired
  certificate was taken if its chain and name were right, by WEB's HTTPS as by GIT. Now on, against the CMM2's clock
  in UTC (TimeOffsetToUptime follows it: DATE$, TIME$, a GPS, WEB NTP), 304 bytes in the network's sectors. On the
  G3: the clock right, GIT connects; the date 2000 or 2040, refused, GIT's message naming the clock and WEB NTP;
  after WEB NTP it connects again.
- **An empty repository** (14 Dec), on UKTailwind/cmm2-git-empty and cmm2-git-empty2 (private, no commit):
  GitHub answers 409 "Git Repository is empty." to a ref, the commits and a blob alike, so CLONE makes the folder and
  `.cmm2git` with "commit none"; STATUS says "no commit yet (an empty repository)"; LOG "No commits", PULL "Already
  up to date". The first PUSH: its first file through the contents API (`PUT .../contents/{path}`), which makes the
  repository's first commit; with more files, the rest as blobs, a tree of every file, a root commit, and the branch
  moved to it in place of the one-file commit (forced, once the branch is seen to be still there), so the push is
  one commit with its message. Tested: three files in two folders (a binary one's bytes exact) and one file, each
  one root commit on GitHub; a folder cloned while empty, once someone else has pushed: PUSH refused, PULL keeps
  both versions of a file (`.remote`).
- **Still to do:** the manual, HELP and the programs zip, a G2 and a G1, the PicoMite.
