GIT: GitHub from the Colour Maximite 2
======================================

This folder is for MMBasic's GIT command (firmware 8.00.00RC4 or later), which keeps a folder of
the SD card in step with a repository on GitHub. Copy the folder to the root of the SD card as
A:/git. The User Manual's chapter GitHub, and the App User Guide's, say how to set it all up.

  git.mod      the module GIT loads by itself
  cacert.pem   the root certificates GitHub's identity is checked against (Mozilla's, from
               curl's bundle: Mozilla Public License 2.0)

Setting up, once:
  1. Make a GitHub account and a repository at github.com.
  2. Make a fine-grained access token: your picture > Settings > Developer settings >
     Personal access tokens > Fine-grained tokens > Generate new token. Repository access:
     Only select repositories (yours). Permissions: Repository permissions > Contents:
     Read and write. Generate it and copy it (it begins github_pat_).
  3. Put the token alone on the first line of a text file named token (no extension) and
     copy it here, as A:/git/token. Anyone with the card can use it: give it only the
     repositories it needs, and delete it on GitHub if the card is lost.
  4. On the Colour Maximite 2: OPTION WIFI (once), then WEB NTP to set the clock.

Then:
  CHDIR "A:/"
  GIT CLONE "yourname/yourrepo"      the repository into A:/yourrepo
  CHDIR "A:/yourrepo"
  GIT STATUS                         what has changed
  GIT PUSH "what I did"              the changes sent to GitHub as one commit
  GIT PULL                           changes made elsewhere brought in
  GIT LOG                            the latest commits

git.mod: MIT License (apps/git in https://github.com/UKTailwind/CMM2V1.5).
