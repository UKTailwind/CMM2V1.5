# Printing from the CMM2 and PC3: what printer do you have?

I'm writing a printer app for the CMM2 and PC3 that will let you print to a network attached printer:

```
RUN "printer.app", "myprog.bas"
```

The first version prints text files and .BAS listings on A4. It does not print pictures yet. The computer has to be on your network, so a CMM2 needs the Wi-Fi module and OPTION WIFI set. The PC3 has Wi-Fi already.

My printer is an Epson PX720WD, which uses Epson's ESC/P-R protocol, and the app has printed on it from a CMM2. The PC3 version is built but not tested yet. That is the only printer tried so far. Other Epson inkjets that use ESC/P-R may well work too.

I also intend to support AirPrint/IPP Everywhere, which most network printers of the last ten years or so understand, whatever the make.

**Please let me have details of any network attached printer you have, and I will endeavour to support it if practicable:**

- The make and exact model, and whether it is an inkjet or a laser
- How it is connected: Wi-Fi, Ethernet, or USB to a PC or print server
- Whether its specification mentions AirPrint, IPP Everywhere, Mopria, PCL, PostScript or ESC/P-R
- Whether you use A4 or Letter paper
- Whether you would be willing to try a test version

If you have a Windows PC, this also helps a lot. Put your printer's own IP address in place of the one here and run it in PowerShell. It prints nothing; it only looks at which printing ports are open:

```
631,9100,515 | % { Test-NetConnection 192.168.1.50 -Port $_ | Select RemotePort,TcpTestSucceeded }
```

Port 631 is IPP, which AirPrint and IPP Everywhere use. Port 9100 takes a printer's own language directly, and 515 is the older LPR. The address is usually in the printer's network settings menu, or in your router's list of devices.

A printer that is only connected by USB, or that only works with its maker's own Windows driver, will probably not be possible, but tell me about it anyway.
