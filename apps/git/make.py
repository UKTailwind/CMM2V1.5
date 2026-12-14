"""make.py: the GIT command's module and what goes with it (docs/Git_Plan.md).
    python apps/git/make.py
makes, in apps/git/out:
    git.mod                      the GIT command's module (gitmod.c), a USER module (--user) needing services 27
    zip/git/git.mod              the same, as the programs zip has it in A:/git
    zip/git/README.txt           README.txt, for the zip
    tlstest.app                  services version 27's TLS tried (tlstest.c): RUN "tlstest.app", [host [, path ...]]
    zip/git/cacert.pem           the roots GitHub's certificates come from (ROOTS), cut by name from curl's bundle
                                 (apps/curl/out/zip/curl/cacert.pem: Mozilla's, from https://curl.se/ca/)
The roots, 14 Dec 2026: api.github.com and github.com send Sectigo's chain to "Sectigo Public Server Authentication
Root E46" (cross-signed by USERTrust ECC); raw.githubusercontent.com Let's Encrypt's to ISRG Root X1. The RSA and
DigiCert roots are there for a change of GitHub's certificates. MIT License, as cmm2img.h."""
import os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SDK = os.path.join(REPO, 'tools', 'sdk')
OUT = os.path.join(HERE, 'out')
CURL_CA = os.path.join(REPO, 'apps', 'curl', 'out', 'zip', 'curl', 'cacert.pem')
ROOTS = ['Sectigo Public Server Authentication Root E46', 'Sectigo Public Server Authentication Root R46',
         'USERTrust ECC Certification Authority', 'USERTrust RSA Certification Authority',
         'ISRG Root X1', 'ISRG Root X2', 'DigiCert Global Root G2', 'DigiCert Global Root G3']


def run(cmd):
    print('>', ' '.join(cmd), flush=True)
    subprocess.run(cmd, check=True)


def bundle():
    """zip/git/cacert.pem: ROOTS from curl's bundle, in ROOTS' order, each with its name above it as curl has it"""
    text = open(CURL_CA, encoding='utf-8').read()
    stamp = re.search(r'Certificate data from Mozilla as of: (.*)', text)
    blocks = dict(re.findall(r'\n([^\n#][^\n]*)\n=+\n(?:#[^\n]*\n)*(-----BEGIN CERTIFICATE-----\n.*?'
                             r'-----END CERTIFICATE-----\n)', text, re.S))
    missing = [r for r in ROOTS if r not in blocks]
    if missing:
        sys.exit('not in %s: %s' % (CURL_CA, ', '.join(missing)))
    out = ['## The roots GitHub\'s certificates come from, for the GIT command (Colour Maximite 2 and PicoMite),\n',
           '## from curl\'s bundle of Mozilla\'s roots (https://curl.se/ca/), certificate data of %s.\n'
           % (stamp.group(1).strip() if stamp else 'unknown date'),
           '## This file is licensed under the Mozilla Public License 2.0 (https://mozilla.org/MPL/2.0/).\n']
    for r in ROOTS:
        out.append('\n%s\n%s\n%s' % (r, '=' * len(r), blocks[r]))
    os.makedirs(os.path.join(OUT, 'zip', 'git'), exist_ok=True)
    dest = os.path.join(OUT, 'zip', 'git', 'cacert.pem')
    open(dest, 'w', encoding='utf-8', newline='\n').write(''.join(out))
    print('%s: %d roots, %d bytes' % (dest, len(ROOTS), os.path.getsize(dest)))


def main():
    os.makedirs(OUT, exist_ok=True)
    bundle()
    run([sys.executable, os.path.join(SDK, 'build.py'), os.path.join(OUT, 'tlstest.app'),
         os.path.join(HERE, 'tlstest.c'), '--api', '27'])
    run([sys.executable, os.path.join(SDK, 'build.py'), os.path.join(OUT, 'git.mod'),
         os.path.join(HERE, 'gitmod.c'), '--user', '--api', '27', '--cflag=-Wall'])
    shutil.copyfile(os.path.join(OUT, 'git.mod'), os.path.join(OUT, 'zip', 'git', 'git.mod'))
    shutil.copyfile(os.path.join(HERE, 'README.txt'), os.path.join(OUT, 'zip', 'git', 'README.txt'))


if __name__ == '__main__':
    main()
