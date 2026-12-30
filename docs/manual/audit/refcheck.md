# The reference entries against the build

Made by `tools/manual/refcheck.py` from `docs/manual/ref/` and `firmware.json` (8.00.00RC8). Suggestions for the reference pass: the pass decides.

Entries: NO KEYWORD 9, NO SUB-KEYWORD 64, OK 777, PART 8.

## Predefined Read Only Variables (`variables.txt`)

80 entries; not OK: 10

| Line | Verdict | First syntax line | What is missing |
|---|---|---|---|
| 92 | NO SUB-KEYWORD | MM.INFO$(BLUETOOTH KEYBOARD) | MM.INFO$(BLUETOOTH KEYBOARD) (no MM.INFO( BLUETOOTH); MM.INFO$(BLUETOOTH SPEAKER) (no MM.INFO( BLUETOOTH); MM.INFO$(BLUETOOTH SERIAL) (no MM.INFO( BLUETOOTH) |
| 168 | NO SUB-KEYWORD | MM.INFO(GIT STATUS) | MM.INFO(GIT STATUS) (no MM.INFO( GIT); MM.INFO$(GIT BRANCH) (no MM.INFO( GIT); MM.INFO$(GIT REPO) (no MM.INFO( GIT); MM.INFO$(GIT COMMIT) (no MM.INFO( GIT) |
| 192 | NO SUB-KEYWORD | MM.INFO$(IP ADDRESS) | MM.INFO$(IP ADDRESS) (no MM.INFO( IP) |
| 208 | NO SUB-KEYWORD | MM.INFO(MAX CONNECTIONS) | MM.INFO(MAX CONNECTIONS) (no MM.INFO( MAX) |
| 320 | NO SUB-KEYWORD | MM.INFO(TCP PORT) | MM.INFO(TCP PORT) (no MM.INFO( TCP) |
| 324 | NO SUB-KEYWORD | MM.INFO(TCP REQUEST n) | MM.INFO(TCP REQUEST n) (no MM.INFO( TCP) |
| 328 | NO SUB-KEYWORD | MM.INFO(TCPIP STATUS) | MM.INFO(TCPIP STATUS) (no MM.INFO( TCPIP); MM.INFO(WIFI STATUS) (no MM.INFO( WIFI) |
| 341 | NO SUB-KEYWORD | MM.INFO(TELNET) | MM.INFO(TELNET) (no MM.INFO( TELNET) |
| 345 | NO SUB-KEYWORD | MM.INFO(TEXT WIDTH text$ [, font [, size]]) | MM.INFO(TEXT WIDTH text$ [, font [, size]]) (no MM.INFO( TEXT); MM.INFO(TEXT FIT text$, pixels [, font [, size]]) (no MM.INFO( TEXT) |
| 370 | NO SUB-KEYWORD | MM.INFO(UDP PORT) | MM.INFO(UDP PORT) (no MM.INFO( UDP) |

## Options (`options.txt`)

71 entries; not OK: 41

| Line | Verdict | First syntax line | What is missing |
|---|---|---|---|
| 8 | NO SUB-KEYWORD | OPTION AUDIO BLUETOOTH [idle] | OPTION AUDIO BLUETOOTH [idle] (no OPTION AUDIO); OPTION AUDIO DAC (no OPTION AUDIO) |
| 33 | NO SUB-KEYWORD | OPTION BASELINE ON | OPTION BASELINE ON (no OPTION BASELINE); OPTION BASELINE OFF (no OPTION BASELINE) |
| 68 | NO SUB-KEYWORD | OPTION COMPILE ON | OPTION COMPILE ON (no OPTION COMPILE); OPTION COMPILE OFF (no OPTION COMPILE); OPTION COMPILE SHADOW (no OPTION COMPILE) |
| 79 | NO SUB-KEYWORD | OPTION CONSOLE BOTH [font [, fc [, bc]]] | OPTION CONSOLE BOTH [font [, fc [, bc]]] (no OPTION CONSOLE); OPTION CONSOLE SCREEN (no OPTION CONSOLE); OPTION CONSOLE SERIAL (no OPTION CONSOLE); OPTION CONSOLE NONE (no OPTION CONSOLE) |
| 93 | NO SUB-KEYWORD | OPTION CONSOLE PORT n | OPTION CONSOLE PORT n (no OPTION CONSOLE) |
| 98 | NO SUB-KEYWORD | OPTION CONSOLE SAVE | OPTION CONSOLE SAVE (no OPTION CONSOLE) |
| 104 | NO SUB-KEYWORD | OPTION COUNT pin1, pin2, pin3, pin4 | OPTION COUNT pin1, pin2, pin3, pin4 (no OPTION COUNT) |
| 142 | NO SUB-KEYWORD | OPTION DISK SAVE fname$ | OPTION DISK SAVE fname$ (no OPTION DISK) |
| 143 | NO SUB-KEYWORD | OPTION DISK LOAD fname$ | OPTION DISK LOAD fname$ (no OPTION DISK) |
| 150 | NO SUB-KEYWORD | OPTION DS3231 ON | OPTION DS3231 ON (no OPTION DS3231); OPTION DS3231 OFF (no OPTION DS3231) |
| 158 | NO SUB-KEYWORD | OPTION DVI ON | OPTION DVI ON (no OPTION DVI); OPTION DVI OFF (no OPTION DVI) |
| 166 | NO SUB-KEYWORD | OPTION EDIT FONT SMALL / NORMAL / MEDIUM / LARGE / VERY LARGE | OPTION EDIT FONT SMALL / NORMAL / MEDIUM / LARGE / VERY LARG (no OPTION EDIT) |
| 171 | NO SUB-KEYWORD | OPTION ERROR ABORT | OPTION ERROR ABORT (no OPTION ERROR); OPTION ERROR CONTINUE (no OPTION ERROR) |
| 209 | NO SUB-KEYWORD | OPTION HORIZONTAL OFFSET mode, offset | OPTION HORIZONTAL OFFSET mode, offset (no OPTION HORIZONTAL) |
| 216 | NO SUB-KEYWORD | OPTION KEYBOARD nn [, capslock] [, numlock] [, repeatstart] [, repeatr | OPTION KEYBOARD nn [, capslock] [, numlock] [, repeatstart]  (no OPTION KEYBOARD) |
| 223 | NO SUB-KEYWORD | OPTION KEYBOARD REPEAT firstchar, nextchar | OPTION KEYBOARD REPEAT firstchar, nextchar (no OPTION KEYBOARD) |
| 239 | NO SUB-KEYWORD | OPTION LIST [#nbr] | OPTION LIST [#nbr] (no OPTION LIST) |
| 254 | NO SUB-KEYWORD | OPTION MAXCTRLS n | OPTION MAXCTRLS n (no OPTION MAXCTRLS) |
| 268 | NO SUB-KEYWORD | OPTION MOUSE channel [, sensitivity] | OPTION MOUSE channel [, sensitivity] (no OPTION MOUSE); OPTION MOUSE OFF (no OPTION MOUSE) |
| 279 | NO SUB-KEYWORD | OPTION MOUSE SENSITIVITY n | OPTION MOUSE SENSITIVITY n (no OPTION MOUSE) |
| 291 | NO SUB-KEYWORD | OPTION OVERCLOCK ON | OPTION OVERCLOCK ON (no OPTION OVERCLOCK); OPTION OVERCLOCK OFF (no OPTION OVERCLOCK) |
| 299 | NO SUB-KEYWORD | OPTION PICOMITE device [, resolution] | OPTION PICOMITE device [, resolution] (no OPTION PICOMITE); OPTION PICOMITE NONE (no OPTION PICOMITE) |
| 329 | NO SUB-KEYWORD | OPTION PROFILING ON | OPTION PROFILING ON (no OPTION PROFILING); OPTION PROFILING OFF (no OPTION PROFILING) |
| 337 | NO SUB-KEYWORD | OPTION RADIO BOTH / WEB / BLUETOOTH / NONE | OPTION RADIO BOTH / WEB / BLUETOOTH / NONE (no OPTION RADIO) |
| 342 | NO SUB-KEYWORD | OPTION RESET | OPTION RESET (no OPTION RESET) |
| 347 | NO SUB-KEYWORD | OPTION RESOLUTION resolution [, speed] | OPTION RESOLUTION resolution [, speed] (no OPTION RESOLUTION) |
| 352 | NO SUB-KEYWORD | OPTION RTC CALIBRATE n | OPTION RTC CALIBRATE n (no OPTION RTC) |
| 358 | NO SUB-KEYWORD | OPTION RTC DRIVE n | OPTION RTC DRIVE n (no OPTION RTC) |
| 363 | NO SUB-KEYWORD | OPTION SD TIMING NORMAL | OPTION SD TIMING NORMAL (no OPTION SD); OPTION SD TIMING FAST (no OPTION SD) |
| 383 | NO SUB-KEYWORD | OPTION SERIAL PULLUP ENABLE | OPTION SERIAL PULLUP ENABLE (no OPTION SERIAL); OPTION SERIAL PULLUP DISABLE (no OPTION SERIAL) |
| 390 | NO SUB-KEYWORD | OPTION SLEEP n | OPTION SLEEP n (no OPTION SLEEP) |
| 408 | NO SUB-KEYWORD | OPTION TCP SERVER PORT n [, timeout] | OPTION TCP SERVER PORT n [, timeout] (no OPTION TCP) |
| 413 | NO SUB-KEYWORD | OPTION TELNET CONSOLE ON / ONLY / OFF | OPTION TELNET CONSOLE ON / ONLY / OFF (no OPTION TELNET) |
| 418 | NO SUB-KEYWORD | OPTION TFTP OFF / ON | OPTION TFTP OFF / ON (no OPTION TFTP) |
| 423 | NO SUB-KEYWORD | OPTION TIMEZONE hours [, rule] | OPTION TIMEZONE hours [, rule] (no OPTION TIMEZONE); OPTION TIMEZONE OFF (no OPTION TIMEZONE) |
| 451 | NO SUB-KEYWORD | OPTION UDP SERVER PORT n [, timeout] | OPTION UDP SERVER PORT n [, timeout] (no OPTION UDP) |
| 456 | NO SUB-KEYWORD | OPTION USB POLLING n | OPTION USB POLLING n (no OPTION USB) |
| 461 | NO SUB-KEYWORD | OPTION USBKEYBOARD nn [, noLED] | OPTION USBKEYBOARD nn [, noLED] (no OPTION USBKEYBOARD); OPTION USBKEYBOARD DISABLE (no OPTION USBKEYBOARD) |
| 475 | NO SUB-KEYWORD | OPTION VGA OUTPUT HIGH / MEDIUM / LOW | OPTION VGA OUTPUT HIGH / MEDIUM / LOW (no OPTION VGA) |
| 482 | NO SUB-KEYWORD | OPTION WEB MESSAGES ON / OFF | OPTION WEB MESSAGES ON / OFF (no OPTION WEB) |
| 486 | NO SUB-KEYWORD | OPTION WIFI ssid$, password$ [, name$] [, country$] | OPTION WIFI ssid$, password$ [, name$] [, country$] (no OPTION WIFI); OPTION WIFI ssid$, password$ [, name$] [, ipaddress$, mask$, (no OPTION WIFI) |

## Commands (`commands.txt`)

519 entries; not OK: 24

| Line | Verdict | First syntax line | What is missing |
|---|---|---|---|
| 51 | NO KEYWORD | A: , B: or C: | A: , B: or C: (NO KEYWORD) |
| 439 | PART | CONTINUE DO | CONTINUE FOR (no CONTINUE FOR) |
| 513 | PART | CSUB name [type  [, type]  …] | hex [[ hex[…] (NO KEYWORD); hex [[ hex[…] (NO KEYWORD) |
| 580 | PART | DEFINEFONT #Nbr | hex [[ hex[…] (NO KEYWORD); hex [[ hex[…] (NO KEYWORD) |
| 592 | PART | DIM [type] decl [,decl].. | where 'decl' is: (NO KEYWORD); Examples: (NO KEYWORD) |
| 767 | PART | FILES [#nbr ,] [fspec$] [,sort] | LS [fspec$] [,sort] (NO KEYWORD) |
| 1056 | NO SUB-KEYWORD | GIT CLONE "owner/repo" [, branch$] [, folder$] | GIT CLONE "owner/repo" [, branch$] [, folder$] (no GIT CLONE) |
| 1057 | NO SUB-KEYWORD | GIT STATUS | GIT STATUS (no GIT STATUS) |
| 1058 | NO SUB-KEYWORD | GIT PULL | GIT PULL (no GIT PULL) |
| 1059 | NO SUB-KEYWORD | GIT PUSH message$ | GIT PUSH message$ (no GIT PUSH) |
| 1060 | NO SUB-KEYWORD | GIT LOG [n] | GIT LOG [n] (no GIT LOG) |
| 1544 | PART | LOCAL variable [, variables] | See DIM for the full syntax. (NO KEYWORD) |
| 1674 | NO KEYWORD | Simple array arithmetic | Simple array arithmetic (NO KEYWORD) |
| 1746 | NO KEYWORD | Matrix arithmetic | Matrix arithmetic (NO KEYWORD) |
| 1773 | NO KEYWORD | Vector arithmetic | Vector arithmetic (NO KEYWORD) |
| 1805 | NO KEYWORD | Quaternion arithmetic | Quaternion arithmetic (NO KEYWORD) |
| 2140 | NO SUB-KEYWORD | NN RUN in(), out() | NN RUN in(), out() (no NN RUN) |
| 2141 | NO SUB-KEYWORD | NN RUN SCREEN x, y, w, h, out() | NN RUN SCREEN x, y, w, h, out() (no NN RUN) |
| 2142 | NO SUB-KEYWORD | NN RUN PICTURE file$, out() | NN RUN PICTURE file$, out() (no NN RUN) |
| 2143 | NO SUB-KEYWORD | NN INFO w, h, c, n | NN INFO w, h, c, n (no NN INFO) |
| 2144 | NO SUB-KEYWORD | NN READ file$, array() [, FLOAT / DOUBLE / BYTE [, offset]] | NN READ file$, array() [, FLOAT / DOUBLE / BYTE [, offset]] (no NN READ) |
| 2145 | NO SUB-KEYWORD | NN TIME ms | NN TIME ms (no NN TIME) |
| 2146 | NO SUB-KEYWORD | NN STAT | NN STAT (no NN STAT) |
| 3132 | PART | STATIC variable [, variables] | See DIM for the full syntax. (NO KEYWORD) |

## Functions (`functions.txt`)

182 entries; not OK: 6

| Line | Verdict | First syntax line | What is missing |
|---|---|---|---|
| 300 | NO SUB-KEYWORD | EPOCH(DATETIME$) | EPOCH(DATETIME$) (no EPOCH( DATETIME) |
| 549 | NO KEYWORD | Simple functions | Simple functions (NO KEYWORD) |
| 593 | NO KEYWORD | Simple Statistics | Simple Statistics (NO KEYWORD) |
| 648 | NO KEYWORD | Vector Arithmetic | Vector Arithmetic (NO KEYWORD) |
| 664 | NO KEYWORD | Matrix Arithmetic | Matrix Arithmetic (NO KEYWORD) |
| 673 | PART | Creation | Creation (NO KEYWORD); complex% = MATH(C_CPLX r!, i!) (NO KEYWORD); complex% = MATH(C_POLAR radius!, angle!) (NO KEYWORD); Floating returns (NO KEYWORD); real! = MATH(C_REAL complex%) imag! = MATH(C_IMAG complex%)  (NO KEYWORD); Unary functions (NO KEYWORD); complex1% = MATH(C_CONJ complex2%) complex1% = MATH(C_SIN co (NO KEYWORD); Basic Arithmetic (NO KEYWORD); complex1% = MATH(C_ADD complex2%,complex3%) complex1% = MATH (NO KEYWORD) |

## Obsolete Commands and Functions (`obsolete.txt`)

8 entries; not OK: 0

| Line | Verdict | First syntax line | What is missing |
|---|---|---|---|
